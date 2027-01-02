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

#ifndef IGOR_VOXEL_SHAPE_GENERATOR_H
#define IGOR_VOXEL_SHAPE_GENERATOR_H

#include <igor/resources/mesh/iMesh.h>
#include <igor/terrain/data/iVoxelData.h>
#include <igor/terrain/iVoxelTerrainGenerator.h>

#include <iaux/math/iaVector3.h>
using namespace iaux;

#include <memory>

namespace igor
{

    /*! terrain-agnostic 3D density shape generator

    Evaluates the signed density of a base shape (HeightField, Planet, Asteroid or FloatingIslands)
    selected by iVoxelTerrainGeneratorSettings::_shapeType. The HeightField shape returns exactly the
    density of iVoxelTerrainGenerator. The other shapes are bounded 3D volumes that reuse the terrain
    generator's fractal, ridged and warped noise for surface displacement and its 3D overhang and cave
    sculpting. Also generates bounded voxel data and meshes, e.g. for baking standalone shapes.
    Safe to share across worker threads once configured (all generation methods are const).
    */
    class IGOR_API iVoxelShapeGenerator
    {
    public:
        /*! default ctor
         */
        iVoxelShapeGenerator() = default;

        /*! dtor
         */
        ~iVoxelShapeGenerator() = default;

        /*! replaces all generator settings (clamping invalid ranges)

        \param settings the settings to apply
        */
        void setSettings(const iVoxelTerrainGeneratorSettings &settings);

        /*! \returns current generator settings
         */
        const iVoxelTerrainGeneratorSettings &getSettings() const;

        /*! evaluates the signed density at a world position using this generator's current settings

        \param worldPosition world position
        \returns signed density in world units (positive inside, negative outside)
        */
        float64 sampleDensity(const iaVector3d &worldPosition) const;

        /*! evaluates the signed density at a world position

        \param worldPosition world position
        \param settings generator settings
        \returns signed density in world units (positive inside, negative outside)
        */
        static float64 sampleDensity(const iaVector3d &worldPosition,
                                     const iVoxelTerrainGeneratorSettings &settings);

        /*! returns a radius around the shape center that encloses the whole shape (0 = unbounded heightfield)

        \returns bounding radius in world units
        */
        float64 getMaxExtent() const;

        /*! returns a radius around the shape center that encloses the whole shape (0 = unbounded heightfield)

        \param settings generator settings
        \returns bounding radius in world units
        */
        static float64 getMaxExtent(const iVoxelTerrainGeneratorSettings &settings);

        /*! generates bounded voxel densities

        The returned voxel data has VOXEL_BLOCK_OVERLAP extra voxels on the positive side of each axis,
        so it can be contoured directly with iContouringCubes. Voxel (0, 0, 0) is at minCorner.
        Voxel data stores vertical poles with 8 bit indices, so size.y + VOXEL_BLOCK_OVERLAP must not exceed 255.

        \param minCorner world position of voxel (0, 0, 0)
        \param size number of voxels along each axis (without overlap)
        \param voxelSize distance between adjacent voxels in world units
        \returns generated voxel data, or nullptr if the size is invalid
        */
        std::shared_ptr<iVoxelData> generateVoxelData(const iaVector3d &minCorner,
                                                     const iaVector3I &size,
                                                     float64 voxelSize = 1.0) const;

        /*! generates a bounded mesh of the shape surface

        Mesh vertices are in voxel coordinates relative to minCorner, so a vertex v is at minCorner + v * voxelSize in world units.

        \param minCorner world position of the minimum corner of the generated volume
        \param size number of voxels along each axis
        \param voxelSize distance between adjacent voxels in world units
        \returns generated mesh (may be empty if the volume contains no surface)
        */
        iMeshPtr generateMesh(const iaVector3d &minCorner,
                              const iaVector3I &size,
                              float64 voxelSize = 1.0) const;

        /*! generates voxel densities of a non-heightfield shape for a single voxel terrain block

        \param voxelBlockInfo block info and target voxel data
        \param settings generator settings with a shape type other than HeightField
        */
        static void generateBlock(iVoxelBlockInfo *voxelBlockInfo,
                                  const iVoxelTerrainGeneratorSettings &settings);

    private:
        /*! active generator settings
         */
        iVoxelTerrainGeneratorSettings _settings;
    };

    /*! voxel shape generator pointer definition
     */
    typedef std::shared_ptr<iVoxelShapeGenerator> iVoxelShapeGeneratorPtr;

} // namespace igor

#endif // IGOR_VOXEL_SHAPE_GENERATOR_H
