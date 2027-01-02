// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UserControlEmitterSelection.h"

#include <igor/system/iClipboard.h>
#include <igor/system/iKeyboard.h>
#include <igor/ui/iWidgetManager.h>
#include <igor/ui/theme/iWidgetTheme.h>

#include <iaux/system/iaConsole.h>

WidgetEmitterSelectBox::WidgetEmitterSelectBox(UserControlEmitterSelection *owner, const iWidgetPtr parent)
    : iWidgetSelectBox(parent), _owner(owner)
{
    setAcceptDrop(true);
}

bool WidgetEmitterSelectBox::isDropDownOpen() const
{
    return _dropDownOpen;
}

void WidgetEmitterSelectBox::setDropDownOpen(bool open)
{
    _dropDownOpen = open;
}

bool WidgetEmitterSelectBox::onKeyDown(const iEventKeyDown &event)
{
    if (!isEnabled() ||
        !hasKeyboardFocus())
    {
        return false;
    }

    auto &keyboard = iKeyboard::getInstance();
    const bool control = keyboard.keyPressed(iKeyCode::LControl) || keyboard.keyPressed(iKeyCode::RControl);
    if (control && event.getKey() == iKeyCode::V)
    {
        _owner->pasteFromClipboard();
        return true;
    }

    if (control && event.getKey() == iKeyCode::C)
    {
        _owner->copyToClipboard();
        return true;
    }

    return iWidget::onKeyDown(event);
}

void WidgetEmitterSelectBox::onDragEnter(iDrag &drag)
{
    _owner->checkDrag(drag);
}

void WidgetEmitterSelectBox::onDragMove(iDrag &drag, const iaVector2f &mousePos)
{
    _owner->checkDrag(drag);
}

void WidgetEmitterSelectBox::onDrop(const iDrag &drag, const iaVector2f &mousePos)
{
    _owner->dropDrag(drag);
}

void WidgetEmitterSelectBox::calcMinSize()
{
    float32 fontSize = 10.0f;
    if (iWidgetManager::getInstance().getTheme() != nullptr)
    {
        fontSize = iWidgetManager::getInstance().getTheme()->getFontSize();
    }
    updateMinSize(200, static_cast<int32>(fontSize * 1.5f));
}

WidgetEmitterPasteButton::WidgetEmitterPasteButton(UserControlEmitterSelection *owner, const iWidgetPtr parent)
    : iWidgetButton(parent), _owner(owner)
{
    setAcceptDrop(true);
}

void WidgetEmitterPasteButton::onDragEnter(iDrag &drag)
{
    _owner->checkDrag(drag);
}

void WidgetEmitterPasteButton::onDragMove(iDrag &drag, const iaVector2f &mousePos)
{
    _owner->checkDrag(drag);
}

void WidgetEmitterPasteButton::onDrop(const iDrag &drag, const iaVector2f &mousePos)
{
    _owner->dropDrag(drag);
}

UserControlEmitterSelection::UserControlEmitterSelection(const iEntitySceneID &scene, const iEntityID &entity, const iWidgetPtr parent)
    : iUserControl(iWidgetType::iUserControl, parent), _sceneID(scene), _entityID(entity)
{
    setHorizontalAlignment(iHorizontalAlignment::Stretch);
    setVerticalAlignment(iVerticalAlignment::Top);
    setAcceptDrop(true);

    iWidgetBoxLayoutPtr layout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, this);
    layout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    layout->setStretchIndex(0);

    _selectBox = new WidgetEmitterSelectBox(this, layout);
    _selectBox->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _selectBox->setElideText(true);
    _selectBox->getOpenEvent().add(iChangeDelegate(this, &UserControlEmitterSelection::onSelectBoxOpen));
    _selectBox->getChangeEvent().add(iChangeDelegate(this, &UserControlEmitterSelection::onSelectionChanged));

    _pasteButton = new WidgetEmitterPasteButton(this, layout);
    _pasteButton->setIcon(iaString("igor_icon_paste"));
    _pasteButton->setTooltip("Paste an emitter ID from the clipboard.");
    _pasteButton->setHorizontalAlignment(iHorizontalAlignment::Right);
    _pasteButton->getClickEvent().add(iClickDelegate(this, &UserControlEmitterSelection::onPasteClicked));

    auto &module = iEntitySystemModule::getInstance();
    module.getCreatedEntityEvent().add(iCreatedEntityDelegate(this, &UserControlEmitterSelection::onEntitiesChanged));
    module.getDestroyEntityEvent().add(iDestroyEntityDelegate(this, &UserControlEmitterSelection::onEntitiesChanged));
    module.getEntityNameChangedEvent().add(iEntityNameChangedDelegate(this, &UserControlEmitterSelection::onEntitiesChanged));
    module.getEntityChangedEvent().add(iEntityChangedDelegate(this, &UserControlEmitterSelection::onEntitiesChanged));

    refreshEmitters();
}

