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

#ifndef IGOR_ENTITY_SCENE_H
#define IGOR_ENTITY_SCENE_H

#include <igor/entities/iEntitySystem.h>
#include <igor/data/iQuadtree.h>
#include <igor/data/iOctree.h>

#include <iaux/data/iaUUID.h>
#include <iaux/data/iaRectangle.h>
using namespace iaux;

#include <unordered_map>
#include <cstring>

namespace igor
{
	class iCameraSystem;

	/*! entity scene id
	 */
	typedef iaUUID iEntitySceneID;

	/*! entity selection change event
	 */
	IGOR_EVENT_DEFINITION(iEntitySelectionChange, const iEntitySceneID &, const std::vector<iEntityID> &);

	/*! entity scene
	 */
	class IGOR_API iEntityScene
	{
		friend class iEntitySystemModule;
		friend class iEntity;
		friend class iView;
		friend class iEntityTraverser;
		friend class iPrefabIO;

	public:
		/*! default half edge length of the octree created for a scene when no octree volume is given
		*/
		static constexpr float64 DEFAULT_OCTREE_HALF_EDGE = 1000000.0;

		/*! default maximum depth of the octree created for a scene when no octree is given
		*/
		static constexpr uint32 DEFAULT_OCTREE_MAX_DEPTH = 20;

		/*! ctor

		\param name the name of the scene
		*/
		iEntityScene(const iaString &name);

		/*! dtor clean up
		 */
		~iEntityScene();

		/*! sets name of scene

		\param name the name of the scene
		*/
		void setName(const iaString &name);

		/*! \returns name of the scene
		 */
		const iaString &getName() const;

		/*! creates an entity, adds it to this scene and returns it

		ownership stays with the scene

		\param name the name of this entity
		\param id optional id to override the generated one

		\returns newly created entity
		*/
		iEntityPtr createEntity(const iaString &name = "", const iEntityID &id = iEntityID::getInvalid());

		/*! create entity from existing one

		\param srcEntity the source entity to create a copy from
		\param copyID if true also copy the ID of the original entity else generate a new id
		\returns newly created entity
		*/
		iEntityPtr createEntity(iEntityPtr srcEntity, bool copyID = false);

		/*! \returns entity for given entity ID. zero if not found
		\param entityID the given entity ID
		*/
		iEntityPtr getEntity(iEntityID entityID);

		/*! \returns the root entity
		 */
		iEntityPtr getRootEntity() const;

		/*! \returns all entities with camera component

		only if iCameraSystem was added to this scene
		*/
		std::vector<iEntityPtr> getCameras() const;

		/*! \returns active camera
		 */
		iEntityPtr getActiveCamera() const;

		/*! destroys given entity

		\param entity the given entity
		*/
		void destroyEntity(iEntityPtr entity);

		/*! destroys given entity by id

		\param entityID the given entity id
		*/
		void destroyEntity(iEntityID entityID);

		/*! \returns entity scene id
		 */
		const iEntitySceneID &getID() const;

		/*! initialize quadtree which makes it available for use

		\param rect area of the whole quadtree
		\param splitThreshold threshold count of objects on a node before splitting the node
		\param maxDepth the maximum depth of the tree
		*/
		void initializeQuadtree(const iaRectangled &rect, const uint32 splitThreshold = 4, const uint32 maxDepth = 16);

		/*! \returns internal quadtree
		 */
		iQuadtreed &getQuadtree() const;

		/*! \returns true if quadtree present
		 */
		bool hasQuadtree() const;

		/*! initialize octree which makes it available for use

		\param cube volume of the whole octree
		\param splitThreshold threshold count of objects on a node before splitting the node
		\param maxDepth the maximum depth of the tree
		*/
		void initializeOctree(const iAACubed &cube, const uint32 splitThreshold = 8, const uint32 maxDepth = 16);

		/*! \returns internal octree
		 */
		iOctreed &getOctree() const;

		/*! \returns true if octree present
		 */
		bool hasOctree() const;

		/*! add system

		\param systemName the system to add
		*/
		void addSystem(const iaString &systemName);

		/*! remove system

		\param systemName the system to remove
		*/
		void removeSystem(const iaString &systemName);

		/*! \returns list of systems running on this scene
		 */
		const std::vector<iaString> getSystems();

		/*! \returns system for given type or nullptr if the system is not present
		 */
		template <typename T>
		T *getSystem();

		/*! \returns system instance by type name or nullptr if not present

		\param systemName type name of the system to look up
		*/
		iEntitySystemPtr getSystem(const iaString &systemName);

		/*! empty out scene
		 */
		void clear();

		/*! \returns all entities ordered by name

		This is slow. Don't use it unless you really have to
		 */
		const std::vector<iEntityPtr> getEntities();

