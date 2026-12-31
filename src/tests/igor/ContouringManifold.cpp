// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <iaux/test/iaTest.h>

#include <igor/generation/iContouringCubes.h>
#include <igor/resources/mesh/iMesh.h>
#include <igor/terrain/data/iVoxelData.h>

#include <cmath>
#include <map>
#include <vector>

using namespace igor;
using namespace iaux;

namespace
{
    const int64 MANIFOLD_VOXEL_SIZE = 34;

    uint8 encodeManifoldDensity(float64 density)
    {
        density = std::min(1.0, std::max(0.0, density));
        return density > 0.0 ? static_cast<uint8>(static_cast<int>(density * 254.0) + 1) : 0;
    }

    /*! fills voxel data of the given lod with a density field of world coordinates,
    sampled like the terrain generator does
     */
    template <typename F>
    void fillManifoldField(iVoxelData &voxelData, uint32 lod, F field)
    {
        const float64 lodFactor = static_cast<float64>(1u << lod);
        const iaVector3f lodOffset = iContouringCubes::calcLODOffset(lod);
        voxelData.setClearValue(0);
        voxelData.initData(MANIFOLD_VOXEL_SIZE, MANIFOLD_VOXEL_SIZE, MANIFOLD_VOXEL_SIZE);
        for (int64 x = 0; x < MANIFOLD_VOXEL_SIZE; ++x)
        {
            for (int64 y = 0; y < MANIFOLD_VOXEL_SIZE; ++y)
            {
                for (int64 z = 0; z < MANIFOLD_VOXEL_SIZE; ++z)
                {
                    const float64 worldX = x * lodFactor + lodOffset._x;
                    const float64 worldY = y * lodFactor + lodOffset._y;
                    const float64 worldZ = z * lodFactor + lodOffset._z;
                    voxelData.setVoxelDensity(iaVector3I(x, y, z), encodeManifoldDensity(field(worldX, worldY, worldZ)));
                }
            }
        }
    }

    struct ManifoldMesh
    {
        std::vector<iaVector3f> _positions;
        std::vector<uint32> _indices;
    };

    ManifoldMesh readManifoldMesh(iMeshPtr mesh)
    {
        ManifoldMesh result;
        if (mesh == nullptr)
        {
            return result;
        }
        mesh->setKeepRawData(true);
        void *indexData = nullptr;
        void *vertexData = nullptr;
        uint32 indexDataSize = 0;
        uint32 vertexDataSize = 0;
        mesh->getRawData(indexData, indexDataSize, vertexData, vertexDataSize);
        const uint32 stride = mesh->getLayout().getStride();
        const uint8 *vertices = static_cast<const uint8 *>(vertexData);
        const uint32 count = stride != 0 ? vertexDataSize / stride : 0;
        for (uint32 i = 0; i < count; ++i)
        {
            const float32 *v = reinterpret_cast<const float32 *>(vertices + i * stride);
            result._positions.push_back(iaVector3f(v[0], v[1], v[2]));
        }
        const uint32 *indices = static_cast<const uint32 *>(indexData);
        for (uint32 i = 0; i < indexDataSize / sizeof(uint32); ++i)
        {
            result._indices.push_back(indices[i]);
        }
        return result;
    }

    /*! counts edges that are shared by more than two triangles
     */
    uint32 countNonManifoldEdges(const ManifoldMesh &mesh)
    {
        std::map<std::pair<uint32, uint32>, uint32> edgeCount;
        for (size_t t = 0; t + 2 < mesh._indices.size(); t += 3)
        {
            for (int k = 0; k < 3; ++k)
            {
                uint32 a = mesh._indices[t + k];
                uint32 b = mesh._indices[t + (k + 1) % 3];
                if (a > b)
                {
                    std::swap(a, b);
                }
                edgeCount[{a, b}]++;
            }
        }

        uint32 result = 0;
        for (const auto &edge : edgeCount)
        {
            if (edge.second > 2)
            {
                result++;
            }
        }
        return result;
    }
}

/*! a block with a coarser neighbour must stay a manifold mesh: no edge may be shared by more
than two triangles. Checked for every side, with surfaces that cross the block borders.
 */
IAUX_TEST(ContouringCubesManifold, StitchedBlocksHaveNoNonManifoldEdges)
{
    // X+ 0x20, X- 0x10, Y+ 0x08, Y- 0x04, Z+ 0x02, Z- 0x01
    const uint32 masks[] = {0x00, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01};

    auto wallX = [](float64 x, float64 y, float64 z) { return (15.3 - x + 2.0) * 0.25; };
    auto wallZ = [](float64 x, float64 y, float64 z) { return (17.7 - z + 2.0) * 0.25; };
    auto tilted = [](float64 x, float64 y, float64 z) { return (16.0 + 0.9 * x - y + 0.4 * z + 2.0) * 0.25; };
    auto sphereTop = [](float64 x, float64 y, float64 z) {
        const float64 dx = x - 16.0;
        const float64 dy = y - 27.0;
        const float64 dz = z - 16.0;
        return (10.0 - std::sqrt(dx * dx + dy * dy + dz * dz) + 2.0) * 0.25;
    };

    for (uint32 lod = 0; lod < 2; ++lod)
    {
        for (int field = 0; field < 4; ++field)
        {
            iVoxelData fine;
            iVoxelData coarse;
            const char *name = "";
            switch (field)
            {
            case 0:
                fillManifoldField(fine, lod, wallX);
                fillManifoldField(coarse, lod + 1, wallX);
                name = "wallX";
                break;
            case 1:
                fillManifoldField(fine, lod, wallZ);
                fillManifoldField(coarse, lod + 1, wallZ);
                name = "wallZ";
                break;
            case 2:
                fillManifoldField(fine, lod, tilted);
                fillManifoldField(coarse, lod + 1, tilted);
                name = "tilted";
                break;
            default:
                fillManifoldField(fine, lod, sphereTop);
                fillManifoldField(coarse, lod + 1, sphereTop);
                name = "sphereTop";
                break;
            }

            for (uint32 mask : masks)
            {
                iContouringCubes contouringCubes;
                contouringCubes.setVoxelData(&fine);
                contouringCubes.setVoxelDataNextLOD(&coarse);
                contouringCubes.setNextLODVoxelOffset(iaVector3I(0, 0, 0));
                const ManifoldMesh mesh = readManifoldMesh(contouringCubes.compile(iaVector3I(), iaVector3I(MANIFOLD_VOXEL_SIZE, MANIFOLD_VOXEL_SIZE, MANIFOLD_VOXEL_SIZE), lod, mask));
                const uint32 nonManifold = countNonManifoldEdges(mesh);
                con_debug("manifold lod " << lod << " " << name << " mask " << mask << ": triangles " << mesh._indices.size() / 3 << " non-manifold edges " << nonManifold);
                IAUX_EXPECT_EQUAL(nonManifold, 0u);
            }
        }
    }
}
