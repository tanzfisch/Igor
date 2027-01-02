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

#ifndef USERCONTROL_COMPONENT_PARTICLE_SYSTEM_H
#define USERCONTROL_COMPONENT_PARTICLE_SYSTEM_H

#include "UserControlComponent.h"

#include <igor/entities/components/iParticleSystemComponent.h>

#include <array>
#include <vector>

class UserControlEmitterSelection;

/*! property editor for iParticleSystemComponent
 */
class UserControlComponentParticleSystem : public UserControlComponent
{
public:
    /*! init user control
     */
    UserControlComponentParticleSystem(const iEntitySceneID &scene, const iEntityID &entity, const iWidgetPtr parent = nullptr);

    /*! closes any open gradient editor
     */
    virtual ~UserControlComponentParticleSystem();

    /*! init ui
     */
    void onInit() override;

    /*! update ui with component data
     */
    void onUpdateUI() override;

    /*! update component with ui data
     */
    void onUpdateComponent() override;

    /*! \returns the emitter selection control
     */
    UserControlEmitterSelection *getEmitterSelection() const;

private:
    /*! indices of the gradient previews
     */
    enum Gradient
    {
        Emission,
        SizeScale,
        StartAge,
        StartSize,
        StartVelocity,
        StartLift,
        StartOrientation,
        StartOrientationRate,
        GradientCount
    };

    /*! material used to render the particles
     */
    iUserControlMaterialPtr _material = nullptr;
    /*! selects the particle emitter supplying the system
    */
    UserControlEmitterSelection *_emitterID = nullptr;
    /*! maximum number of live particles
     */
    iWidgetLineTextEditPtr _maxParticles = nullptr;
    /*! duration of one emission cycle in seconds
     */
    iWidgetLineTextEditPtr _periodTime = nullptr;
    /*! air drag factor
     */
    iWidgetLineTextEditPtr _airDrag = nullptr;
    /*! whether the emission cycle repeats
     */
    iWidgetCheckBoxPtr _loop = nullptr;
    /*! whether particles align with their velocity
     */
    iWidgetCheckBoxPtr _velocityOriented = nullptr;
    /*! number of texture tile columns
     */
    iWidgetLineTextEditPtr _textureColumns = nullptr;
    /*! number of texture tile rows
     */
    iWidgetLineTextEditPtr _textureRows = nullptr;
    /*! tile index increment per simulation frame
     */
    iWidgetLineTextEditPtr _tileIncrement = nullptr;
    /*! rotation of the second texture per simulation frame
     */
    iWidgetLineTextEditPtr _secondTextureRotation = nullptr;
    /*! rotation of the third texture per simulation frame
     */
    iWidgetLineTextEditPtr _thirdTextureRotation = nullptr;
    /*! fraction of particles that become vortices
     */
    iWidgetLineTextEditPtr _vortexToParticleRate = nullptr;
    /*! minimum vortex torque
     */
    iWidgetLineTextEditPtr _vortexTorqueMin = nullptr;
    /*! maximum vortex torque
     */
    iWidgetLineTextEditPtr _vortexTorqueMax = nullptr;
    /*! minimum vortex range
     */
    iWidgetLineTextEditPtr _vortexRangeMin = nullptr;
    /*! maximum vortex range
     */
    iWidgetLineTextEditPtr _vortexRangeMax = nullptr;
    /*! vorticity confinement force
     */
    iWidgetLineTextEditPtr _vorticityConfinement = nullptr;
    /*! number of neighboring particles checked by vortices
     */
    iWidgetLineTextEditPtr _vortexCheckRange = nullptr;
    /*! color gradient preview
     */
    iWidgetColorGradientPtr _colorGradient = nullptr;

    /*! previews of the scalar and range gradients
     */
    std::array<iWidgetGraphPtr, GradientCount> _gradients{};

    /*! dialog for editing a scalar or range gradient
     */
    iDialogGraphPtr _graphDialog = nullptr;

    /*! dialog for editing the color gradient
     */
    iDialogColorGradientPtr _colorGradientDialog = nullptr;

    /*! index of the gradient currently being edited
     */
    int32 _editedGradient = -1;

    /*! \returns the edited particle system component or nullptr
     */
    iParticleSystemComponent *getComponent() const;

    /*! \returns the points of a gradient for display and editing

    \param ps the particle system
    \param gradient index of the gradient
     */
    std::vector<std::vector<iaVector2f>> getGradientPoints(const iParticleSystem &ps, int32 gradient) const;

    /*! updates all gradient previews

    \param ps the particle system
     */
    void updateGradients(const iParticleSystem &ps);

    /*! applies a changed property

    \param source the changed widget
     */
    void onValueChanged(iWidgetPtr source);

    /*! opens the editor for a clicked gradient

    \param source the clicked gradient preview
     */
    void onGradientClicked(iWidgetPtr source);

    /*! applies the edited gradient and closes its dialog

    \param dialog the closed dialog
     */
    void onGradientDialogClosed(iDialogPtr dialog);

    /*! starts the particle system

    \param source the start button
     */
    void onStartClicked(iWidgetPtr source);

    /*! stops the particle system

    \param source the stop button
     */
    void onStopClicked(iWidgetPtr source);

    /*! resets the particle system

    \param source the reset button
     */
    void onResetClicked(iWidgetPtr source);

    /*! destroys the particle system component

    \param entity the entity owning the component
     */
    void onDestroyComponent(iEntityPtr entity) override;
};

#endif // USERCONTROL_COMPONENT_PARTICLE_SYSTEM_H
