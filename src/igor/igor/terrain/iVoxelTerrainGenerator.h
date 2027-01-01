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

#ifndef IGOR_VOXELTERRAINGENERATOR_H
#define IGOR_VOXELTERRAINGENERATOR_H

#include <igor/generation/iPerlinNoise.h>
#include <igor/terrain/tasks/iTaskGenerateVoxels.h>

#include <memory>

namespace igor
{
    /*! generates voxel terrain

    Generates a heightfield of rolling hills from Perlin noise. generate() can be called concurrently
    on worker threads as it only reads the noise and settings. Settings must not be changed while
    another thread is generating with the same instance.
    */
    class IGOR_API iVoxelTerrainGenerator
    {
    public:
        /*! initializes the generator with default settings
        */
        iVoxelTerrainGenerator();

        /*! sets the seed of the noise

        \param seed the seed used for generating the noise
        */
        void setSeed(uint32 seed);

        /*! \returns seed of the noise
        */
        uint32 getSeed() const;

        /*! sets the number of noise octaves

        \param octaves number of octaves, minimum 1
        */
        void setOctaves(int64 octaves);

        /*! \returns number of noise octaves
        */
        int64 getOctaves() const;

        /*! sets the frequency of the noise

        \param frequency noise frequency per voxel, must be greater than zero
        */
        void setFrequency(float64 frequency);

        /*! \returns noise frequency per voxel
        */
        float64 getFrequency() const;

        /*! sets the persistence of the noise

        \param persistence multiplicator of amplitude between each octave, must not be negative
        */
        void setPersistence(float64 persistence);

        /*! \returns multiplicator of amplitude between each octave
        */
        float64 getPersistence() const;

        /*! sets the height range of the terrain

        \param minHeight lowest terrain height in terrain-local voxel coordinates
        \param maxHeight highest terrain height in terrain-local voxel coordinates, must not be less than minHeight
        */
        void setHeightRange(float64 minHeight, float64 maxHeight);

        /*! \returns lowest terrain height in terrain-local voxel coordinates
        */
        float64 getMinHeight() const;

        /*! \returns highest terrain height in terrain-local voxel coordinates
        */
        float64 getMaxHeight() const;

        /*! generates voxel densities for a block

        \param voxelBlockInfo block info whose voxel data will be populated
        */
        void generate(iVoxelBlockInfo *voxelBlockInfo);

    private:
        /*! noise used by this generator
        */
        iPerlinNoise _perlinNoise;

        /*! seed of the noise
        */
        uint32 _seed = 1337;

        /*! number of noise octaves
        */
        int64 _octaves = 4;

        /*! noise frequency per voxel
        */
        float64 _frequency = 0.008;

        /*! multiplicator of amplitude between each octave
        */
        float64 _persistence = 0.5;

        /*! lowest terrain height in terrain-local voxel coordinates
        */
        float64 _minHeight = 8.0;

        /*! highest terrain height in terrain-local voxel coordinates
        */
        float64 _maxHeight = 48.0;
    };

    /*! voxel terrain generator pointer definition
    */
    typedef std::shared_ptr<iVoxelTerrainGenerator> iVoxelTerrainGeneratorPtr;

} // namespace igor

#endif // IGOR_VOXELTERRAINGENERATOR_H
