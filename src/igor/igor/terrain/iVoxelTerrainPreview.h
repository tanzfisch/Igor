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

#ifndef IGOR_VOXEL_TERRAIN_PREVIEW_H
#define IGOR_VOXEL_TERRAIN_PREVIEW_H

#include <igor/terrain/iVoxelTerrainGenerator.h>

#include <vector>

namespace igor
{

    /*! CPU rendered RGBA image
     */
    struct IGOR_API iVoxelTerrainPreviewImage
    {
        /*! image width in pixels
         */
        uint32 _width = 0;

        /*! image height in pixels
         */
        uint32 _height = 0;

        /*! RGBA pixel data, row by row from top to bottom, 4 bytes per pixel
         */
        std::vector<uint8> _rgba;
    };

    /*! which surface an isometric terrain preview draws
     */
    enum class IGOR_API iVoxelTerrainPreviewMode
    {
        /*! density march if the settings sculpt the density in 3D, otherwise the heightfield
         */
        Auto = 0,

        /*! the 2D column heightfield only
         */
        Heightfield = 1,

        /*! march the signed density, so overhangs, notches and cave openings are visible
         */
        Density3D = 2
    };

    /*! parameters of an isometric terrain preview
     */
    struct IGOR_API iVoxelTerrainPreviewSettings
    {
        /*! output image width in pixels
         */
        uint32 _width = 256;

        /*! output image height in pixels
         */
        uint32 _height = 256;

        /*! world x coordinate of the preview window center
         */
        float64 _centerX = 0.0;

        /*! world z coordinate of the preview window center
         */
        float64 _centerZ = 0.0;

        /*! full terrain extent in world units along x (0 = unlimited)
         */
        float64 _extentX = 0.0;

        /*! full terrain extent in world units along z (0 = unlimited)
         */
        float64 _extentZ = 0.0;

        /*! distance between height samples in world units
         */
        float64 _sampleSpacing = 4.0;

        /*! if true, areas below the sea level are covered by translucent blue water
         */
        bool _showWater = true;

        /*! which surface the preview draws
         */
        iVoxelTerrainPreviewMode _mode = iVoxelTerrainPreviewMode::Auto;

        /*! if true, move the preview window to the highest terrain within a search radius around the center

        Island presets can have most of their area under water, so a window at the center may show only sea floor.
        */
        bool _centerOnHighGround = true;
    };

    /*! renders an isometric (2:1) preview of a voxel terrain generator on the CPU

    In heightfield mode the preview shows the 2D column surface. In density mode it marches the
    signed density along the isometric view ray, so overhangs, waterline notches and cave openings
    are visible. Auto picks density mode when the settings sculpt the density in 3D. Areas below the sea level are
    covered by translucent blue water. The preview window is the full terrain extent if it is
    small, otherwise a window of at most MAX_BLOCKS x MAX_BLOCKS blocks around the center.
    Safe to call from worker threads.
    */
    class IGOR_API iVoxelTerrainPreview
    {
    public:
        /*! maximum preview window size in blocks of VOXEL_BLOCK_SIZE voxels per axis

        16 blocks (512 world units at LOD0) keep island groups of the island presets visible,
        while still limiting the preview to a small part of a large or unlimited terrain.
         */
        static constexpr int32 MAX_BLOCKS = 16;

        /*! renders the preview

        param generatorSettings generator settings snapshot to preview
        param previewSettings preview image and window settings
        
eturns rendered RGBA image
        */
        static iVoxelTerrainPreviewImage render(const iVoxelTerrainGeneratorSettings &generatorSettings,
                                                const iVoxelTerrainPreviewSettings &previewSettings = iVoxelTerrainPreviewSettings());
    };

} // namespace igor

#endif // IGOR_VOXEL_TERRAIN_PREVIEW_H
