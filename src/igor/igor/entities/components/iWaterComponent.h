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

#ifndef IGOR_WATER_COMPONENT_H
#define IGOR_WATER_COMPONENT_H

#include <igor/entities/iEntity.h>
#include <igor/simulation/iOceanSimulation.h>
#include <igor/resources/material/iMaterial.h>
#include <igor/resources/mesh/iMesh.h>
#include <igor/resources/texture/iTexture.h>

#include <iaux/data/iaColor3.h>
using namespace iaux;

#include <memory>

namespace igor
{
    /*! FFT ocean water component with JONSWAP/TMA wave spectrum and radial LOD disc mesh
     */
    class IGOR_API iWaterComponent : public iEntityComponent
    {
    public:
        /*! default ctor
         */
        iWaterComponent() = default;

        /*! creates instance of this component type
         */
        static iEntityComponentPtr createInstance();

        /*! \returns type name of component
         */
        static const iaString &getTypeName();

        /*! \returns display name of component
         */
        static const iaString &getDisplayName();

        /*! \returns category of component for use in UI
         */
        static const iaString &getCategory();

        /*! sets wind speed in m/s

        \param windSpeed wind speed at 10 m height
        */
        void setWindSpeed(float64 windSpeed);

        /*! \returns wind speed in m/s
         */
        float64 getWindSpeed() const;

        /*! sets wind direction in radians

        \param windDirection angle in XZ plane
        */
        void setWindDirection(float64 windDirection);

        /*! \returns wind direction in radians
         */
        float64 getWindDirection() const;

        /*! sets wind fetch distance in meters

        \param fetch fetch length
        */
        void setFetch(float64 fetch);

        /*! \returns wind fetch distance in meters
         */
        float64 getFetch() const;

        /*! sets water depth in meters for TMA depth correction

        \param depth water depth
        */
        void setDepth(float64 depth);

        /*! \returns water depth in meters
         */
        float64 getDepth() const;

        /*! sets horizontal displacement choppiness

        \param choppiness choppiness multiplier
        */
        void setChoppiness(float64 choppiness);

        /*! \returns horizontal displacement choppiness
         */
        float64 getChoppiness() const;

        /*! sets overall wave amplitude scale

        \param amplitudeScale amplitude multiplier
        */
        void setAmplitudeScale(float64 amplitudeScale);

        /*! \returns wave amplitude scale
         */
        float64 getAmplitudeScale() const;

        /*! sets tiling ocean patch size in meters

        \param patchSize patch length
        */
        void setPatchSize(float64 patchSize);

        /*! \returns tiling ocean patch size in meters
         */
        float64 getPatchSize() const;

        /*! sets FFT grid resolution per axis (power of two)

        \param resolution grid resolution
        */
        void setResolution(uint32 resolution);

        /*! \returns FFT grid resolution per axis
         */
        uint32 getResolution() const;

        /*! sets outer radius of camera-following radial LOD disc in meters

        \param radius disc radius
        */
        void setDiscRadius(float64 radius);

        /*! \returns outer disc radius in meters
         */
        float64 getDiscRadius() const;

        /*! sets number of concentric rings in radial LOD disc

        \param rings ring count
        */
        void setRadialRings(uint32 rings);

        /*! \returns concentric ring count
         */
        uint32 getRadialRings() const;

        /*! sets number of angular segments in radial LOD disc

        \param segments segment count
        */
        void setAngularSegments(uint32 segments);

        /*! \returns angular segment count
         */
        uint32 getAngularSegments() const;

        /*! sets radial distribution exponent of the camera-following LOD disc

        rings are placed at r_i = radius * (i / rings)^exponent; 1 gives linear spacing,
        higher values concentrate rings near the camera. Values below 1 are clamped to 1,
        non-finite values are ignored

        \param exponent radial distribution exponent (default 2.5)
        */
        void setRadialExponent(float64 exponent);

        /*! \returns radial distribution exponent of the LOD disc
         */
        float64 getRadialExponent() const;

        /*! sets deep water color

        \param color deep water RGB color
        */
        void setDeepColor(const iaColor3f &color);

        /*! \returns deep water RGB color
         */
        const iaColor3f &getDeepColor() const;

        /*! sets shallow water color

        \param color shallow water RGB color
        */
        void setShallowColor(const iaColor3f &color);

        /*! \returns shallow water RGB color
         */
        const iaColor3f &getShallowColor() const;

        /*! sets crest foam color

        \param color foam RGB color
        */
        void setFoamColor(const iaColor3f &color);

        /*! \returns crest foam RGB color
         */
        const iaColor3f &getFoamColor() const;

        /*! sets depth absorption distance in meters for shallow-to-deep color transition

        values below 0.01 are clamped to 0.01, non-finite values are ignored

        \param distance color absorption distance in meters (default 12.0)
        */
        void setColorAbsorptionDistance(float64 distance);

        /*! \returns depth absorption distance in meters for shallow-to-deep color transition
         */
        float64 getColorAbsorptionDistance() const;

