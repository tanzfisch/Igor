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

#ifndef MICA_ENTITY_OVERLAY_H
#define MICA_ENTITY_OVERLAY_H

#include <igor/igor.h>
using namespace igor;

#include <memory>

/*! overlay modes
 */
enum class OverlayMode
{
    None,
    Translate,
    Scale,
    Rotate
};

/*! 3d overlay ui element for scene nodes

    to modify position, orientation and scale of objects in the scene
    to display additional information when nodes are selected
*/
class EntityOverlay
{

public:
    /*! initialize node overlay

    \param view the view to use
    */
    EntityOverlay(iViewPtr view);

    /*! cleanup
     */
    ~EntityOverlay() = default;

    /*! set entity used in this overlay

    \param entitySceneID the entity scene id
    \param entityID the entity id
     */
    virtual void setEntity(const iEntitySceneID &entitySceneID, const iEntityID &entityID);

    /*! updates the overlay after the write protection of its entity changed
     */
    void refreshWriteProtection();

    /*! reset entity
    */
    void resetEntity();

    /*! \returns entity id
     */
    const iEntityID &getEntityID() const;

    /*! \returns entity scene id
     */
    const iEntityID &getSceneID() const;

    /*! \returns true id overlay is active
     */
    bool isActive() const;

    /*! sets overlay mode

    \param mode the new overlay mode
    */
    virtual void setOverlayMode(OverlayMode mode);

    /*! handles mouse key down event

    \param event the mouse key down event
    \returns true if consumed
    */
    virtual bool onMouseKeyDownEvent(const iEventMouseKeyDown &event);

    /*! handles mouse key up event

    \param event the mouse key up event
    \returns true if consumed
    */
    virtual bool onMouseKeyUpEvent(const iEventMouseKeyUp &event);

    /*! handles mouse move event

    \param event the mouse move event
    \returns true if consumed
    */
    virtual bool onMouseMoveEvent(const iEventMouseMove &event);

    /*! called when key was pressed

    \param event the event to handle
    */
    virtual bool onKeyDown(const iEventKeyDown &event);

    /*! calculates the rotation angle between two mouse rays

    \param center center of the rotation ring
    \param axis normalized axis of rotation
    \param radius radius of the rotation ring
    \param fromOrigin origin of the previous mouse ray
    \param fromDirection direction of the previous mouse ray
    \param toOrigin origin of the current mouse ray
    \param toDirection direction of the current mouse ray
    \returns signed rotation angle in radians
     */
    static float64 calcRotationAngle(const iaVector3d &center, const iaVector3d &axis, float64 radius,
        const iaVector3d &fromOrigin, const iaVector3d &fromDirection,
        const iaVector3d &toOrigin, const iaVector3d &toDirection);

    /*! \returns current overlay mode
     */
    OverlayMode getOverlayMode() const;

    /*! \returns the view
     */
    iViewPtr getView() const;    

private:
    /*! entity scene this overlay if for
     */
    iEntitySceneID _entitySceneID = iEntitySceneID::getInvalid();

    /*! the entity this overlay is used on
     */
    iEntityID _entityID = iEntityID::getInvalid();

    /*! the overlay mode
     */
    OverlayMode _overlayMode = OverlayMode::None;

    /*! the view
     */
    iViewPtr _view = nullptr;

    /*! if overlay is active or not
     */
    bool _active = false;

    /*! true if the overlay is hidden because its entity is write protected
     */
    bool _hiddenByWriteProtection = false;

protected:    

    /*! \returns true if mode in combination with a given entity can be handled by this node overlay

    \param mode the overlay mod
    \param entity the given entity
    */
    virtual bool accepts(OverlayMode mode, iEntityPtr entity) = 0;    

    /*! sets node overlay active

    \param active true to set node overlay active
    */
    virtual void setActive(bool active);    

    /*! create translate mesh
     */
    iMeshPtr createTranslateMesh();
    
    /*! create ring mesh
     */
    iMeshPtr createRingMesh();

    /*! rotates an entity according to mouse movement around the displayed ring

    \param event the mouse move event
    \param center center of the displayed rotation ring
    \param scale uniform scale of the displayed rotation ring
    \param localAxis local axis of the selected ring
    \param transform the transform to manipulate
     */
    void rotateByMouse(const iEventMouseMove &event, const iaVector3d &center, float64 scale,
        const iaVector3d &localAxis, iTransformComponentPtr transform);

    /*! create cylinder mesh
     */
    iMeshPtr createCylinder();    
};

/*! node overlay pointer definition
 */
typedef std::shared_ptr<EntityOverlay> EntityOverlayPtr;

#endif // MICA_ENTITY_OVERLAY_H
