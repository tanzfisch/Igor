// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/iEntity.h>

#include <igor/entities/iEntityScene.h>
#include <igor/entities/iEntitySystemModule.h>

#include <algorithm>

namespace igor
{

    iEntity::iEntity(const iaString &name)
        : _name(name)
    {
    }

    iEntity::~iEntity()
    {
        removeParent();

        const auto children = _children;
        for (auto child : children)
        {
            child->removeParent();
            _scene->destroyEntity(child);
        }

        const auto inactiveChildren = _inactiveChildren;
        for (auto child : inactiveChildren)
        {
            child->removeParent();
            _scene->destroyEntity(child);
        }

        clearComponents();
    }

    const std::vector<std::type_index> iEntity::getComponentTypes()
    {
        std::vector<std::type_index> result;
        _mutex.lock();
        for (const auto &pair : _components)
        {
            result.push_back(pair.first);
        }
        _mutex.unlock();

        return result;
    }

    iEntityComponentPtr iEntity::getComponent(const std::type_index &typeID) const
    {
        auto iter = _components.find(typeID);
        if (iter == _components.end())
        {
            return nullptr;
        }

        return iter->second;
    }

    void iEntity::setName(const iaString &name)
    {
        if (_name == name)
        {
            return;
        }

        _name = name;

        iEntitySystemModule::getInstance().getEntityNameChangedEvent()(this);
    }

    void iEntity::addComponent(const std::type_index &typeID, iEntityComponentPtr component)
    {
        con_assert(component != nullptr, "zero pointer");

        _mutex.lock();
        auto iter = _components.find(typeID);
        if (iter != _components.end())
        {
            con_err("component already exists");
            _mutex.unlock();
            return;
        }

        _components[typeID] = component;
        component->_entity = this;

        if (!isActive() && component->_state == iEntityComponentState::Unloaded)
        {
            component->_state = iEntityComponentState::UnloadedInactive;
        }

        _unloadedComponents.emplace_back(typeID, component);
        _mutex.unlock();

        componentToProcess(typeID);
    }

    void iEntity::componentToProcess(const std::type_index &typeID)
    {
        _scene->onComponentToProcess(this, typeID);
    }

    bool iEntity::processComponents()
    {
        _mutex.lock();
        auto componentsToProcess = std::move(_unloadedComponents);
        _mutex.unlock();

        if (componentsToProcess.empty())
        {
            return true;
        }

        std::vector<std::pair<std::type_index, iEntityComponentPtr>> remainUnloaded;

        bool changed = false;

        for (const auto &pair : componentsToProcess)
        {
            iEntityComponentPtr component = pair.second;
            con_assert(component->_state == iEntityComponentState::Unloaded || component->_state == iEntityComponentState::UnloadedInactive, "invalid state");

            bool asyncLoad = false;

            bool success = component->onLoad(this, asyncLoad);
            if (success)
            {
                if (isActive())
                {
                    component->onActivate(this);
                    component->_state = iEntityComponentState::Active;
                }
                else
                {
                    component->onActivate(this);
                    component->onDeactivate(this);
                    component->_state = iEntityComponentState::Inactive;
                }

                changed = true;
                _scene->onComponentAdded(this, pair.first);
            }
            else
            {
                if (!asyncLoad)
                {
                    component->_state = iEntityComponentState::LoadFailed;
                    con_err("load of component " << pair.first.name() << " failed");
                }
                else
                {
                    // keep in queue
                    remainUnloaded.push_back(pair);
                }
            }
        }

        const bool processAgain = !remainUnloaded.empty();

        if (processAgain)
        {
            _mutex.lock();
            _unloadedComponents.insert(_unloadedComponents.end(), remainUnloaded.begin(), remainUnloaded.end());
            _mutex.unlock();
        }

        if (changed)
        {
            _componentMask = calcComponentMask();
            onEntityStructureChanged();
        }

        return !processAgain;
    }

