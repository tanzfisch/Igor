// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/components/iSkyBoxComponent.h>

namespace igor
{
    iSkyBoxComponent::iSkyBoxComponent(iTexturePtr texture, float64 boxSize)
        : _texture(texture), _boxSize(boxSize)
    {
    }

    iEntityComponentPtr iSkyBoxComponent::createInstance()
    {
        return new iSkyBoxComponent();
    }

    const iaString &iSkyBoxComponent::getTypeName()
    {
        static const iaString name("igor_skybox_component");
        return name;
    }

    const iaString &iSkyBoxComponent::getDisplayName()
    {
        static const iaString name("Sky Box");
        return name;
    }

    const iaString &iSkyBoxComponent::getCategory()
    {
        static const iaString category("Rendering");
        return category;
    }

    iEntityComponentPtr iSkyBoxComponent::getCopy()
    {
        return new iSkyBoxComponent(_texture, _boxSize);
    }

    void iSkyBoxComponent::setTexture(iTexturePtr texture)
    {
        _texture = texture;
        if (_skyBox != nullptr)
        {
            _skyBox->setTexture(_texture);
        }
        increaseVersion();
    }

    iTexturePtr iSkyBoxComponent::getTexture() const
    {
        return _texture;
    }

    void iSkyBoxComponent::setBoxSize(float64 boxSize)
    {
        _boxSize = boxSize;
        if (_skyBox != nullptr)
        {
            _skyBox->setBoxSize(static_cast<float32>(_boxSize));
        }
        increaseVersion();
    }

    float64 iSkyBoxComponent::getBoxSize() const
    {
        return _boxSize;
    }

    void iSkyBoxComponent::render()
    {
        if (_skyBox == nullptr)
        {
            _skyBox = std::make_unique<iSkyBox>();
            _skyBox->setBoxSize(static_cast<float32>(_boxSize));
            if (_texture != nullptr)
            {
                _skyBox->setTexture(_texture);
            }
        }

        _skyBox->render();
    }

    std::vector<iaString> iSkyBoxComponent::getInfo() const
    {
        std::vector<iaString> result = iEntityComponent::getInfo();
        result.push_back(iaString("BoxSize: ") + iaString::toString(_boxSize));
        return result;
    }
}