        /*! sets depth absorption distance in meters for underwater seafloor visibility

        values below 0.01 are clamped to 0.01, non-finite values are ignored

        \param distance opacity absorption distance in meters (default 6.0)
        */
        void setOpacityAbsorptionDistance(float64 distance);

        /*! \returns depth absorption distance in meters for underwater seafloor visibility
         */
        float64 getOpacityAbsorptionDistance() const;

        /*! sets shoreline contact foam width in meters of water depth

        values below 0 are clamped to 0 (disables shoreline foam), non-finite values are ignored

        \param width shoreline foam width in meters (default 1.5)
        */
        void setShoreFoamWidth(float64 width);

        /*! \returns shoreline contact foam width in meters
         */
        float64 getShoreFoamWidth() const;

        /*! sets seafloor refraction offset strength driven by surface normals

        values below 0 are clamped to 0 (disables refraction), non-finite values are ignored

        \param strength refraction UV offset strength (default 0.03)
        */
        void setRefractionStrength(float64 strength);

        /*! \returns seafloor refraction offset strength
         */
        float64 getRefractionStrength() const;

        /*! sets blend between view-ray depth and vertical water depth for absorption

        0 uses the previous view-ray depth, 1 uses the vertical distance between the water surface and the scene below it.
        values outside 0..1 are clamped, non-finite values are ignored

        \param blend vertical depth weight (default 1.0)
        */
        void setDepthVerticalBlend(float64 blend);

        /*! \returns vertical depth weight for absorption
         */
        float64 getDepthVerticalBlend() const;

        /*! sets Fresnel reflectance when looking straight at the water surface

        values outside 0..1 are clamped, non-finite values are ignored

        \param bias Fresnel bias (default 0.02)
        */
        void setFresnelBias(float64 bias);

        /*! \returns Fresnel bias
         */
        float64 getFresnelBias() const;

        /*! sets exponent of the Fresnel sky reflection

        higher values reduce sky reflection at oblique viewing angles.
        values below 0.01 are clamped to 0.01, non-finite values are ignored

        \param power Fresnel exponent (default 5.0)
        */
        void setFresnelPower(float64 power);

        /*! \returns Fresnel exponent
         */
        float64 getFresnelPower() const;

        /*! sets distance in meters at which underwater fog hides about 63 percent of the scene

        only used while the camera is below the water surface.
        values below 0.01 are clamped to 0.01, non-finite values are ignored

        \param distance underwater fog distance in meters (default 40.0)
        */
        void setUnderwaterFogDistance(float64 distance);

        /*! \returns underwater fog distance in meters
         */
        float64 getUnderwaterFogDistance() const;

        /*! sets vertical water depth in meters over which the water surface fades in from the seafloor

        at the waterline the original seafloor is visible. within this distance the color fades
        into the tinted water, including sky reflection, specular highlights and foam.
        0 disables the edge fade, values below 0 are clamped to 0, non-finite values are ignored

        \param distance edge fade distance in meters (default 0.08)
        */
        void setEdgeFadeDistance(float64 distance);

        /*! \returns edge fade distance in meters of vertical water depth
         */
        float64 getEdgeFadeDistance() const;

        /*! sets distance in meters over which the seafloor takes on the hue of the shallow water color

        at this depth the seafloor has received about 63 percent of the shallow water tint.
        this is independent of the color absorption distance, which only drives the transition
        from shallow to deep water color.
        values below 0.01 are clamped to 0.01, non-finite values are ignored

        \param distance seafloor tint distance in meters (default 0.6)
        */
        void setSeafloorTintDistance(float64 distance);

        /*! \returns seafloor tint distance in meters
         */
        float64 getSeafloorTintDistance() const;

        /*! sets the sky color reflected by the water surface when the scene has no active skybox texture

        before a color is set, the default reflection combines the directional light with the blue sky
        color (0.2, 0.35, 0.55). setting a color replaces that default reflection.
        an active skybox texture in the scene takes precedence over this color.
        values outside 0..1 are clamped, non-finite values are ignored

        \param color sky reflection color
        */
        void setSkyReflectionColor(const iaColor3f &color);

        /*! \returns sky reflection color

        returns (0.2, 0.35, 0.55) while the default light-dependent reflection is used
        */
        const iaColor3f &getSkyReflectionColor() const;

        /*! \returns true if a sky reflection color was set, false for the default light-dependent reflection
         */
        bool hasCustomSkyReflectionColor() const;

        /*! restores the default sky reflection combined from the directional light and blue sky color
         */
        void resetSkyReflectionColor();

        /*! samples ocean surface elevation at given world XZ coordinates

        accounts for the horizontal chop displacement of the rendered surface

        \param worldX world X coordinate
        \param worldZ world Z coordinate
        \returns wave height offset in meters
        */
        float64 sampleHeight(float64 worldX, float64 worldZ);