    void iEntity::destroyComponent(const std::type_index &typeID)
    {
        _scene->onComponentToRemove(this, typeID);

        _mutex.lock();
        auto iter = _components.find(typeID);
        if (iter == _components.end())
        {
            _mutex.unlock();
            return;
        }

        auto component = iter->second;
        _components.erase(iter);
        _mutex.unlock();

        if (component->_state == iEntityComponentState::Active)
        {
            component->onDeactivate(this);
            component->_state = iEntityComponentState::Inactive;
            component->onUnLoad(this);
            component->_state = iEntityComponentState::Unloaded;
        }
        else if (component->_state == iEntityComponentState::Inactive)
        {
            component->onUnLoad(this);
            component->_state = iEntityComponentState::Unloaded;
        }
        else if (component->_state == iEntityComponentState::Unloaded ||
                 component->_state == iEntityComponentState::UnloadedInactive)
        {
            _mutex.lock();
            auto iter = std::find_if(_unloadedComponents.begin(), _unloadedComponents.end(),
                                     [component](const std::pair<std::type_index, iEntityComponentPtr> &element)
                                     {
                                         return component == element.second;
                                     });

            if (iter != _unloadedComponents.end())
            {
                _unloadedComponents.erase(iter);
            }
            _mutex.unlock();
        }

        delete component;

        _componentMask = calcComponentMask();

        _scene->onComponentRemoved(this, typeID);
    }

    void iEntity::reloadComponent(const std::type_index &typeID)
    {
        _mutex.lock();
        auto iter = _components.find(typeID);
        if (iter == _components.end())
        {
            _mutex.unlock();
            con_err("trying to reload component that does not exist");
            return;
        }

        auto component = iter->second;
        _mutex.unlock();

        con_assert(component->_state == iEntityComponentState::Active || component->_state == iEntityComponentState::Inactive, "invalid state");

        const bool active = component->_state == iEntityComponentState::Active;

        if (active)
        {
            component->onDeactivate(this);
        }

        component->onUnLoad(this);
        component->_state = active ? iEntityComponentState::Unloaded : iEntityComponentState::UnloadedInactive;

        _mutex.lock();
        _unloadedComponents.emplace_back(typeID, component);
        _mutex.unlock();

        componentToProcess(typeID);
    }

    void iEntity::onEntityStructureChanged()
    {
        _scene->onEntityStructureChanged(this);

        iEntitySystemModule::getInstance().getEntityChangedEvent()(this);
    }

    void iEntity::clearComponents()
    {
        _mutex.lock();
        const auto components = _components;
        _mutex.unlock();
        for (const auto &pair : components)
        {
            destroyComponent(pair.first);
        }

        onEntityStructureChanged();
    }

    iEntityIDPath iEntity::getIDPath() const
    {
        iEntityIDPath result;

        result += _id;

        iEntityPtr parent = getParent();
        while (parent != nullptr)
        {
            result += parent->getID();
            parent = parent->getParent();
        }
        result.reverse();

        return result;
    }

    const iEntityID &iEntity::getID() const
    {
        return _id;
    }

    const iaString &iEntity::getName() const
    {
        return _name;
    }

    void iEntity::addScript(const iScriptPtr script)
    {
        iScriptComponent *scriptComponent = getComponent<iScriptComponent>();
        if (scriptComponent == nullptr)
        {
            scriptComponent = static_cast<iScriptComponent *>(addComponent(new iScriptComponent()));
        }

        scriptComponent->addScript(script);
    }

    void iEntity::addScript(const iScriptDelegate &delegate)
    {
        iScriptComponent *scriptComponent = getComponent<iScriptComponent>();
        if (scriptComponent == nullptr)
        {
            scriptComponent = static_cast<iScriptComponent *>(addComponent(new iScriptComponent()));
        }

        scriptComponent->addScript(delegate);
    }

    void iEntity::removeScript(const iScriptDelegate &delegate)
    {
        iScriptComponent *scriptComponent = getComponent<iScriptComponent>();

        if (scriptComponent == nullptr)
        {
            con_err("no script component available");
            return;
        }

        scriptComponent->removeScript(delegate);

        if (!scriptComponent->getScripts().empty())
        {
            return;
        }

        destroyComponent<iScriptComponent>();
    }

