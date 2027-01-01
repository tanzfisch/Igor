// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/components/iLODSwitchComponent.h>

#include <igor/entities/iEntityScene.h>

#include <algorithm>

namespace igor
{
    iEntityComponentPtr iLODSwitchComponent::createInstance()
    {
        return new iLODSwitchComponent();
    }

    const iaString &iLODSwitchComponent::getTypeName()
    {
        static const iaString name("igor_lod_switch_component");
        return name;
    }

    const iaString &iLODSwitchComponent::getDisplayName()
    {
        static const iaString name("LOD Switch");
        return name;
    }

    const iaString &iLODSwitchComponent::getCategory()
    {
        static const iaString category("Spatial");
        return category;
    }

    iEntityComponentPtr iLODSwitchComponent::getCopy()
    {
        auto copy = new iLODSwitchComponent();
        copy->_thresholds = _thresholds;
        copy->_triggers = _triggers;
        return copy;
    }

    void iLODSwitchComponent::setThresholds(const iEntityID &childID, float64 minDistance, float64 maxDistance)
    {
        _thresholds[childID] = {minDistance, maxDistance};
        increaseVersion();
    }

    void iLODSwitchComponent::setThresholds(iEntityPtr child, float64 minDistance, float64 maxDistance)
    {
        con_assert(child != nullptr, "zero pointer");
        setThresholds(child->getID(), minDistance, maxDistance);
    }

    void iLODSwitchComponent::removeThresholds(const iEntityID &childID)
    {
        _thresholds.erase(childID);
        increaseVersion();
    }

    const std::unordered_map<iEntityID, iLODThreshold> &iLODSwitchComponent::getThresholds() const
    {
        return _thresholds;
    }

    void iLODSwitchComponent::addTrigger(const iEntityID &triggerID)
    {
        if (std::find(_triggers.begin(), _triggers.end(), triggerID) == _triggers.end())
        {
            _triggers.push_back(triggerID);
            increaseVersion();
        }
    }

    void iLODSwitchComponent::removeTrigger(const iEntityID &triggerID)
    {
        auto iter = std::find(_triggers.begin(), _triggers.end(), triggerID);
        if (iter != _triggers.end())
        {
            _triggers.erase(iter);
            increaseVersion();
        }
    }

    const std::vector<iEntityID> &iLODSwitchComponent::getTriggers() const
    {
        return _triggers;
    }

    void iLODSwitchComponent::update(float64 distance)
    {
        if (getEntity() == nullptr)
        {
            return;
        }

        auto scene = getEntity()->getScene();
        if (scene == nullptr)
        {
            return;
        }

        for (const auto &pair : _thresholds)
        {
            iEntityPtr child = scene->getEntity(pair.first);
            if (child == nullptr)
            {
                continue;
            }

            const bool shouldBeActive = (distance >= pair.second._min && distance < pair.second._max);
            if (child->isLocallyActive() != shouldBeActive)
            {
                child->setActive(shouldBeActive);
            }
        }
    }

    std::vector<iaString> iLODSwitchComponent::getInfo() const
    {
        std::vector<iaString> result = iEntityComponent::getInfo();
        result.push_back(iaString("Thresholds: ") + iaString::toString(_thresholds.size()));
        result.push_back(iaString("Triggers: ") + iaString::toString(_triggers.size()));
        return result;
    }
}