        /*! samples displacement of the visible ocean surface at given world XZ coordinates

        accounts for the horizontal chop displacement; the y component equals sampleHeight
        at the same coordinates

        \param worldX world X coordinate of the visible surface
        \param worldZ world Z coordinate of the visible surface
        \returns displacement offset in meters of the surface point rendered at the given coordinates
        */
        iaVector3d sampleDisplacement(float64 worldX, float64 worldZ);

        /*! updates ocean FFT and renders the camera-following disc at given water height

        the disc origin is snapped to the nearest multiple of the height field texel size
        (patch size divided by resolution) on the world X and Z axes, so disc vertices remain
        stationary while the camera moves within one texel cell. The disc and its world-space
        texture coordinates do not depend on camera rotation

        \param timeSeconds absolute simulation time in seconds
        \param waterHeightY world Y plane of the water surface
        */
        void render(float64 timeSeconds, float64 waterHeightY);

        /*! \returns a set of info strings
         */
        std::vector<iaString> getInfo() const override;

    private:
        /*! ocean simulation parameters
         */
        iOceanParameters _parameters;

        /*! radial disc outer radius in meters
         */
        float64 _discRadius = 1000.0;

        /*! radial disc concentric ring count
         */
        uint32 _radialRings = 48;

        /*! radial disc angular segment count
         */
        uint32 _angularSegments = 64;

        /*! radial disc ring distribution exponent
         */
        float64 _radialExponent = 2.5;

        /*! deep water color
         */
        iaColor3f _deepColor = iaColor3f(0.01f, 0.08f, 0.18f);

        /*! shallow water color
         */
        iaColor3f _shallowColor = iaColor3f(0.04f, 0.28f, 0.42f);

        /*! crest foam color
         */
        iaColor3f _foamColor = iaColor3f(0.92f, 0.96f, 1.0f);

        /*! depth absorption distance in meters for shallow-to-deep color transition
         */
        float64 _colorAbsorptionDistance = 12.0;

        /*! depth absorption distance in meters for underwater visibility
         */
        float64 _opacityAbsorptionDistance = 6.0;

        /*! shoreline contact foam width in meters
         */
        float64 _shoreFoamWidth = 1.5;

        /*! seafloor refraction offset strength
         */
        float64 _refractionStrength = 0.03;

        /*! weight of vertical water depth versus view-ray depth for absorption
         */
        float64 _depthVerticalBlend = 1.0;

        /*! Fresnel reflectance at normal incidence
         */
        float64 _fresnelBias = 0.02;

        /*! Fresnel reflection exponent
         */
        float64 _fresnelPower = 5.0;

        /*! underwater fog distance in meters
         */
        float64 _underwaterFogDistance = 40.0;

        /*! vertical water depth in meters over which the water surface fades in from the seafloor
         */
        float64 _edgeFadeDistance = 0.08;

        /*! distance in meters over which the seafloor takes on the shallow water hue
         */
        float64 _seafloorTintDistance = 0.6;

        /*! sky color reflected when the scene has no active skybox texture
         */
        iaColor3f _skyReflectionColor = iaColor3f(0.2f, 0.35f, 0.55f);

        /*! true if a custom sky reflection color replaces the default light-dependent reflection
         */
        bool _customSkyReflectionColor = false;

        /*! true when spectrum needs rebuild
         */
        bool _spectrumDirty = true;

        /*! true when radial disc mesh needs rebuild
         */
        bool _meshDirty = true;

        /*! ocean FFT simulation instance
         */
        std::unique_ptr<iOceanSimulation> _simulation;

        /*! radial LOD disc mesh
         */
        iMeshPtr _discMesh;

        /*! ocean rendering material
         */
        iMaterialPtr _material;

        /*! fullscreen underwater fog material
         */
        iMaterialPtr _underwaterFogMaterial;

        /*! fullscreen clip space quad for the underwater fog pass
         */
        iMeshPtr _fullscreenQuad;

        /*! persistent displacement texture, updated every frame
         */
        iTexturePtr _displacementTexture;

        /*! persistent normal/foam texture, updated every frame
         */
        iTexturePtr _normalFoamTexture;

        /*! creates a persistent texture for simulation results

        \returns the created texture
        */
        static iTexturePtr createSimulationTexture();

        /*! snaps a world coordinate to the nearest multiple of a grid size

        \param coordinate world coordinate
        \param gridSize grid spacing in meters (greater than zero)
        \returns snapped world coordinate
        */
        static float64 snapToGrid(float64 coordinate, float64 gridSize);

        /*! ensures CPU simulation is initialized and up to date
         */
        void ensureSimulation();

        /*! draws a fullscreen pass that applies underwater fog to the rendered scene

        uses the scene color and depth copies, which include the water surface
        */
        void renderUnderwaterFog();

        /*! \returns a copy of this component
         */
        iEntityComponentPtr getCopy() override;
    };

    /*! water component pointer definition
     */
    typedef iWaterComponent *iWaterComponentPtr;
}

#endif // IGOR_WATER_COMPONENT_H
