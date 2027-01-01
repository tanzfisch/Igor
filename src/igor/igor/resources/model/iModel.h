//
//   ______                                |\___/|  /\___/\
//  /\__  _\                               )     (  )     (
//  \/_/\ \/       __      ___    _ __    =\     /==\     /=
//     \ \ \     /'_ `\   / __`\ /\`'__\    )   (    )   (
//      \_\ \__ /\ \L\ \ /\ \L\ \\ \ \/    /     \   /   \
//      /\_____\\ \____ \\ \____/ \ \_\   |       | /     \
//  ____\/_____/_\/___L\ \\/___/___\/_/____\__  _/__\__ __/________________
//                 /\____/                   ( (       ))
//                 \_/__/                     ) )     ((
//                                           (_(       \)
//    (c) Copyright 2012-2026 by Martin A. Loga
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

#ifndef IGOR_MODEL_H
#define IGOR_MODEL_H

#include <igor/resources/iResource.h>
#include <igor/entities/iEntityScene.h>

#include <iaux/data/iaString.h>
using namespace iaux;

#include <vector>

namespace igor
{
    /*! represents model data loaded or generated as an entity hierarchy

    available parameters:

    - inherits all parameters from iResource
    - subType: type of loader/generator used to load/generate model
    */
    class IGOR_API iModel : public iResource
    {
        friend class iModelFactory;
        friend class iModelDeleter;

    public:
        /*! \returns entity scene id holding this model's entity hierarchy
         */
        iEntitySceneID getSceneID() const;

        /*! \returns entity scene pointer holding this model's entity hierarchy
         */
        iEntityScenePtr getScene() const;

        /*! \returns root entity of this model or nullptr if not loaded
         */
        iEntityPtr getRootEntity() const;

        /*! collects slash-separated paths to all entities containing meshes

        \param[out] meshPaths destination vector of mesh entity paths
        */
        void findMeshPaths(std::vector<iaString> &meshPaths) const;

    private:
        /*! entity scene id holding model entities
         */
        iEntitySceneID _sceneID = iEntitySceneID::getInvalid();

        /*! sets the entity scene id

        \param sceneID the entity scene id
        */
        void setSceneID(const iEntitySceneID &sceneID);

        /*! recursively collects mesh entity paths

        \param entity current entity
        \param parentPath path accumulated from ancestors
        \param[out] meshPaths destination vector
        */
        static void collectMeshPaths(iEntityPtr entity, const iaString &parentPath, std::vector<iaString> &meshPaths);

        /*! initializes member variables

        \param parameters the parameters of this model
        */
        iModel(const iParameters &parameters);

        /*! dtor
         */
        virtual ~iModel();
    };

    /*! definition of model pointer
     */
    typedef std::shared_ptr<iModel> iModelPtr;

} // namespace igor

#endif // IGOR_MODEL_H