    iEntityScenePtr iEntity::getScene() const
    {
        return _scene;
    }

    void iEntity::setParent(iEntityPtr parent)
    {
        if (parent == nullptr)
        {
            con_err("invalid pointer");
            return;
        }

        if (parent->getScene() != getScene())
        {
            con_err("incompatible scene");
            return;
        }

        const bool wasActive = isActive();

        removeParent();

        _parent = parent;
        _parent->_children.push_back(this);

        const bool active = isActive();
        if (wasActive != active)
        {
            updateActiveComponents(active);
        }

        setDirtyHierarchy();
        iEntitySystemModule::getInstance().getHierarchyChangedEvent()(_scene);
    }

    void iEntity::setParent(const iEntityID &parentID)
    {
        iEntityPtr parent = _scene->getEntity(parentID);
        setParent(parent);
    }

    void iEntity::removeParent()
    {
        if (_parent == nullptr)
        {
            return;
        }

        auto &children = _parent->_children;
        auto iter = std::find(children.begin(), children.end(), this);
        if (iter != children.end())
        {
            children.erase(iter);
        }
        else
        {
            auto &inactiveChildren = _parent->_inactiveChildren;
            auto inactiveIter = std::find(inactiveChildren.begin(), inactiveChildren.end(), this);
            if (inactiveIter != inactiveChildren.end())
            {
                inactiveChildren.erase(inactiveIter);
            }
        }

        _parent = _scene->_root;
        iEntitySystemModule::getInstance().getHierarchyChangedEvent()(_scene);
    }

    iEntityPtr iEntity::getParent() const
    {
        if (_parent == _scene->_root || _parent == nullptr)
        {
            return nullptr;
        }

        return _parent;
    }

    bool iEntity::hasParent() const
    {
        return _parent != _scene->_root && _parent != nullptr;
    }

    const std::vector<iEntityPtr> &iEntity::getChildren() const
    {
        return _children;
    }

    const std::vector<iEntityPtr> &iEntity::getInactiveChildren() const
    {
        return _inactiveChildren;
    }

    void iEntity::setActiveExclusive(bool active)
    {
        setActive(active);

        if (!hasParent())
        {
            return;
        }

        if (!active)
        {
            auto inactiveChildren = _parent->_inactiveChildren;
            for (const auto &sibling : inactiveChildren)
            {
                if (sibling == this)
                {
                    continue;
                }
                sibling->setActive(true);
            }
        }
        else
        {
            auto children = _parent->_children;
            for (const auto &sibling : children)
            {
                if (sibling == this)
                {
                    continue;
                }
                sibling->setActive(false);
            }
        }
    }

    void iEntity::setActive(bool active)
    {
        if (isLocallyActive() == active)
        {
            return;
        }

        if (_parent != nullptr)
        {
            if (active)
            {
                auto &inactiveChildren = _parent->_inactiveChildren;
                auto iter = std::find(inactiveChildren.begin(), inactiveChildren.end(), this);
                if (iter != inactiveChildren.end())
                {
                    inactiveChildren.erase(iter);
                    _parent->_children.push_back(this);
                }
            }
            else
            {
                auto &children = _parent->_children;
                auto iter = std::find(children.begin(), children.end(), this);
                if (iter != children.end())
                {
                    children.erase(iter);
                    _parent->_inactiveChildren.push_back(this);
                }
            }
        }

        // an inactive ancestor keeps this entity's components inactive
        if (_parent != nullptr && !_parent->isActive())
        {
            onEntityStructureChanged();
            setDirtyHierarchy();
            return;
        }

        updateActiveComponents(active);
    }

