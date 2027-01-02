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

#ifndef IGOR_VOXEL_TERRAIN_GENERATOR_H
#define IGOR_VOXEL_TERRAIN_GENERATOR_H

#include <igor/generation/iPerlinNoise.h>
#include <igor/terrain/tasks/iTaskGenerateVoxels.h>

#include <iaux/data/iaString.h>
#include <iaux/math/iaVector3.h>
#include <iaux/system/iaEvent.h>

#include <memory>

namespace igor
{

    /*! base noise mode for voxel terrain generation
     */
    enum class IGOR_API iVoxelTerrainNoiseMode : uint32
    {
        /*! classic multi-octave Perlin heightfield
         */
        SimplePerlin = 0,

        /*! gradient-warped ridged multifractal with per-octave rotation and derivative damping
         */
        Multifractal = 1
    };

    /*! generic shape profile for the Voronoi cellular feature layer
     */
    enum class IGOR_API iVoxelTerrainCellProfile : uint32
    {
        /*! cellular feature layer disabled
         */
        None = 0,

        /*! steep flat-topped or dome-topped towers and columns (e.g. karst, mesas)
         */
        SteepColumns = 1,

        /*! radial cones with carved valleys, optional summit depression, and outer ring
         */
        RadialCones = 2,

        /*! ring-shaped rim enclosing a shallow basin with interior mounds
         */
        RingRim = 3
    };

    /*! built-in named parameter presets for voxel terrain generation
     */
    enum class IGOR_API iVoxelTerrainPreset : uint32
    {
        RollingHills = 0,
        Mountains = 1,
        Archipelago = 2,
        KarstIslands = 3,
        VolcanicIslands = 4,
        RingAtolls = 5,
        BraidedDelta = 6,

        /*! warped cliffs with deep caverns and tunnels, showcasing warp and cave parameters
         */
        CavernousCliffs = 7,

        /*! rolling highlands with spaghetti tunnels and cave openings in the surface
         */
        SwissCheeseHighlands = 8,

        /*! strongly warped badlands with terraces and gullies
         */
        TwistedCanyons = 9,

        /*! warped alien landscape with overhangs and tall spires
         */
        AlienSpires = 10,

        /*! warped coastline with deep channels and steep walls
         */
        Fjords = 11,

        /*! low dunes shaped by a warped ridged pattern
         */
        DuneSea = 12
    };

    /*! noise type used for domain warping
     */
    enum class IGOR_API iVoxelTerrainWarpType : uint32
    {
        /*! smooth gradient noise (default, original behaviour)
         */
        Gradient = 0,

        /*! ridged noise, producing sharper creases in the warped domain
         */
        Ridged = 1,

        /*! turbulent (absolute value) noise
         */
        Turbulent = 2
    };

    /*! cave carving style of the 3D density stage
     */
    enum class IGOR_API iVoxelTerrainCaveStyle : uint32
    {
        /*! no caves, regardless of cave strength
         */
        None = 0,

        /*! blobby caverns where 3D fBm noise exceeds the cave threshold
         */
        Cheese = 1,

        /*! tunnels where two 3D noise fields are both close to zero (default, original behaviour)
         */
        Spaghetti = 2,

        /*! cheese caverns and spaghetti tunnels combined
         */
        Both = 3
    };

    /*! base shape of the generated voxel density
     */
    enum class IGOR_API iVoxelShapeType : uint32
    {
        /*! classic heightfield terrain, solid below the column surface (default, original behaviour)
         */
        HeightField = 0,

        /*! sphere around the shape center, displaced radially by the terrain noise
         */
        Planet = 1,

        /*! irregular rocky ellipsoid with craters and jagged displacement
         */
        Asteroid = 2,

        /*! bounded 3D islands with tapered rocky undersides, floating in air
         */
        FloatingIslands = 3
    };

    /*! composable parameter set for iVoxelTerrainGenerator
     */
    struct IGOR_API iVoxelTerrainGeneratorSettings
    {
        /*! random seed for deterministic generation
         */
        uint32 _seed = 1337;

