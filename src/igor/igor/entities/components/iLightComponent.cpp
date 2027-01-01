// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/components/iLightComponent.h>

namespace igor
{
    std::wostream &operator<<(std::wostream &stream, iLightType lightType)
    {
        const static std::wstring text[] = {
            L"Directional",
            L"Point",
            L"Undefined"};

        stream << text[static_cast<int>(lightType)];

        return stream;
    }

    iLightComponent::iLightComponent()
    {
    }

    iEntityComponentPtr iLightComponent::createInstance()
    {
        return new iLightComponent();
    }

    const iaString& iLightComponent::getTypeName()
    {
        static const iaString name("igor_light_component");
        return name;
    }     

    const iaString& iLightComponent::getDisplayName()
    {
        static const iaString name("Light");
        return name;
    }

    const iaString& iLightComponent::getCategory()
    {
        static const iaString category("Rendering");
        return category;
    }

    iEntityComponentPtr iLightComponent::getCopy()
    {
        iLightComponent *component = new iLightComponent();
        component->_ambient = _ambient;
        component->_diffuse = _diffuse;
        component->_specular = _specular;
        component->_type = _type;
        return component;
    }

    void iLightComponent::setType(iLightType type)
    {
        _type = type;
        increaseVersion();
    }

    iLightType iLightComponent::getType() const
    {
        return _type;
    }

    iaColor3f &iLightComponent::getAmbient()
    {
        return _ambient;
    }

    void iLightComponent::setDiffuse(float32 r, float32 g, float32 b)
    {
        setDiffuse(iaColor3f(r, g, b));
    }

    void iLightComponent::setAmbient(float32 r, float32 g, float32 b)
    {
        setAmbient(iaColor3f(r, g, b));
    }

    void iLightComponent::setSpecular(float32 r, float32 g, float32 b)
    {
        setSpecular(iaColor3f(r, g, b));
    }

    void iLightComponent::setAmbient(const iaColor3f &color)
    {
        _ambient = color;
        increaseVersion();
    }

    iaColor3f &iLightComponent::getDiffuse()
    {
        return _diffuse;
    }

    void iLightComponent::setDiffuse(const iaColor3f &color)
    {
        _diffuse = color;
        increaseVersion();
    }

    iaColor3f &iLightComponent::getSpecular()
    {
        return _specular;
    }

    void iLightComponent::setSpecular(const iaColor3f &color)
    {
        _specular = color;
        increaseVersion();
    }

    std::vector<iaString> iLightComponent::getInfo() const
    {
        std::vector<iaString> result = iEntityComponent::getInfo();

        std::wstringstream stream;
        stream << getType();
        result.push_back(iaString("Type: ") + stream.str().c_str());

        return result;
    }        
}