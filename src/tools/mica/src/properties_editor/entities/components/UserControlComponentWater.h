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

#ifndef USERCONTROL_COMPONENT_WATER_H
#define USERCONTROL_COMPONENT_WATER_H

#include "UserControlComponent.h"

/*! property editor for iWaterComponent (Tessendorf FFT ocean with JONSWAP/TMA spectrum)
 */
class UserControlComponentWater : public UserControlComponent
{
public:
    /*! init user control
     */
    UserControlComponentWater(const iEntitySceneID &scene, const iEntityID &entity, const iWidgetPtr parent = nullptr);

    /*! does nothing
     */
    virtual ~UserControlComponentWater() = default;

    /*! init ui
     */
    void onInit() override;

    /*! update ui with component data
     */
    void onUpdateUI() override;

    /*! update component with ui data
     */
    void onUpdateComponent() override;

private:
    iWidgetLineTextEditPtr _windSpeed = nullptr;
    iWidgetLineTextEditPtr _windDirection = nullptr;
    iWidgetLineTextEditPtr _fetch = nullptr;
    iWidgetLineTextEditPtr _depth = nullptr;
    iWidgetLineTextEditPtr _choppiness = nullptr;
    iWidgetLineTextEditPtr _amplitudeScale = nullptr;
    iWidgetLineTextEditPtr _patchSize = nullptr;
    iWidgetSelectBoxPtr _resolution = nullptr;
    iWidgetLineTextEditPtr _discRadius = nullptr;
    iWidgetLineTextEditPtr _radialRings = nullptr;
    iWidgetLineTextEditPtr _angularSegments = nullptr;

    /*! text field for the radial distribution exponent
     */
    iWidgetLineTextEditPtr _radialExponent = nullptr;

    /*! color picker for deep water color
     */
    iUserControlColorPtr _deepColor = nullptr;

    /*! color picker for shallow water color
     */
    iUserControlColorPtr _shallowColor = nullptr;

    /*! color picker for foam color
     */
    iUserControlColorPtr _foamColor = nullptr;

    /*! text field for shallow-to-deep color absorption distance
     */
    iWidgetLineTextEditPtr _colorAbsorptionDistance = nullptr;

    /*! text field for underwater visibility absorption distance
     */
    iWidgetLineTextEditPtr _opacityAbsorptionDistance = nullptr;

    /*! text field for shoreline contact foam width
     */
    iWidgetLineTextEditPtr _shoreFoamWidth = nullptr;

    /*! text field for seafloor refraction strength
     */
    iWidgetLineTextEditPtr _refractionStrength = nullptr;

    /*! text field for vertical water depth blend
     */
    iWidgetLineTextEditPtr _depthVerticalBlend = nullptr;

    /*! text field for Fresnel bias
     */
    iWidgetLineTextEditPtr _fresnelBias = nullptr;

    /*! text field for Fresnel power
     */
    iWidgetLineTextEditPtr _fresnelPower = nullptr;

    /*! text field for underwater fog distance
     */
    iWidgetLineTextEditPtr _underwaterFogDistance = nullptr;

    /*! text field for waterline edge fade distance
     */
    iWidgetLineTextEditPtr _edgeFadeDistance = nullptr;

    /*! text field for seafloor tint distance
     */
    iWidgetLineTextEditPtr _seafloorTintDistance = nullptr;

    /*! color control for sky reflection when no skybox is active
     */
    iUserControlColorPtr _skyReflectionColor = nullptr;

    void onValueChanged(iWidgetPtr source);
    void onDestroyComponent(iEntityPtr entity) override;
};

#endif // USERCONTROL_COMPONENT_WATER_H
