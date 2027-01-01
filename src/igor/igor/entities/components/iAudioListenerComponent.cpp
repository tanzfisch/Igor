// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/components/iAudioListenerComponent.h>

#include <igor/audio/iAudio.h>

namespace igor
{
    iEntityComponentPtr iAudioListenerComponent::createInstance()
    {
        return new iAudioListenerComponent();
    }

    const iaString &iAudioListenerComponent::getTypeName()
    {
        static const iaString name("igor_audio_listener_component");
        return name;
    }

    const iaString &iAudioListenerComponent::getDisplayName()
    {
        static const iaString name("Audio Listener");
        return name;
    }

    const iaString &iAudioListenerComponent::getCategory()
    {
        static const iaString category("Audio");
        return category;
    }

    iEntityComponentPtr iAudioListenerComponent::getCopy()
    {
        auto copy = new iAudioListenerComponent();
        copy->_activeListener = _activeListener;
        return copy;
    }

    void iAudioListenerComponent::setActiveListener(bool active)
    {
        _activeListener = active;
        increaseVersion();
    }

    bool iAudioListenerComponent::isActiveListener() const
    {
        return _activeListener;
    }

    void iAudioListenerComponent::updateTransform(const iaMatrixd &worldMatrix)
    {
        iaVector3d velocity;
        if (_hasLastMatrix)
        {
            velocity = _lastWorldMatrix._pos - worldMatrix._pos;
            if (velocity.length2() > 100.0 * 100.0)
            {
                velocity.set(0.0, 0.0, 0.0);
            }
        }

        _lastWorldMatrix = worldMatrix;
        _hasLastMatrix = true;

        if (_activeListener && iAudio::isInstantiated())
        {
            iAudio::getInstance().updateListener(_lastWorldMatrix, velocity);
        }
    }

    std::vector<iaString> iAudioListenerComponent::getInfo() const
    {
        std::vector<iaString> result = iEntityComponent::getInfo();
        result.push_back(_activeListener ? iaString("Active") : iaString("Inactive"));
        return result;
    }
}
