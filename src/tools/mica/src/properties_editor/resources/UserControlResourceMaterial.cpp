// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include "UserControlResourceMaterial.h"

#include "../../MicaDefines.h"

UserControlResourceMaterial::UserControlResourceMaterial(iResourceID resourceID, const iWidgetPtr parent)
    : UserControlResource(resourceID, parent)
{
}

void UserControlResourceMaterial::onInit()
{
    UserControlResource::onInit();

    iWidgetBoxLayoutPtr mainLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, getLayout());
    mainLayout->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    mainLayout->setVerticalAlignment(iVerticalAlignment::Top);

    _preview = new iWidgetMaterialPreview(mainLayout);
    _preview->setMinSize(256, 256);
    _preview->setMaxSize(256, 256);
    _preview->setHorizontalAlignment(iHorizontalAlignment::Center);
    _preview->setVerticalAlignment(iVerticalAlignment::Top);
    _preview->setTooltip("Preview of a sphere with this material applied.");

    iWidgetGroupBox *lightGroupBox = new iWidgetGroupBox(mainLayout);
    lightGroupBox->setHorizontalAlignment(iHorizontalAlignment::Stretch);
    lightGroupBox->setText("Material");
    lightGroupBox->setHeaderOnly();

    iWidgetBoxLayoutPtr materialLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Vertical, lightGroupBox);

    _ambientColorChooser = new iUserControlColor(materialLayout);
    _ambientColorChooser->setMode(iColorChooserMode::RGB);
    _ambientColorChooser->setText("Ambient");
    _ambientColorChooser->setTooltip("How the material responds to ambient light, which illuminates surfaces regardless of their direction. RGB channels range from 0 to 255 in this color editor.");
    _ambientColorChooser->getChangeEvent().add(iChangeDelegate(this, &UserControlResourceMaterial::onUpdateMaterial));

    _diffuseColorChooser = new iUserControlColor(materialLayout);
    _diffuseColorChooser->setMode(iColorChooserMode::RGB);
    _diffuseColorChooser->setText("Diffuse");
    _diffuseColorChooser->setTooltip("Base color of the material under diffuse lighting, used for the matte part of its appearance. RGB channels range from 0 to 255 in this color editor.");
    _diffuseColorChooser->getChangeEvent().add(iChangeDelegate(this, &UserControlResourceMaterial::onUpdateMaterial));

    _specularColorChooser = new iUserControlColor(materialLayout);
    _specularColorChooser->setMode(iColorChooserMode::RGB);
    _specularColorChooser->setText("Specular");
    _specularColorChooser->setTooltip("Color of the shiny highlights on this material. RGB channels range from 0 to 255 in this color editor.");
    _specularColorChooser->getChangeEvent().add(iChangeDelegate(this, &UserControlResourceMaterial::onUpdateMaterial));

    _emissiveColorChooser = new iUserControlColor(materialLayout);
    _emissiveColorChooser->setMode(iColorChooserMode::RGB);
    _emissiveColorChooser->setText("Emissive");
    _emissiveColorChooser->setTooltip("Color that the material emits by itself, independent of the light shining on it. RGB channels range from 0 to 255 in this color editor.");
    _emissiveColorChooser->getChangeEvent().add(iChangeDelegate(this, &UserControlResourceMaterial::onUpdateMaterial));

    iWidgetLabel *labelShininess = new iWidgetLabel(materialLayout);
    labelShininess->setText("Shininess");
    labelShininess->setTooltip("Controls the size of the material's specular highlights, from 0 to 1000. With standard lighting shaders, higher values produce smaller, sharper highlights.");
    labelShininess->setHorizontalAlignment(iHorizontalAlignment::Left);

    iWidgetBoxLayoutPtr shininessLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, materialLayout);

    _sliderShininess = new iWidgetSlider(shininessLayout);
    _sliderShininess->setTooltip("Controls the size of the material's specular highlights, from 0 to 1000. With standard lighting shaders, higher values produce smaller, sharper highlights.");
    _sliderShininess->setHorizontalAlignment(iHorizontalAlignment::Left);
    _sliderShininess->setMinValue(0.0f);
    _sliderShininess->setMaxValue(1000.0f);
    _sliderShininess->setSteppingWheel(0.1f, 0.1f);
    _sliderShininess->setValue(0.0f);
    _sliderShininess->setMinWidth(220);
    _sliderShininess->getChangeEvent().add(iChangeDelegate(this, &UserControlResourceMaterial::onUpdateMaterial));

    _numberChooserShininess = new iWidgetNumberChooser(shininessLayout);
    _numberChooserShininess->setTooltip("Controls the size of the material's specular highlights, from 0 to 1000. With standard lighting shaders, higher values produce smaller, sharper highlights.");
    _numberChooserShininess->setMinMaxNumber(0.0f, 1000.0f);
    _numberChooserShininess->setAfterPoint(2);
    _numberChooserShininess->setValue(0.0f);
    _numberChooserShininess->setMinWidth(80);
    _numberChooserShininess->setSteppingWheel(0.1f, 0.1f);
    _numberChooserShininess->setStepping(0.01f, 0.01f);
    _numberChooserShininess->getChangeEvent().add(iChangeDelegate(this, &UserControlResourceMaterial::onUpdateMaterial));

    iWidgetLabelPtr labelTextureUnit[4] = {nullptr, nullptr, nullptr, nullptr};
    for (int i = 0; i < 4; ++i)
    {
        iWidgetBoxLayoutPtr textureLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, materialLayout);
        labelTextureUnit[i] = new iWidgetLabel(textureLayout);
        labelTextureUnit[i]->setText(iaString("Texture ") + iaString::toString(i));
        labelTextureUnit[i]->setTooltip(iaString("Selects the texture bound to texture unit ") + iaString::toString(i) + iaString(" of this material. The material shader determines how each texture unit is used."));
        labelTextureUnit[i]->setMinWidth(MICA_REGULAR_LABEL_SIZE);
        labelTextureUnit[i]->setVerticalAlignment(iVerticalAlignment::Top);
        labelTextureUnit[i]->setHorizontalAlignment(iHorizontalAlignment::Left);

        _textureChooser[i] = new iUserControlTexture(textureLayout);
        _textureChooser[i]->setTooltip(iaString("Selects the texture bound to texture unit ") + iaString::toString(i) + iaString(" of this material. The material shader determines how each texture unit is used."));
        _textureChooser[i]->getChangeEvent().add(iChangeDelegate(this, &UserControlResourceMaterial::onUpdateMaterial));
    }

    iWidgetBoxLayoutPtr shaderMaterialLayout = new iWidgetBoxLayout(iWidgetBoxLayoutType::Horizontal, materialLayout);
    iWidgetLabelPtr shaderMaterialLabel = new iWidgetLabel(shaderMaterialLayout);
    shaderMaterialLabel->setVerticalAlignment(iVerticalAlignment::Top);
    shaderMaterialLabel->setHorizontalAlignment(iHorizontalAlignment::Left);
    shaderMaterialLabel->setText("Shader");
    shaderMaterialLabel->setTooltip("Selects the shader used to render surfaces with this material. The shader determines how the material's colors and textures are combined.");
    shaderMaterialLabel->setMinWidth(MICA_REGULAR_LABEL_SIZE);
    _shaderMaterialChooser = new iUserControlShader(shaderMaterialLayout);
    _shaderMaterialChooser->setTooltip("Selects the shader used to render surfaces with this material. The shader determines how the material's colors and textures are combined.");

    _shaderMaterialChooser->getChangeEvent().add(iChangeDelegate(this, &UserControlResourceMaterial::onUpdateMaterial));
}