UserControlEmitterSelection::~UserControlEmitterSelection()
{
    if (iEntitySystemModule::isInstantiated())
    {
        auto &module = iEntitySystemModule::getInstance();
        module.getCreatedEntityEvent().remove(iCreatedEntityDelegate(this, &UserControlEmitterSelection::onEntitiesChanged));
        module.getDestroyEntityEvent().remove(iDestroyEntityDelegate(this, &UserControlEmitterSelection::onEntitiesChanged));
        module.getEntityNameChangedEvent().remove(iEntityNameChangedDelegate(this, &UserControlEmitterSelection::onEntitiesChanged));
        module.getEntityChangedEvent().remove(iEntityChangedDelegate(this, &UserControlEmitterSelection::onEntitiesChanged));
    }
}

iEntityScenePtr UserControlEmitterSelection::getScene() const
{
    return iEntitySystemModule::getInstance().getScene(_sceneID);
}

iParticleSystemComponent *UserControlEmitterSelection::getParticleSystem() const
{
    iEntityScenePtr scene = getScene();
    if (scene == nullptr)
    {
        return nullptr;
    }

    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr)
    {
        return nullptr;
    }

    return entity->getComponent<iParticleSystemComponent>();
}

void UserControlEmitterSelection::refreshEmitters()
{
    _dirty = false;

    iParticleSystemComponent *component = getParticleSystem();
    if (component == nullptr)
    {
        return;
    }

    iEntityScenePtr scene = getScene();
    const iEntityID current = component->getEmitter();

    std::vector<iEntityID> ids;
    std::vector<iaString> labels;
    ids.push_back(iEntityID::getInvalid());
    labels.push_back(iaString("None"));

    for (auto emitter : ParticleEmitterSelection::collect(scene))
    {
        ids.push_back(emitter->getID());
        labels.push_back(ParticleEmitterSelection::getLabel(scene, emitter->getID()));
    }

    if (std::find(ids.begin(), ids.end(), current) == ids.end())
    {
        ids.push_back(current);
        labels.push_back(ParticleEmitterSelection::getLabel(scene, current));
    }

    if (ids != _ids ||
        labels != _labels ||
        _selectBox->getItemCount() != ids.size())
    {
        _selectBox->clear();
        for (size_t i = 0; i < ids.size(); ++i)
        {
            _selectBox->addItem(labels[i]);
        }
        _ids = ids;
        _labels = labels;
    }

    const auto iter = std::find(_ids.begin(), _ids.end(), current);
    _selectBox->setSelection(static_cast<uint32>(iter - _ids.begin()));
    _selectBox->setTooltip(_labels[iter - _ids.begin()] + iaString("\nParticle emitter supplying spawn positions and directions.\nChoose an emitter, paste its ID with Ctrl+V, or drop an emitter entity from the outliner. Ctrl+C copies the ID."));
}

WidgetEmitterSelectBox *UserControlEmitterSelection::getSelectBox() const
{
    return _selectBox;
}

WidgetEmitterPasteButton *UserControlEmitterSelection::getPasteButton() const
{
    return _pasteButton;
}

