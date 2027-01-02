//
//   ______                                |\___/|  /\___/\
//  /\__  _\                               )     (  )     (
//  \/_/\ \/       __      ___    _ __    =\     /==\     /=
//     \ \ \     /'_ `\   / __`\ /\`'__\    )   (    )   (
//      \_\ \__ /\ \L\ \ /\ \L\ \\ \ \/    /     \   /   \
//      /\_____\\ \____ \\ \____/ \ \_\   |       | /     \
//  ____\/_____/_\/___L\ \\/___/___\/_/____\__  _/__\__ __/________________
//                 /\____/                   ( (       ))
//                 \/___/  game engine        ) )     ((
//                                           (_(       \)
// (c) Copyright 2012-2026 by Martin A. Loga
//
// This library is free software; you can redistribute it and or modify it
// under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation; either version 3 of the License, or (at
// your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
// Lesser General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.If not, see <http://www.gnu.org/licenses/>.
//
// contact: igorgameengine@protonmail.com

#ifndef IGOR_ENTITY_H
#define IGOR_ENTITY_H

#include <igor/entities/components/iScriptComponent.h>
#include <igor/entities/iEntityIDPath.h>

#include <unordered_map>
#include <typeindex>

#include <atomic>

namespace igor
{
    /*! pointer to entity
     */
    class iEntity;
    typedef iEntity *iEntityPtr;

    /*! pointer to scene
     */
    class iEntityScene;
    typedef iEntityScene *iEntityScenePtr;

    /*! entity definition

    Igor uses the terms entity, component and system but it is not a classic entity component system or ECS.
    An entity is a hierarchical element in the scene with parents and children. It behaves more like a game object.
     */
    class IGOR_API iEntity
    {
        friend class iEntityScene;
        friend class iEntityTransformTraverser;
        friend class iTransformComponent;

    public:
        /*! \returns entity id
         */
        const iEntityID &getID() const;

        /*! \returns entity id path

        This is slow. Use with care
        */
        iEntityIDPath getIDPath() const;

        /*! sets name of entity

        \param name the name to set
        */
        void setName(const iaString &name);

        /*! \returns name of entity
         */
        const iaString &getName() const;

        /*! sets parent of this entity by id

        \param parentID the given parent id
        */
        void setParent(const iEntityID &parentID);

        /*! sets parent of this entity and marks this entity and its descendants for a world transform update

        \param parent the given parent
        */
        void setParent(iEntityPtr parent);

        /*! removes parent connection
         */
        void removeParent();

        /*! \returns parent
         */
        iEntityPtr getParent() const;

        /*! \returns true if entity has parent
         */
        bool hasParent() const;

        /*! \returns true if this is the root entity

        used for special case handling
        */
        bool isRoot() const;

        /*! \returns active children
         */
        const std::vector<iEntityPtr> &getChildren() const;

        /*! \returns inactive children
         */
        const std::vector<iEntityPtr> &getInactiveChildren() const;

        /*! sets wether and entity is active or not

        \param active if true entity will be active
        */
        void setActive(bool active);

        /*! sets wether and entity is active or not while at the same time make sure all siblings will be set to the opposite

        \param active if true entity will be active
        */
        void setActiveExclusive(bool active);

        /*! \returns true if entity itself is set active, regardless of its ancestors

        An entity can be active locally while one of its ancestors is inactive.
         */
        bool isLocallyActive() const;

        /*! \returns true if entity and all of its ancestors are active

        Components of an entity are only active then.
         */
        bool isActive() const;

        /*! \returns scene this entity belongs to
         */
        iEntityScenePtr getScene() const;

        /*! calculate type hash from component types

        \param types the types to use for calculation
        */
        static iEntityComponentMask calcComponentMask(const std::vector<std::type_index> &types);

        /*! \returns type hash of this entity
         */
        iEntityComponentMask getComponentMask() const;