        /*! base noise algorithm
         */
        iVoxelTerrainNoiseMode _noiseMode = iVoxelTerrainNoiseMode::SimplePerlin;

        /*! vertical reference level (sea / water / basin datum in world units)
         */
        float64 _seaLevel = 0.0;

        /*! base elevation offset above sea level (or minHeight in SimplePerlin mode)
         */
        float64 _baseElevation = 8.0;

        /*! primary vertical relief amplitude (or maxHeight - minHeight in SimplePerlin mode)
         */
        float64 _reliefAmplitude = 40.0;

        /*! number of fractal octaves
         */
        int64 _octaves = 4;

        /*! base spatial frequency in cycles per world unit
         */
        float64 _frequency = 0.008;

        /*! amplitude decay per octave
         */
        float64 _persistence = 0.5;

        /*! extra amplitude falloff of higher octaves, as a Hurst style roughness exponent

        Octave amplitude is multiplied by lacunarity^(-detailFalloff * octave). 0 keeps the plain
        persistence falloff. Higher values reduce fine detail (typical 0..1).
        */
        float64 _detailFalloff = 0.0;

        /*! maximum amplitude of octaves above the first, in world units (0 = unlimited)

        Caps the high frequency contribution so fine octaves cannot add tall spikes.
        */
        float64 _detailMaxAmplitude = 0.0;

        /*! limit of the accumulated slope used as ridge feedback for the next octave (0 = unlimited)

        Clamps the ridged weight feedback so sharp ridges do not amplify later octaves.
        */
        float64 _ridgeFeedbackLimit = 0.0;

        /*! frequency multiplier per octave
         */
        float64 _lacunarity = 2.05;

        /*! domain warp strength in world units (Multifractal mode)
         */
        float64 _domainWarp = 0.0;

        /*! blend between smooth fBm (0) and ridged multifractal (1)
         */
        float64 _ridgeWeight = 0.0;

        /*! exponent shaping ridge crests
         */
        float64 _ridgeSharpness = 1.6;

        /*! lateral coordinate warp along accumulated slope gradient
         */
        float64 _slopeWarp = 0.0;

        /*! domain warp frequency relative to the base frequency (Multifractal mode)
         */
        float64 _warpScale = 0.55;

        /*! number of octaves of the domain warp noise
         */
        int64 _warpOctaves = 1;

        /*! amplitude decay per domain warp octave
         */
        float64 _warpPersistence = 0.5;

        /*! noise type of the domain warp
         */
        iVoxelTerrainWarpType _warpType = iVoxelTerrainWarpType::Gradient;

        /*! amplitude in world units of an optional second warp pass applied to the already warped domain (0 = off)
         */
        float64 _warp2Amplitude = 0.0;

        /*! frequency multiplier of the second warp pass relative to the first warp frequency
         */
        float64 _warp2Scale = 2.0;

        /*! amplitude in world units of a 3D coordinate warp applied in the density stage (0 = off)

        Displaces the horizontal position at which the column height is evaluated by 3D noise that also
        depends on height, so cliffs and overhangs lean and twist. Only affects voxel density, not the
        2D column height returned by sampleColumn.
        */
        float64 _verticalWarp = 0.0;

        /*! spatial frequency of the 3D vertical warp noise in cycles per world unit
         */
        float64 _verticalWarpScale = 0.015;

        /*! concave height shaping exponent applied to normalized relief
         */
        float64 _heightExponent = 1.4;

        /*! derivative damping strength (suppresses high frequencies on steep slopes)
         */
        float64 _derivativeDamping = 0.0;

        /*! slope-driven gully / ravine carving strength
         */
        float64 _gullyStrength = 0.0;

        /*! spatial frequency of the gully filter
         */
        float64 _gullyScale = 0.006;

        /*! higher-frequency detail blend inside the gully filter
         */
        float64 _gullyDetail = 0.45;

        /*! elevation terracing / strata blend strength [0..1]
         */
        float64 _terraceStrength = 0.0;

        /*! vertical step height between terrace ledges in world units
         */
        float64 _terraceStepHeight = 22.0;

