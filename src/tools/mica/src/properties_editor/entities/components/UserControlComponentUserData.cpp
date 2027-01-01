// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UserControlComponentUserData.h"

#include <igor/entities/components/iUserDataComponent.h>
#include <igor/data/iAny.h>

static const std::vector<iaString> s_selectionTexts = {
    iAny::toString(iAnyType::Bool),
    iAny::toString(iAnyType::int64),
    iAny::toString(iAnyType::float64),
    iAny::toString(iAnyType::iaString),
    iAny::toString(iAnyType::iaVector2d),
    iAny::toString(iAnyType::iaVector3d),
    iAny::toString(iAnyType::iaVector4d)};

static const std::vector<iAnyType> s_selectionTypes = {
    iAnyType::Bool,
    iAnyType::int64,
    iAnyType::float64,
    iAnyType::iaString,
    iAnyType::iaVector2d,
    iAnyType::iaVector3d,
    iAnyType::iaVector4d};

UserControlComponentUserData::UserControlComponentUserData(const iEntitySceneID &scene, const iEntityID &entity, const iWidgetPtr parent)
    : UserControlComponent(scene, entity, iUserDataComponent::getDisplayName(), parent)
{
    _typeSelectionDialog = std::make_unique<iDialogDecisionBox>();
}

void UserControlComponentUserData::onInit()
{
    UserControlComponent::onInit();

    setHorizontalAlignment(iHorizontalAlignment::Stretch);

    auto buttonLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);

    iWidgetButtonPtr addButton = new iWidgetButton(buttonLayout);
    addButton->setText("add data field");
    addButton->setTooltip("Adds a custom data field to this entity after you choose its type. Supported types are boolean, integer, floating-point number, text, and 2D, 3D or 4D vectors.");
    addButton->getClickEvent().add(iClickDelegate(this, &UserControlComponentUserData::onClickAdd));

    _dataLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, _layout);
    _dataLayout->setVerticalAlignment(iVerticalAlignment::Top);
    _dataLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
}

void UserControlComponentUserData::onClickAdd(iWidgetPtr source)
{
    _typeSelectionDialog->open(iDialogCloseDelegate(this, &UserControlComponentUserData::onDialogClosed),
                               "Component Type Selection", "Select component type to add to entity", s_selectionTexts);
}

void UserControlComponentUserData::onDialogClosed(iDialogPtr source)
{
    if (_typeSelectionDialog->getReturnState() != iDialogReturnState::Ok)
    {
        return;
    }

    int selectedIndex = _typeSelectionDialog->getSelection();

    const auto type = s_selectionTypes[selectedIndex];

    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr)
    {
        return;
    }

    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr)
    {
        return;
    }

    iUserDataComponentPtr component = entity->getComponent<iUserDataComponent>();
    if (component == nullptr)
    {
        return;
    }

    int index = 0;
    iaString newKey = "parameter";
    while (component->hasValue(newKey + iaString::toString(index)))
    {
        index++;
    }

    component->setValue(newKey + iaString::toString(index), iAny::getAny(type));

    onUpdateUI();
}

void UserControlComponentUserData::emptyUI()
{
    _parameterControls.clear();
    _dataLayout->clear();
    new iWidgetSpacer(100, 40, true, _dataLayout);
}

void UserControlComponentUserData::onKeyDelete(iWidgetPtr source)
{
    if (source->getWidgetType() != iWidgetType::iWidgetButton)
    {
        return;
    }

    iWidgetButtonPtr widget = static_cast<iWidgetButtonPtr>(source);
    const auto &key = widget->getUserData().getValue<iaString>();

    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr)
    {
        return;
    }

    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr)
    {
        return;
    }

    iUserDataComponentPtr component = entity->getComponent<iUserDataComponent>();
    if (component == nullptr)
    {
        return;
    }

    auto &parameters = component->getData();
    parameters.removeParameter(key);

    refresh();
}

void UserControlComponentUserData::onRefresh()
{
    onUpdateUI();
}

void UserControlComponentUserData::onParameterChanged(iWidgetPtr source)
{
    if (_ignoreUpdate || source->getWidgetType() != iWidgetType::iUserControlParameter)
    {
        return;
    }

    auto control = static_cast<iUserControlParameterPtr>(source);
    const auto oldKey = control->getUserData().getValue<iaString>();
    const auto newKey = control->getName();

    if (newKey.isEmpty())
    {
        _ignoreUpdate = true;
        control->setName(oldKey);
        _ignoreUpdate = false;
        return;
    }

    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr)
    {
        return;
    }

    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr)
    {
        return;
    }

    iUserDataComponentPtr component = entity->getComponent<iUserDataComponent>();
    if (component == nullptr)
    {
        return;
    }

    auto &parameters = component->getData();
    if (oldKey != newKey)
    {
        if (parameters.hasParameter(newKey))
        {
            _ignoreUpdate = true;
            control->setName(oldKey);
            _ignoreUpdate = false;
            return;
        }

        parameters.renameParameter(oldKey, newKey);
        control->setUserData(newKey);
        refresh();
    }
    else
    {
        parameters.setParameter(newKey, control->getValue());
    }
}

void UserControlComponentUserData::onUpdateUI()
{
    emptyUI();

    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr)
    {
        return;
    }

    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr)
    {
        return;
    }

    iUserDataComponentPtr component = entity->getComponent<iUserDataComponent>();
    if (component == nullptr)
    {
        return;
    }

    _ignoreUpdate = true;

    const auto &parameters = component->getData();
    for (const auto &pair : parameters.getData())
    {
        auto parameterLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _dataLayout);

        auto parameterControl = new iUserControlParameter(pair.second.getType(), parameterLayout);
        parameterControl->setName(pair.first);
        parameterControl->setTooltip("Custom data field stored on this entity. Edit the name on the left and the value on the right.");
        const auto &parameterWidgets = parameterControl->getChildren().front()->getChildren();
        parameterWidgets[0]->setTooltip("Name used to look up this custom data field. The name cannot be empty or the same as another field on this component.");
        parameterWidgets[1]->setTooltip("Data type of this custom field, chosen when the field was added.");
        parameterWidgets[2]->setTooltip("Value stored in this custom data field, according to the displayed data type.");
        parameterControl->setValue(pair.second);
        parameterControl->setUserData(pair.first);
        parameterControl->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentUserData::onParameterChanged));
        _parameterControls.push_back(parameterControl);

        auto deletebutton = new iWidgetButton(parameterLayout);
        deletebutton->setTooltip("Removes this custom data field from the entity.");
        deletebutton->setIcon("igor_icon_delete");
        deletebutton->setUserData(pair.first);
        deletebutton->getClickEvent().add(iClickDelegate(this, &UserControlComponentUserData::onKeyDelete));
    }

    _ignoreUpdate = false;
}

void UserControlComponentUserData::onUpdateComponent()
{
    if (_ignoreUpdate)
    {
        return;
    }

    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr)
    {
        return;
    }

    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr)
    {
        return;
    }

    iUserDataComponentPtr component = entity->getComponent<iUserDataComponent>();
    if (component == nullptr)
    {
        return;
    }

    auto &parameters = component->getData();
    parameters.clear();

    for (auto control : _parameterControls)
    {
        parameters.setParameter(control->getName(), control->getValue());
    }
}

void UserControlComponentUserData::onDestroyComponent(iEntityPtr entity)
{
    con_assert(entity != nullptr, "zero pointer");

    entity->destroyComponent<iUserDataComponent>();
}