        /*! add component

        entity takes ownership of component

        \param component the component to add
        \returns the new component
        */
        template <typename T>
        T *addComponent(T *component);

        /*! adds component with given type id

        entity takes ownership of component

        \param typeID the given type id
        \param component the component to add
        */
        void addComponent(const std::type_index &typeID, iEntityComponentPtr component);

        /*! \returns component for given type
         */
        template <typename T>
        T *getComponent() const;

        /*! \returns component for given type
        \param typeID the given type
        */
        iEntityComponentPtr getComponent(const std::type_index &typeID) const;

        /*! \returns component types
         */
        const std::vector<std::type_index> getComponentTypes();

        /*! destroys given component by type
         */
        template <typename T>
        void destroyComponent();

        /*! destroys given component by type
         */
        template <typename T>
        void reloadComponent();

        /*! adds script to entity

        \param script the script delegate to be added
        \param name the name of the script
        */
        void addScript(const iScriptDelegate &script);

        /*! adds script script to entity

        \param script the script script to be added
        \param name the name of the script
        */
        void addScript(const iScriptPtr script);

        /*! removes script from entity

        \param script the script to be removed
        */
        void removeScript(const iScriptDelegate &script);

        /*! removes all components
         */
        void clearComponents();

        /*! \returns true if hierarchy (including transforms) is dirty
         */
        bool isHierarchyDirty() const;

        /*! sets dirty flag up and down the hierarchy
         */
        void setDirtyHierarchy();

        /*! resets dirty flag on this entity
         */
        void resetDirtyHierarchy();

    private:
        /*! the entities id (unique)
         */
        iEntityID _id;

        /*! the entities name (non unique)
         */
        iaString _name;

        /*! scene this entity belongs to
         */
        iEntityScenePtr _scene = nullptr;

        /*! parent entity
         */
        iEntityPtr _parent = nullptr;

        /*! child entities
         */
        std::vector<iEntityPtr> _children;

        /*! inactive child entities
         */
        std::vector<iEntityPtr> _inactiveChildren;

        /*! true in case hierarchy (or transforms) is dirty
         */
        bool _dirtyHierarchy = true;

        /*! map of components
         */
        std::unordered_map<std::type_index, iEntityComponentPtr> _components;

        /*! added components end up in a queue first
         */
        std::vector<std::pair<std::type_index, iEntityComponentPtr>> _unloadedComponents;

        /*! type hash of entity
         */
        std::atomic<iEntityComponentMask> _componentMask;

        /*! mutex to protect the entity
         */
        iaMutex _mutex;

        /*! ctor with name

        \param name the name of this entity
        */
        iEntity(const iaString &name = "");

        /*! remove components
         */
        ~iEntity();

        /*! calculate type hash from component types

        \param components the components to use for calculation
        */
        iEntityComponentMask calcComponentMask();

        /*! flushes queues

        \returns true if all was processed. false if this needs to be called again
         */
        bool processComponents();

        /*! activates or deactivates the components of this entity and its locally active descendants

        Does not change the local active state of this entity or its descendants.
        \param active if true components will be active
        */
        void updateActiveComponents(bool active);

        /*! destroy component by type id

        \param typeID the components type id
        */
        void destroyComponent(const std::type_index &typeID);

        /*! reload component by type id

        \param typeID the components type id
        */
        void reloadComponent(const std::type_index &typeID);

        /*! called for component that is about to be added

        \param typeID the components type id
        */
        void componentToProcess(const std::type_index &typeID);

        /*! notifies scene that the structure of the entity has changed

        * components
        * active/inactive
        * parent/child relationship
         */
        void onEntityStructureChanged();

        /*! sets dirty flag up the hierarchy
         */
        void setDirtyHierarchyUp();

        /*! sets dirty flag down the hierarchy
         */
        void setDirtyHierarchyDown();
    };

#include <igor/entities/iEntity.inl>

} // namespace igor

#endif // IGOR_ENTITY_H