        /*! land / basin mask strength [0..1] (0 = continuous land, 1 = full basin/island masking)
         */
        float64 _maskStrength = 0.0;

        /*! spatial frequency of the land / basin mask
         */
        float64 _maskScale = 0.00095;

        /*! fraction of area above sea level [0.05..0.95]
         */
        float64 _maskCoverage = 0.39;

        /*! depth of the basin / seafloor below sea level in world units
         */
        float64 _basinDepth = 78.0;

        /*! shallow submerged shelf depth below sea level in world units
         */
        float64 _shelfDepth = 2.6;

        /*! normalized mask width of the shallow shelf around shorelines
         */
        float64 _shelfWidth = 0.11;

        /*! normalized mask width of the gentle shore apron above sea level
         */
        float64 _shoreApronWidth = 0.07;

        /*! shape profile of the Voronoi cellular feature layer
         */
        iVoxelTerrainCellProfile _cellProfile = iVoxelTerrainCellProfile::None;

        /*! blend weight of the cellular feature layer [0..1]
         */
        float64 _cellWeight = 0.0;

        /*! Voronoi cell size in world units
         */
        float64 _cellSize = 165.0;

        /*! vertical height of cellular features in world units
         */
        float64 _cellHeight = 118.0;

        /*! probability / coverage fraction of populated cells [0..1]
         */
        float64 _cellCoverage = 0.38;

        /*! wall steepness exponent for SteepColumns / RadialCones profiles
         */
        float64 _cellWallSteepness = 2.8;

        /*! radial valley carving strength for RadialCones [0..1]
         */
        float64 _cellRadialCarve = 0.62;

        /*! normalized ring width for RingRim profile
         */
        float64 _cellRimWidth = 0.11;

        /*! interior basin / lagoon depth for RingRim profile in world units
         */
        float64 _cellBasinDepth = 15.0;

        /*! blend weight of the braided channel / delta layer [0..1]
         */
        float64 _channelWeight = 0.0;

        /*! spatial frequency of braided channels
         */
        float64 _channelScale = 0.0024;

        /*! channel incision depth below sea level in world units
         */
        float64 _channelDepth = 4.6;

        /*! bank elevation above sea level in world units
         */
        float64 _channelBankHeight = 5.2;

        /*! 3D lateral overhang displacement amplitude in world units
         */
        float64 _overhangStrength = 0.0;

        /*! spatial frequency of 3D overhang noise
         */
        float64 _overhangScale = 0.036;

        /*! horizontal undercut notch depth at sea level in world units
         */
        float64 _notchDepth = 0.0;

        /*! vertical half-height (Gaussian sigma) of the undercut notch in world units
         */
        float64 _notchHeight = 2.6;

        /*! 3D cave / tunnel carving strength [0..1]
         */
        float64 _caveStrength = 0.0;

        /*! spatial frequency of 3D cave noise
         */
        float64 _caveScale = 0.030;

        /*! cave carving style
         */
        iVoxelTerrainCaveStyle _caveStyle = iVoxelTerrainCaveStyle::Spaghetti;

        /*! number of octaves of the cave noise
         */
        int64 _caveOctaves = 2;

        /*! cheese threshold, roughly in [-1, 1]: caverns form where the cheese noise exceeds it (lower = more hollow)
         */
        float64 _caveThreshold = 0.45;

        /*! spaghetti tunnel width as noise iso-band half width (larger = wider tunnels)
         */
        float64 _caveWidth = 0.24;

        /*! vertical frequency factor of the cave noise (smaller = taller caverns and shafts, larger = flatter caverns)
         */
        float64 _caveVerticalStretch = 0.85;

        /*! minimum cave depth below the column surface in world units (negative = caves may reach above the surface)
         */
        float64 _caveMinDepth = -2.0;

        /*! maximum cave depth below the column surface in world units (0 = unlimited)
         */
        float64 _caveMaxDepth = 0.0;

        /*! soft fade distance of the cave depth band in world units (0 = hard boundary)
         */
        float64 _caveDepthFade = 0.0;