void UserControlEmitterSelection::setEmitter(const iEntityID &id)
{
    iParticleSystemComponent *component = getParticleSystem();
    if (component != nullptr &&
        isEnabled() &&
        component->getEmitter() != id)
    {
        component->setEmitter(id);
    }
}

bool UserControlEmitterSelection::pasteEmitter(const iaString &text)
{
    iEntityID id = iEntityID::getInvalid();
    if (!isEnabled() ||
        getParticleSystem() == nullptr ||
        !ParticleEmitterSelection::parse(getScene(), text, id))
    {
        con_warn("clipboard does not contain the id of a particle emitter in the current scene");
        _pasteButton->setTooltip("Paste failed: the clipboard does not contain the ID of a particle emitter in the current scene.");
        return false;
    }

    setEmitter(id);
    _pasteButton->setTooltip("Paste an emitter ID from the clipboard.");
    refreshEmitters();
    return true;
}

bool UserControlEmitterSelection::pasteFromClipboard()
{
    iaString text;
    if (iClipboard::isInstantiated())
    {
        auto &clipboard = iClipboard::getInstance();
        if (clipboard.has(iClipboardDataFormat::Text))
        {
            text = clipboard.pasteText();
        }
        else if (clipboard.has(iClipboardDataFormat::EntityID))
        {
            const auto entities = clipboard.pasteEntityIDs();
            if (entities.size() == 1)
            {
                text = entities[0].toString();
            }
        }
    }

    return pasteEmitter(text);
}

void UserControlEmitterSelection::copyToClipboard()
{
    iParticleSystemComponent *component = getParticleSystem();
    if (component != nullptr &&
        component->getEmitter().isValid() &&
        iClipboard::isInstantiated())
    {
        iClipboard::getInstance().copyText(component->getEmitter().toString());
    }
}

void UserControlEmitterSelection::checkDrag(iDrag &drag)
{
    iEntityID id = iEntityID::getInvalid();
    if (isEnabled() &&
        getParticleSystem() != nullptr &&
        ParticleEmitterSelection::fromMimeData(getScene(), drag.getMimeData(), id))
    {
        drag.accept();
    }
    else
    {
        drag.reject();
    }
}

void UserControlEmitterSelection::dropDrag(const iDrag &drag)
{
    iEntityID id = iEntityID::getInvalid();
    if (isEnabled() &&
        getParticleSystem() != nullptr &&
        ParticleEmitterSelection::fromMimeData(getScene(), drag.getMimeData(), id))
    {
        setEmitter(id);
        refreshEmitters();
    }
}

void UserControlEmitterSelection::onEntitiesChanged(iEntityPtr entity)
{
    _dirty = true;
}

void UserControlEmitterSelection::onSelectionChanged(iWidgetPtr source)
{
    _selectBox->setDropDownOpen(false);

    iParticleSystemComponent *component = getParticleSystem();
    const uint32 index = _selectBox->getSelectedIndex();
    if (component != nullptr &&
        index < _ids.size())
    {
        const iEntityID id = _ids[index];
        if (index == 0 ||
            ParticleEmitterSelection::findEmitter(getScene(), id) != nullptr)
        {
            setEmitter(id);
        }
    }

    refreshEmitters();
}

void UserControlEmitterSelection::onSelectBoxOpen(iWidgetPtr source)
{
    refreshEmitters();
    _selectBox->setDropDownOpen(true);
}

void UserControlEmitterSelection::onPasteClicked(iWidgetPtr source)
{
    pasteFromClipboard();
}

void UserControlEmitterSelection::onUpdate()
{
    if (_dirty &&
        !_selectBox->isDropDownOpen())
    {
        const iaString tooltip = _pasteButton->getTooltip();
        refreshEmitters();
        _pasteButton->setTooltip(tooltip);
    }
}

void UserControlEmitterSelection::onDragEnter(iDrag &drag)
{
    checkDrag(drag);
}

void UserControlEmitterSelection::onDragMove(iDrag &drag, const iaVector2f &mousePos)
{
    checkDrag(drag);
}

void UserControlEmitterSelection::onDrop(const iDrag &drag, const iaVector2f &mousePos)
{
    dropDrag(drag);
}