		/*! sets selection on this scene

		\param selection the entity IDs to select
		*/
		void setSelection(const std::vector<iEntityID> &selection);

		/*! \returns selected entities
		 */
		const std::vector<iEntityID> &getSelection() const;

		/*! clears current selection
		 */
		void clearSelection();

		/*! \returns entity selection change event
		 */
		iEntitySelectionChangeEvent &getEntitySelectionChangeEvent();

		/*! cut selected entities
		 */
		void cut();

		/*! copy selected entities
		 */
		void copy();

		/*! copy selected entities
		 */
		void paste();

		/*! duplicate selected entities
		 */
		void duplicate();

		/*! cut given entities

		assumes entities match given scene

		\param sceneID the given scene
		\param entities the given entities
		*/
		static void cut(const iEntitySceneID &sceneID, const std::vector<iEntityID> &entities);

		/*! copy given entities

		assumes entities match given scene

		\param sceneID the given scene
		\param entities the given entities
		*/
		static void copy(const iEntitySceneID &sceneID, const std::vector<iEntityID> &entities);

		/*! paste clipboard to given scene and entity

		assumes entity matches given scene

		\param sceneID the given scene
		\param entityID the given entity
		*/
		static void paste(const iEntitySceneID &sceneID, const iEntityID &entityID);

		/*! duplicate given entities from given scene

		assumes entities match given scene

		\param sceneID the given scene
		\param entities the given entities
		*/
		static void duplicate(const iEntitySceneID &sceneID, const std::vector<iEntityID> &entities);

	private:
		/*! entity scene id
		 */
		iEntitySceneID _id;

		/*! name of the scene
		 */
		iaString _name;

		/*! map of entities
		 */
		std::unordered_map<iEntityID, iEntityPtr> _entities;

		/*! entity delete queue
		 */
		std::vector<iEntityPtr> _deleteQueue;

		/*! delete queue mutex
		 */
		iaMutex _deleteQueueMutex;

		/*! entity process queue
		 */
		std::vector<iEntityPtr> _processQueue;

		/*! process queue mutex
		 */
		iaMutex _processQueueMutex;

		/*! keep one specialized root entity for tree traversal
		 */
		iEntityPtr _root = nullptr;

		/*! list of systems
		 */
		std::array<std::vector<std::pair<iaString, iEntitySystemPtr>>, (int)iEntitySystemStage::StageCount> _systems;

		/*! systems mutex
		 */
		iaMutex _systemsMutex;

		/*! quadtree
		 */
		std::unique_ptr<iQuadtreed> _quadtree;

		/*! octree
		 */
		std::unique_ptr<iOctreed> _octree;

		/*! pointer to camera system if it was added
		 */
		iCameraSystem *_cameraSystem = nullptr;

		/*! the render engine to use in render update stage
		 */
		iRenderEnginePtr _renderEngine = nullptr;

		/*! handle multi thread access to scene
		 */
		iaMutex _mutex;

		/*! list of selected entities
		 */
		std::vector<iEntityID> _selection;

		/*! the entity selection changed event
		 */
		iEntitySelectionChangeEvent _entitySelectionChangedEvent;

		/*! sets render engine

		\param renderEngine the render engine to set
		*/
		void setRenderEngine(iRenderEnginePtr renderEngine);

		/*! flush entity delete queue
		 */
		void flushQueues();

		/*! updates systems

		\param time simulation frame time
		\param stage what stage to update
		 */
		void onUpdate(const iaTime &time, iEntitySystemStage stage);

		/*! called when a component is to be processed (usually when being added)

		\param entity pointer of entity
		\param typeID type of component to be added
		*/
		void onComponentToProcess(iEntityPtr entity, const std::type_index &typeID);

		/*! callback to handle added component

		\param entity pointer of entity
		\param typeID type of added component
		*/
		void onComponentAdded(iEntityPtr entity, const std::type_index &typeID);

		/*! callback to handle removed component

		\param entity pointer of entity
		\param typeID type of removed component
		*/
		void onComponentRemoved(iEntityPtr entity, const std::type_index &typeID);

		/*! callback to handle component to be removed

		\param entity pointer of entity
		\param typeID type of component to be removed
		*/
		void onComponentToRemove(iEntityPtr entity, const std::type_index &typeID);

		/*! called after a bunch of components been added/removed

		\param entity the entity that has changed it's components
		*/
		void onEntityStructureChanged(iEntityPtr entity);

		/*! called when scene was deactivated
		*/
		void onDeactivate();

		/*! called when scene was activated
		*/
		void onActivate();

	};

	template <typename T>
	T *iEntityScene::getSystem()
	{
		return static_cast<T *>(getSystem(T::getTypeName()));
	}

} // igor

#endif // IGOR_ENTITY_SCENE_H