        /*! minimum cave height relative to sea level in world units
         */
        float64 _caveMinHeightOffset = -6.0;

        /*! maximum cave height relative to sea level in world units (0 = unlimited)
         */
        float64 _caveMaxHeightOffset = 0.0;

        /*! strength of cave openings through the surface [0..1] (0 = surface stays intact, 1 = original behaviour)
         */
        float64 _caveEntranceStrength = 1.0;

        /*! seed offset added to the seed for cave noise, so caves vary independently of the terrain
         */
        uint32 _caveSeedOffset = 0;

        /*! when true, restrict overhang and notch sculpting to cellular feature walls (caves and vertical warp are not affected)
         */
        bool _sculptOnlyCells = true;

        /*! base shape of the generated density
         */
        iVoxelShapeType _shapeType = iVoxelShapeType::HeightField;

        /*! center of Planet, Asteroid and FloatingIslands shapes in world units
         */
        iaVector3d _shapeCenter;

        /*! radius of Planet and Asteroid shapes in world units
         */
        float64 _shapeRadius = 256.0;

        /*! axis scale factors of the Asteroid ellipsoid relative to the shape radius
         */
        iaVector3d _shapeRadii = iaVector3d(1.0, 0.8, 1.15);

        /*! scale of the terrain noise displacement applied to Planet, Asteroid and island surfaces (0 = undisplaced)
         */
        float64 _shapeDisplacement = 1.0;

        /*! depth of Asteroid craters relative to the shape radius [0..1]
         */
        float64 _craterStrength = 0.12;

        /*! radius of each floating island in world units
         */
        float64 _islandRadius = 60.0;

        /*! thickness of each floating island from its top to the tip of its underside in world units
         */
        float64 _islandThickness = 45.0;

        /*! number of floating islands [1..64]
         */
        int64 _islandCount = 5;

        /*! horizontal distance of floating islands from the shape center in world units
         */
        float64 _islandSpacing = 160.0;

        /*! vertical center of the band in which floating islands are placed, relative to the shape center, in world units
         */
        float64 _islandBandCenter = 0.0;

        /*! vertical height of the band in which floating islands are placed in world units
         */
        float64 _islandBandHeight = 60.0;
    };

    /*! per-column height and feature masks returned by sampleColumn
     */
    struct IGOR_API iVoxelTerrainColumnSample
    {
        /*! surface elevation in world units
         */
        float64 _height = 0.0;

        /*! approximate partial derivative dHeight/dx
         */
        float64 _gradX = 0.0;

        /*! approximate partial derivative dHeight/dz
         */
        float64 _gradZ = 0.0;

        /*! inverse slope magnitude (1 / sqrt(1 + gradX^2 + gradZ^2))
         */
        float64 _invSlope = 1.0;

        /*! cellular feature wall mask [0..1]
         */
        float64 _cellWallMask = 0.0;

        /*! gully / erosion mask [0..1]
         */
        float64 _erosionMask = 0.0;

        /*! braided channel bank mask [0..1]
         */
        float64 _channelBankMask = 0.0;

        /*! shore apron / beach mask [0..1]
         */
        float64 _shoreMask = 0.0;

        /*! shallow submerged shelf mask [0..1]
         */
        float64 _shelfMask = 0.0;
    };

    /*! delegate returning blended generator settings for a world (x, z) coordinate
     */
    typedef iaDelegate<iVoxelTerrainGeneratorSettings, float64, float64> iVoxelTerrainRegionDelegate;

    /*! composable procedural voxel terrain generator

    Supports classic Perlin heightfields as well as gradient-warped ridged multifractals,
    slope-driven gullies, terracing, land/basin masks with shelves and shore aprons,
    generic Voronoi cellular features, braided channels, and 3D density sculpting.
    Safe to share across worker threads once configured (all generation methods are const).
    */
    class IGOR_API iVoxelTerrainGenerator
    {
    public:
        /*! default ctor
         */
        iVoxelTerrainGenerator();

        /*! dtor
         */
        ~iVoxelTerrainGenerator() = default;

