// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UserControlComponentSkyBox.h"

#include <igor/entities/components/iSkyBoxComponent.h>

UserControlComponentSkyBox::UserControlComponentSkyBox(const iEntitySceneID &scene, const iEntityID &entity, const iWidgetPtr parent)
    : UserControlComponent(scene, entity, iSkyBoxComponent::getDisplayName(), parent)
{
}

void UserControlComponentSkyBox::onInit()
{
    UserControlComponent::onInit();
    setHorizontalAlignment(iHorizontalAlignment::Stretch);

    const iaString texTip("Sky box texture UUID or alias.");
    iWidgetBoxLayoutPtr texLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    texLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    texLayout->setStretchIndex(1);
    iWidgetLabelPtr labelTex = new iWidgetLabel(texLayout);
    labelTex->setText("Texture");
    labelTex->setTooltip(texTip);
    labelTex->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelTex->setHorizontalAlignment(iHorizontalAlignment::Left);
    _texture = new iWidgetLineTextEdit(texLayout);
    _texture->setTooltip(texTip);
    _texture->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _texture->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentSkyBox::onValueChanged));

    const iaString sizeTip("Edge length of the rendered sky box cube in world units.");
    iWidgetBoxLayoutPtr sizeLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    sizeLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    sizeLayout->setStretchIndex(1);
    iWidgetLabelPtr labelSize = new iWidgetLabel(sizeLayout);
    labelSize->setText("Box Size");
    labelSize->setTooltip(sizeTip);
    labelSize->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelSize->setHorizontalAlignment(iHorizontalAlignment::Left);
    _boxSize = new iWidgetLineTextEdit(sizeLayout);
    _boxSize->setTooltip(sizeTip);
    _boxSize->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _boxSize->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentSkyBox::onValueChanged));
}

void UserControlComponentSkyBox::onValueChanged(iWidgetPtr source)
{
    onUpdateComponent();
}

void UserControlComponentSkyBox::onUpdateUI()
{
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr) return;
    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr) return;
    auto *comp = entity->getComponent<iSkyBoxComponent>();
    if (comp == nullptr) return;

    _ignoreUpdate = true;
    _texture->setText(comp->getTexture() != nullptr ? comp->getTexture()->getID().toString() : iaString(""));
    _boxSize->setText(iaString::toString(comp->getBoxSize(), 2));
    _ignoreUpdate = false;
}

void UserControlComponentSkyBox::onUpdateComponent()
{
    if (_ignoreUpdate) return;
    iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(_sceneID);
    if (scene == nullptr) return;
    iEntityPtr entity = scene->getEntity(_entityID);
    if (entity == nullptr) return;
    auto *comp = entity->getComponent<iSkyBoxComponent>();
    if (comp == nullptr) return;

    const iaString texText = _texture->getText();
    if (texText.isEmpty())
    {
        comp->setTexture(nullptr);
    }
    else if (iaUUID::isUUID(texText))
    {
        comp->setTexture(iResourceManager::getInstance().requestResource<iTexture>(iaUUID(texText)));
    }
    else
    {
        comp->setTexture(iResourceManager::getInstance().requestResource<iTexture>(texText));
    }

    const float64 boxSize = iaString::toFloat(_boxSize->getText());
    if (boxSize > 0.0)
    {
        comp->setBoxSize(boxSize);
    }
}

void UserControlComponentSkyBox::onDestroyComponent(iEntityPtr entity)
{
    entity->destroyComponent<iSkyBoxComponent>();
}