void UserControlResourceMaterial::onUpdateResource()
{
    if (iResourceManager::getInstance().isEngineResource(getResourceID()))
    {
        return;
    }

    iMaterialPtr material = iResourceManager::getInstance().getResource<iMaterial>(getResourceID());

    if (_ignoreUpdate ||
        material == nullptr)
    {
        return;
    }

    const auto ambient = _ambientColorChooser->getColor();
    const auto diffuse = _diffuseColorChooser->getColor();
    const auto specular = _specularColorChooser->getColor();
    const auto amissive = _emissiveColorChooser->getColor();

    material->setAmbient(iaColor3f(ambient._r, ambient._g, ambient._b));
    material->setDiffuse(iaColor3f(diffuse._r, diffuse._g, diffuse._b));
    material->setSpecular(iaColor3f(specular._r, specular._g, specular._b));
    material->setEmissive(iaColor3f(amissive._r, amissive._g, amissive._b));
    material->setShininess(_numberChooserShininess->getValue());

    for (int i = 0; i < 4; ++i)
    {
        auto id = _textureChooser[i]->getID();
        if (id.isValid())
        {
            material->setTexture(iResourceManager::getInstance().loadResource<iTexture>(id), i);
        }
        else
        {
            material->setTexture(nullptr, i);
        }
    }

    if(_shaderMaterialChooser->getShaderID().isValid())
    {
        material->setShader(iResourceManager::getInstance().loadResource<iShader>(_shaderMaterialChooser->getShaderID()));
    }
    else
    {
        material->setShader(nullptr);
    }

}

void UserControlResourceMaterial::onUpdateShaderUI()
{
    _shaderMaterialChooser->blockEvents();
    iMaterialPtr material = iResourceManager::getInstance().loadResource<iMaterial>(getResourceID());
    _preview->setPreviewMaterial(material);
    if (material->getShader() != nullptr)
    {
        _shaderMaterialChooser->setMaterial(material);
    }
    else
    {
        _shaderMaterialChooser->setShader(iResourceID::getInvalid());
    }
    _shaderMaterialChooser->unblockEvents();
}

void UserControlResourceMaterial::onUpdateUI()
{
    UserControlResource::onUpdateUI();

    iMaterialPtr material = iResourceManager::getInstance().loadResource<iMaterial>(getResourceID());

    _ignoreUpdate = true;

    _ambientColorChooser->setColor(material->getAmbient());
    _diffuseColorChooser->setColor(material->getDiffuse());
    _specularColorChooser->setColor(material->getSpecular());
    _emissiveColorChooser->setColor(material->getEmissive());

    _sliderShininess->setValue(material->getShininess());
    _numberChooserShininess->setValue(material->getShininess());

    for (int i = 0; i < 4; ++i)
    {
        if (material->hasTextureUnit(i))
        {
            _textureChooser[i]->setID(material->getTexture(i)->getID());
        }
        else
        {
            _textureChooser[i]->setID(iResourceID::getInvalid());
        }
    }

    _ignoreUpdate = false;

    onUpdateShaderUI();    
}

void UserControlResourceMaterial::onUpdateMaterial(const iWidgetPtr source)
{
    if (iResourceManager::getInstance().isEngineResource(getResourceID()))
    {
        return;
    }

    if (source == _sliderShininess)
    {
        _numberChooserShininess->setValue(_sliderShininess->getValue());
    }
    else
    {
        _sliderShininess->setValue(_numberChooserShininess->getValue());
    }
    
    onUpdateResource();

    onUpdateShaderUI();
}