        /*! replaces all generator settings (clamping invalid ranges)

        param settings the settings to apply
        */
        void setSettings(const iVoxelTerrainGeneratorSettings &settings);

        /*! 
eturns current generator settings
         */
        const iVoxelTerrainGeneratorSettings &getSettings() const;

        /*! overwrites current settings with a built-in preset

        param preset the preset to apply
        */
        void applyPreset(iVoxelTerrainPreset preset);

        /*! returns the parameter set for a built-in preset

        param preset the preset to query
        
eturns preset settings
        */
        static iVoxelTerrainGeneratorSettings getPresetSettings(iVoxelTerrainPreset preset);

        /*! returns the human-readable display name of a built-in preset

        param preset the preset to query
        
eturns preset display name
        */
        static iaString getPresetName(iVoxelTerrainPreset preset);

        /*! returns all built-in presets in the order they are presented to the user

        \returns built-in presets
        */
        static std::vector<iVoxelTerrainPreset> getPresets();

        /*! compares two generator settings field by field

        \param a first settings
        \param b second settings
        \returns true if all fields are equal
        */
        static bool settingsEqual(const iVoxelTerrainGeneratorSettings &a,
                                  const iVoxelTerrainGeneratorSettings &b);

        /*! finds the built-in preset whose settings exactly match the given settings

        \param settings settings to look up
        \param preset receives the matching preset if one was found
        \returns true if a built-in preset matches exactly
        */
        static bool findMatchingPreset(const iVoxelTerrainGeneratorSettings &settings,
                                      iVoxelTerrainPreset &preset);

        /*! linearly interpolates two generator settings for region blending

        param a first settings
        param b second settings
        param t interpolation factor in [0, 1]
        
eturns blended settings
        */
        static iVoxelTerrainGeneratorSettings lerpSettings(const iVoxelTerrainGeneratorSettings &a,
                                                           const iVoxelTerrainGeneratorSettings &b,
                                                           float64 t);

        /*! sets noise seed

        param seed the seed value
        */
        void setSeed(uint32 seed);

        /*! 
eturns noise seed
         */
        uint32 getSeed() const;

        /*! sets number of noise octaves (clamped to [1, 16])

        param octaves number of octaves
        */
        void setOctaves(int64 octaves);

        /*! 
eturns number of noise octaves
         */
        int64 getOctaves() const;

        /*! sets base noise frequency (clamped to > 0)

        param frequency base frequency in cycles per world unit
        */
        void setFrequency(float64 frequency);

        /*! 
eturns base noise frequency
         */
        float64 getFrequency() const;

        /*! sets octave persistence (clamped to [0.01, 1.0])

        param persistence persistence factor
        */
        void setPersistence(float64 persistence);

        /*! 
eturns octave persistence
         */
        float64 getPersistence() const;

        /*! sets minimum and maximum height range (sets baseElevation and reliefAmplitude)

        param minHeight minimum terrain height
        param maxHeight maximum terrain height (clamped above minHeight)
        */
        void setHeightRange(float64 minHeight, float64 maxHeight);

        /*! 
eturns minimum terrain height (baseElevation)
         */
        float64 getMinHeight() const;

        /*! 
eturns maximum terrain height (baseElevation + reliefAmplitude)
         */
        float64 getMaxHeight() const;

        /*! evaluates terrain column height and masks at a world (x, z) position

        param worldX world x coordinate
        param worldZ world z coordinate
        param sampleSpacing grid spacing at the current LOD (for Nyquist octave fade)
        param settings generator settings
        
eturns column height, gradient, and feature masks
        */
        /*! evaluates terrain column height and masks using this generator's current settings

        \param worldX world x coordinate
        \param worldZ world z coordinate
        \param sampleSpacing grid spacing at the current LOD (for Nyquist octave fade)
        
eturns column height, gradient, and feature masks
        */
        iVoxelTerrainColumnSample sampleColumn(float64 worldX,
                                               float64 worldZ,
                                               float64 sampleSpacing = 1.0) const;

