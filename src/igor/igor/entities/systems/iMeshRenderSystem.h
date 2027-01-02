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

#ifndef IGOR_MESH_RENDER_SYSTEM_H
#define IGOR_MESH_RENDER_SYSTEM_H

#include <igor/entities/iEntitySystem.h>

namespace igor
{

	/*! mesh render system

	Entities with an octree component are frustum culled through the scene octree.
	Active mesh entities without an octree component are rendered directly.
	*/
	class iMeshRenderSystem : public iEntitySystem
	{
	public:
		/*! init types
		*/
		iMeshRenderSystem();

        /*! creates instance of this system type
         */
        static iEntitySystemPtr createInstance();
		
        /*! \returns type name of system
         */
        static const iaString &getTypeName();

		/*! updates system

		\param context the update context
		 */
		void onUpdate(const iEntitySceneUpdateContext &context) override;

		/*! \returns processing stage this system want's to run in
		*/
		iEntitySystemStage getStage() const override;

	private:

		/*! component mask to filter entities
		*/
		iEntityComponentMask _componentMask;

		/*! view of mesh entities
		*/
		iEntityViewPtr _view = nullptr;

	};

} // igor

#endif // IGOR_MESH_RENDER_SYSTEM_H