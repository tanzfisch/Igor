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

#ifndef __PARTICLES_EXAMPLE__
#define __PARTICLES_EXAMPLE__

#include <ExampleBase.h>

/*! the particles example class
 */
class Particles : public ExampleBase
{
public:
    /*! init

    \param window the given window
    */
    Particles(iWindowPtr window);

    /*! does nothing
     */
    ~Particles() = default;

private:
    /*! entity scene id
     */
    iEntitySceneID _sceneID = iEntitySceneID::getInvalid();

    /*! camera heading entity id
     */
    iEntityID _cameraHeading = iEntityID::getInvalid();

    /*! camera pitch entity id
     */
    iEntityID _cameraPitch = iEntityID::getInvalid();

    /*! camera translation entity id
     */
    iEntityID _cameraTranslation = iEntityID::getInvalid();

    /*! timer handle to animate emitters
     */
    iTimerHandle *_animationTimingHandle = nullptr;

    /*! particles shader
     */
    iShaderPtr _shader;

    /*! entity ids of particle systems
     */
    std::vector<iEntityID> _particleSystemIDs;

    /*! entity id of circle emitter
     */
    iEntityID _circleEmitterID = iEntityID::getInvalid();

    /*! entity id of wave emitter
     */
    iEntityID _waveEmitterID = iEntityID::getInvalid();

    /*! creates dot shaped particle system
     */
    void createDotParticleSystem(iEntityScenePtr scene);

    /*! creates smoke particle system
     */
    void createSmokeParticleSystem(iEntityScenePtr scene);

    /*! creates ring shaped particle system
     */
    void createRingParticleSystem(iEntityScenePtr scene);

    /*! creates wave shaped particle system
     */
    void createWaveParticleSystem(iEntityScenePtr scene);

    /*! creates fountain particle system
     */
    void createFontainParticleSystem(iEntityScenePtr scene);

    /*! creates fire particle system
     */
    void createFireParticleSystem(iEntityScenePtr scene);

    /*! called by timer

    \param time the time
    */
    void onUpdate(const iaTime &time);

    /*! called on any other event

    \param event the event to handle
    */
    void onEvent(iEvent &event) override;

    /*! called when key was pressed

    \param event the event to handle
    */
    bool onKeyDown(iEventKeyDown &event);

    /*! handles mouse move event

    \param event the mouse move event
    \returns true if consumed
    */
    bool onMouseMoveEvent(iEventMouseMove &event);

    /*! handles mouse wheel event

    \param event the mouse wheel event
    \returns true if consumed
    */
    bool onMouseWheelEvent(iEventMouseWheel &event);

    /*! init example
     */
    void onInit() override;

    /*! deinit example
     */
    void onDeinit() override;

    /*! \returns help screen string
     */
    iaString getHelpString() override;
};

#endif // __PARTICLES_EXAMPLE__