        /*! evaluates signed surface density using this generator's current settings

        \param worldX world x coordinate
        \param worldY world y coordinate
        \param worldZ world z coordinate
        \param column precomputed column sample at (worldX, worldZ)
        
eturns signed density in world units
        */
        float64 sampleSignedDensity(float64 worldX,
                                    float64 worldY,
                                    float64 worldZ,
                                    const iVoxelTerrainColumnSample &column) const;

        /*! samples the surface height of a column from a settings snapshot

        Returns the heightfield surface the generator uses for the column fast path, sampled at LOD0
        spacing. 3D density sculpting (overhangs, waterline notches and caves) is not included.

        \param worldX world x coordinate
        \param worldZ world z coordinate
        \param settings generator settings snapshot
        \returns surface height in world units
        */
        static float64 sampleColumnHeight(float64 worldX,
                                          float64 worldZ,
                                          const iVoxelTerrainGeneratorSettings &settings);

        static iVoxelTerrainColumnSample sampleColumn(float64 worldX,
                                                      float64 worldZ,
                                                      float64 sampleSpacing,
                                                      const iVoxelTerrainGeneratorSettings &settings);

        /*! evaluates signed surface density at a 3D world position (positive = solid, negative = air)

        param worldX world x coordinate
        param worldY world y coordinate
        param worldZ world z coordinate
        param column precomputed column sample at (worldX, worldZ)
        param settings generator settings
        
eturns signed density in world units
        */
        static float64 sampleSignedDensity(float64 worldX,
                                           float64 worldY,
                                           float64 worldZ,
                                           const iVoxelTerrainColumnSample &column,
                                           const iVoxelTerrainGeneratorSettings &settings);

        /*! encodes a signed surface distance to a uint8 voxel density for iContouringCubes

        Maps 0 to 128 (~0.5 iso level), >= +2*voxelStep to 255, and <= -2*voxelStep to 0.

        param signedDensity signed distance in world units (positive inside, negative outside)
        param voxelStep spacing between adjacent voxels at this LOD
        
eturns encoded voxel density in [0, 255]
        */
        static uint8 signedDensityToVoxel(float64 signedDensity, float64 voxelStep);

        /*! generates voxel densities for a single voxel block

        Matches iVoxelTerrainGenerateDelegate signature.

        param voxelBlockInfo block info and target voxel data
        */
        void generate(iVoxelBlockInfo *voxelBlockInfo);

        /*! generates voxel densities for a single block using a per-(x, z) region settings delegate

        param voxelBlockInfo block info and target voxel data
        param regionDelegate delegate returning settings for each world (x, z) column
        */
        void generateWithRegions(iVoxelBlockInfo *voxelBlockInfo,
                                 const iVoxelTerrainRegionDelegate &regionDelegate);

    private:
        /*! active generator settings
         */
        iVoxelTerrainGeneratorSettings _settings;

        /*! classic Perlin noise source used by SimplePerlin mode
         */
        mutable iPerlinNoise _perlinNoise;

        /*! clamps settings fields into valid ranges

        param settings settings to sanitize
        
eturns clamped settings
        */
        static iVoxelTerrainGeneratorSettings clampSettings(const iVoxelTerrainGeneratorSettings &settings);

        /*! internal column sampler that can reuse a pre-seeded iPerlinNoise instance
         */
        static iVoxelTerrainColumnSample sampleColumnInternal(float64 worldX,
                                                              float64 worldZ,
                                                              float64 sampleSpacing,
                                                              const iVoxelTerrainGeneratorSettings &settings,
                                                              iPerlinNoise *perlinNoise);

        /*! generates a block using either fixed settings or a region delegate
         */
        void generateInternal(iVoxelBlockInfo *voxelBlockInfo,
                              const iVoxelTerrainRegionDelegate *regionDelegate) const;
    };

    /*! voxel terrain generator pointer definition
     */
    typedef std::shared_ptr<iVoxelTerrainGenerator> iVoxelTerrainGeneratorPtr;

} // namespace igor

#endif // IGOR_VOXEL_TERRAIN_GENERATOR_H
