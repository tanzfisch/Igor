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

    const iaString texTip("Drag a texture from the asset browser onto this field. The sky box expects a single image in a horizontal cross of 4 by 3 tiles.");
    iWidgetBoxLayoutPtr texLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, _layout);
    texLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    texLayout->setStretchIndex(1);
    iWidgetLabelPtr labelTex = new iWidgetLabel(texLayout);
    labelTex->setText("Texture");
    labelTex->setTooltip(texTip);
    labelTex->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    labelTex->setVerticalAlignment(iVerticalAlignment::Top);
    labelTex->setHorizontalAlignment(iHorizontalAlignment::Left);
    _texture = new iUserControlTexture(texLayout);
    _texture->setTooltip(texTip);
    _texture->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    _texture->getChangeEvent().add(iChangeDelegate(this, &UserControlComponentSkyBox::onValueChanged));

    _clearTexture = new iWidgetButton(texLayout);
    _clearTexture->setText("Clear");
    _clearTexture->setTooltip("Removes the sky box texture.");
    _clearTexture->setVerticalAlignment(iVerticalAlignment::Top);
    _clearTexture->setEnabled(false);
    _clearTexture->getClickEvent().add(iClickDelegate(this, &UserControlComponentSkyBox::onClearTexture));

    _preview = new WidgetSkyBoxPreview(_layout);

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

void UserControlComponentSkyBox::onClearTexture(iWidgetPtr source)
{
    _texture->setID(iResourceID::getInvalid());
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
    iTexturePtr texture = comp->getTexture();
    _texture->setID(texture != nullptr ? texture->getID() : iResourceID::getInvalid());
    _clearTexture->setEnabled(texture != nullptr);
    _preview->setSkyBoxTexture(texture);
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

    const iResourceID textureID = _texture->getID();
    iTexturePtr texture = comp->getTexture();
    const iResourceID currentID = texture != nullptr ? texture->getID() : iResourceID::getInvalid();
    if (textureID != currentID)
    {
        if (textureID.isValid())
        {
            texture = iResourceManager::getInstance().requestResource<iTexture>(textureID);
        }
        else
        {
            texture = nullptr;
        }
        comp->setTexture(texture);
    }

    _clearTexture->setEnabled(comp->getTexture() != nullptr);
    _preview->setSkyBoxTexture(comp->getTexture());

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