    void iEntity::updateActiveComponents(bool active)
    {
        bool componentsChanged = false;

        if (active)
        {
            // activate components
            for (const auto &pair : _components)
            {
                iEntityComponentPtr component = pair.second;
                if (component->_state == iEntityComponentState::Inactive)
                {
                    component->onActivate(this);
                    component->_state = iEntityComponentState::Active;
                    componentsChanged = true;
                }
                else if (component->_state == iEntityComponentState::UnloadedInactive)
                {
                    component->_state = iEntityComponentState::Unloaded;
                    componentsChanged = true;
                }
            }

            // activate components of locally active children
            auto children = getChildren(); // make copy
            for (auto child : children)
            {
                child->updateActiveComponents(true);
            }
        }
        else
        {
            // deactivate components
            for (const auto &pair : _components)
            {
                iEntityComponentPtr component = pair.second;
                if (component->_state == iEntityComponentState::Active)
                {
                    component->onDeactivate(this);
                    component->_state = iEntityComponentState::Inactive;
                    componentsChanged = true;
                }
                else if (component->_state == iEntityComponentState::Unloaded)
                {
                    component->_state = iEntityComponentState::UnloadedInactive;
                    componentsChanged = true;
                }
            }

            // deactivate components of locally active children
            auto children = getChildren(); // make copy
            for (auto child : children)
            {
                child->updateActiveComponents(false);
            }
        }

        if (componentsChanged)
        {
            _componentMask = calcComponentMask();
        }

        onEntityStructureChanged();

        setDirtyHierarchy();
    }

    bool iEntity::isLocallyActive() const
    {
        if (_parent == nullptr)
        {
            return true;
        }

        if (_parent == _scene->_root)
        {
            const auto &inactiveSiblings = _parent->getInactiveChildren();
            return std::find(inactiveSiblings.begin(), inactiveSiblings.end(), this) == inactiveSiblings.end();
        }

        const auto &siblings = _parent->getChildren();
        return std::find(siblings.begin(), siblings.end(), this) != siblings.end();
    }

    bool iEntity::isActive() const
    {
        const iEntity *entity = this;
        while (entity != nullptr)
        {
            if (!entity->isLocallyActive())
            {
                return false;
            }
            entity = entity->_parent;
        }

        return true;
    }

    iEntityComponentMask iEntity::calcComponentMask(const std::vector<std::type_index> &types)
    {
        iEntityComponentMask result = 0;
        auto &esm = iEntitySystemModule::getInstance();

        for (const auto &type : types)
        {
            result |= esm.getComponentMask(type);
        }

        return result;
    }

    iEntityComponentMask iEntity::calcComponentMask()
    {
        iEntityComponentMask result = 0;
        auto &esm = iEntitySystemModule::getInstance();

        _mutex.lock();
        for (const auto &pair : _components)
        {
            iEntityComponentPtr component = pair.second;
            if (component->_state == iEntityComponentState::Active ||
                component->_state == iEntityComponentState::Inactive)
            {
                result |= esm.getComponentMask(pair.first);
            }
        }
        _mutex.unlock();

        return result;
    }

    iEntityComponentMask iEntity::getComponentMask() const
    {
        return _componentMask;
    }

    bool iEntity::isHierarchyDirty() const
    {
        return _dirtyHierarchy;
    }

    void iEntity::resetDirtyHierarchy()
    {
        _dirtyHierarchy = false;
    }

    void iEntity::setDirtyHierarchy()
    {
        _dirtyHierarchy = true;

        if (_parent != nullptr)
        {
            _parent->setDirtyHierarchyUp();
        }

        for (uint32 i = 0; i < _children.size(); ++i)
        {
            _children[i]->setDirtyHierarchyDown();
        }
    }

    void iEntity::setDirtyHierarchyUp()
    {
        if (_dirtyHierarchy)
        {
            return;
        }

        _dirtyHierarchy = true;

        if (_parent != nullptr)
        {
            _parent->setDirtyHierarchyUp();
        }
    }

    void iEntity::setDirtyHierarchyDown()
    {
        if (_dirtyHierarchy)
        {
            return;
        }

        _dirtyHierarchy = true;

        for (auto child : _children)
        {
            child->setDirtyHierarchyDown();
        }
    }

    bool iEntity::isRoot() const
    {
        return _scene->_root == this;
    }
}