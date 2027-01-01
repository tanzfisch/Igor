// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/components/iAudioSourceComponent.h>

namespace igor
{
    iAudioSourceComponent::~iAudioSourceComponent()
    {
        if (_sourceCreated && iAudio::isInstantiated())
        {
            iAudio::getInstance().destroySource(_source);
            _sourceCreated = false;
        }
    }

    iEntityComponentPtr iAudioSourceComponent::createInstance()
    {
        return new iAudioSourceComponent();
    }

    const iaString &iAudioSourceComponent::getTypeName()
    {
        static const iaString name("igor_audio_source_component");
        return name;
    }

    const iaString &iAudioSourceComponent::getDisplayName()
    {
        static const iaString name("Audio Source");
        return name;
    }

    const iaString &iAudioSourceComponent::getCategory()
    {
        static const iaString category("Audio");
        return category;
    }

    iEntityComponentPtr iAudioSourceComponent::getCopy()
    {
        auto copy = new iAudioSourceComponent();
        copy->_sound = _sound;
        copy->_pitch = _pitch;
        copy->_gain = _gain;
        copy->_loop = _loop;
        return copy;
    }

    void iAudioSourceComponent::ensureSource()
    {
        if (_sourceCreated || !iAudio::isInstantiated())
        {
            return;
        }

        iAudio::getInstance().createSource(_source);
        _sourceCreated = true;

        iAudio::getInstance().setSourcePitch(_source, _pitch);
        iAudio::getInstance().setSourceGain(_source, _gain);
        iAudio::getInstance().setSourceLoop(_source, _loop);
        if (_sound != nullptr)
        {
            iAudio::getInstance().bindSource(_source, _sound);
        }
    }

    void iAudioSourceComponent::onActivate(iEntityPtr entity)
    {
        ensureSource();
    }

    void iAudioSourceComponent::onDeactivate(iEntityPtr entity)
    {
        if (_sourceCreated && iAudio::isInstantiated())
        {
            iAudio::getInstance().stopSource(_source);
        }
    }

    void iAudioSourceComponent::setSound(iSoundPtr sound)
    {
        _sound = sound;
        ensureSource();
        if (_sourceCreated && _sound != nullptr && iAudio::isInstantiated())
        {
            iAudio::getInstance().bindSource(_source, _sound);
        }
        increaseVersion();
    }

    iSoundPtr iAudioSourceComponent::getSound() const
    {
        return _sound;
    }

    void iAudioSourceComponent::play()
    {
        ensureSource();
        if (_sourceCreated && iAudio::isInstantiated())
        {
            iAudio::getInstance().playSource(_source);
        }
    }

    void iAudioSourceComponent::stop()
    {
        if (_sourceCreated && iAudio::isInstantiated())
        {
            iAudio::getInstance().stopSource(_source);
        }
    }

    void iAudioSourceComponent::setPitch(float32 pitch)
    {
        _pitch = pitch;
        if (_sourceCreated && iAudio::isInstantiated())
        {
            iAudio::getInstance().setSourcePitch(_source, _pitch);
        }
        increaseVersion();
    }

    float32 iAudioSourceComponent::getPitch() const
    {
        return _pitch;
    }

    void iAudioSourceComponent::setGain(float32 gain)
    {
        _gain = gain;
        if (_sourceCreated && iAudio::isInstantiated())
        {
            iAudio::getInstance().setSourceGain(_source, _gain);
        }
        increaseVersion();
    }

    float32 iAudioSourceComponent::getGain() const
    {
        return _gain;
    }

    void iAudioSourceComponent::setLoop(bool loop)
    {
        _loop = loop;
        if (_sourceCreated && iAudio::isInstantiated())
        {
            iAudio::getInstance().setSourceLoop(_source, _loop);
        }
        increaseVersion();
    }

    bool iAudioSourceComponent::isLooped() const
    {
        return _loop;
    }

    void iAudioSourceComponent::updateTransform(const iaMatrixd &worldMatrix)
    {
        ensureSource();
        iaVector3d velocity;
        if (_hasLastPosition)
        {
            velocity = _lastPosition - worldMatrix._pos;
        }
        _lastPosition = worldMatrix._pos;
        _hasLastPosition = true;

        if (_sourceCreated && iAudio::isInstantiated())
        {
            iAudio::getInstance().updateSource(_source, _lastPosition, velocity);
        }
    }

    std::vector<iaString> iAudioSourceComponent::getInfo() const
    {
        std::vector<iaString> result = iEntityComponent::getInfo();
        result.push_back(iaString("Pitch: ") + iaString::toString(_pitch) + " Gain: " + iaString::toString(_gain));
        return result;
    }
}
