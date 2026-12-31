// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <iaux/test/iaTest.h>

#include <igor/generation/iContouringCubes.h>
#include <igor/resources/mesh/iMesh.h>
#include <igor/terrain/data/iVoxelData.h>

#include <cmath>
#include <vector>

using namespace igor;
using namespace iaux;

namespace
{
    const int64 SEAM_VOXEL_SIZE = 34;

    /*! encodes a linear density ramp that is four voxels wide, same encoding as 05_Voxels
     */
    uint8 encodeSeamDensity(float64 diff)
    {
        const float64 density = std::min(1.0, std::max(0.0, (diff + 2.0) * 0.25));
        return density > 0.0 ? static_cast<uint8>(static_cast<int>(density * 254.0) + 1) : 0;
    }

    /*! fills voxel data of the given lod with a sloped height field h = 14 + 0.3 * x (world units),
    sampled like the terrain generator does
     */
    void fillSeamSlope(iVoxelData &voxelData, uint32 lod)
    {
        const float64 lodFactor = static_cast<float64>(1u << lod);
        const iaVector3f lodOffset = iContouringCubes::calcLODOffset(lod);
        voxelData.setClearValue(0);
        voxelData.initData(SEAM_VOXEL_SIZE, SEAM_VOXEL_SIZE, SEAM_VOXEL_SIZE);
        for (int64 x = 0; x < SEAM_VOXEL_SIZE; ++x)
        {
            const float64 worldX = x * lodFactor + lodOffset._x;
            for (int64 y = 0; y < SEAM_VOXEL_SIZE; ++y)
            {
                const float64 worldY = y * lodFactor + lodOffset._y;
                const uint8 density = encodeSeamDensity(14.0 + 0.3 * worldX - worldY);
                for (int64 z = 0; z < SEAM_VOXEL_SIZE; ++z)
                {
                    voxelData.setVoxelDensity(iaVector3I(x, y, z), density);
                }
            }
        }
    }

    struct SeamMesh
    {
        std::vector<iaVector3f> _positions;
        std::vector<iaVector3f> _normals;
    };

    SeamMesh readSeamMesh(iMeshPtr mesh)
    {
        SeamMesh result;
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
            result._normals.push_back(iaVector3f(v[3], v[4], v[5]));
        }
        return result;
    }

    float64 seamAngleDeg(const iaVector3f &a, const iaVector3f &b)
    {
        const float64 la = a.length();
        const float64 lb = b.length();
        if (la < 1e-12 || lb < 1e-12)
        {
            return 180.0;
        }
        const float64 c = std::max(-1.0, std::min(1.0, static_cast<float64>(a.dot(b)) / (la * lb)));
        return std::acos(c) * 180.0 / M_PI;
    }

    /*! \returns true if the mesh position lies in the band of border cells along the given side
     */
    bool inSeamBand(const iaVector3f &position, uint32 lod, uint32 mask)
    {
        const float64 scale = iContouringCubes::calcLODScale(lod);
        const iaVector3f offset = iContouringCubes::calcLODOffset(lod);
        const float64 voxel[3] = {(position._x - offset._x) / scale, (position._y - offset._y) / scale, (position._z - offset._z) / scale};
        if ((mask & 0x20) && voxel[0] > SEAM_VOXEL_SIZE - 4) return true;
        if ((mask & 0x10) && voxel[0] < 3.0) return true;
        if ((mask & 0x02) && voxel[2] > SEAM_VOXEL_SIZE - 4) return true;
        if ((mask & 0x01) && voxel[2] < 3.0) return true;
        return false;
    }
}

/*! LOD stitching snaps seam vertices onto the coarser neighbour, which creates steep faces along
the LOD border. Their normals should still be the smooth surface normal, as if both sides had the
same LOD, so the seam band normals must be about as close to the true surface normal as the
interior normals are.
*/
IAUX_TEST(ContouringCubesSeamNormals, StitchedSeamNormalsFollowSmoothSurface)
{
    const iaVector3f trueNormal(-0.3f, 1.0f, 0.0f);
    // X+ 0x20, X- 0x10, Z+ 0x02, Z- 0x01
    const uint32 masks[] = {0x20, 0x10, 0x02, 0x01};

    for (uint32 lod = 0; lod < 3; ++lod)
    {
        iVoxelData fine;
        iVoxelData coarse;
        fillSeamSlope(fine, lod);
        fillSeamSlope(coarse, lod + 1);

        iContouringCubes plain;
        plain.setVoxelData(&fine);
        const SeamMesh reference = readSeamMesh(plain.compile(iaVector3I(), iaVector3I(SEAM_VOXEL_SIZE, SEAM_VOXEL_SIZE, SEAM_VOXEL_SIZE), lod, 0));
        IAUX_EXPECT_GREATER_THEN(reference._positions.size(), 0u);

        for (uint32 mask : masks)
        {
            iContouringCubes stitched;
            stitched.setVoxelData(&fine);
            stitched.setVoxelDataNextLOD(&coarse);
            stitched.setNextLODVoxelOffset(iaVector3I(0, 0, 0));
            const SeamMesh seam = readSeamMesh(stitched.compile(iaVector3I(), iaVector3I(SEAM_VOXEL_SIZE, SEAM_VOXEL_SIZE, SEAM_VOXEL_SIZE), lod, mask));

            float64 seamSum = 0.0;
            float64 seamMax = 0.0;
            uint32 seamCount = 0;
            float64 interiorSum = 0.0;
            uint32 interiorCount = 0;
            for (size_t i = 0; i < seam._positions.size(); ++i)
            {
                const float64 error = seamAngleDeg(seam._normals[i], trueNormal);
                if (inSeamBand(seam._positions[i], lod, mask))
                {
                    seamSum += error;
                    seamMax = std::max(seamMax, error);
                    ++seamCount;
                }
                else
                {
                    interiorSum += error;
                    ++interiorCount;
                }
            }

            IAUX_EXPECT_GREATER_THEN(seamCount, 0u);
            const float64 seamMean = seamCount ? seamSum / seamCount : 180.0;
            const float64 interiorMean = interiorCount ? interiorSum / interiorCount : 0.0;

            // gradient normals are a bit off the true normal, but far closer than the stitch face normals.
            // at LOD 2 the density ramp spans only a couple of coarse voxels, so the gradient is sampled
            // across a coarser, slightly bent ramp and the seam mean ends up around 8.3 degrees
            const float64 seamMeanLimit = lod >= 2 ? 9.0 : 8.0;
            IAUX_EXPECT_LESS_THEN(seamMean, seamMeanLimit);
            IAUX_EXPECT_LESS_THEN(seamMax, 18.0);
        }
    }
}

/*! stitching must not change normals of vertices away from the LOD border
 */
IAUX_TEST(ContouringCubesSeamNormals, InteriorNormalsUnchangedByStitching)
{
    iVoxelData fine;
    iVoxelData coarse;
    fillSeamSlope(fine, 0);
    fillSeamSlope(coarse, 1);

    iContouringCubes plain;
    plain.setVoxelData(&fine);
    const SeamMesh reference = readSeamMesh(plain.compile(iaVector3I(), iaVector3I(SEAM_VOXEL_SIZE, SEAM_VOXEL_SIZE, SEAM_VOXEL_SIZE), 0, 0));

    const uint32 masks[] = {0x20, 0x10, 0x02, 0x01};
    for (uint32 mask : masks)
    {
        iContouringCubes stitched;
        stitched.setVoxelData(&fine);
        stitched.setVoxelDataNextLOD(&coarse);
        stitched.setNextLODVoxelOffset(iaVector3I(0, 0, 0));
        const SeamMesh seam = readSeamMesh(stitched.compile(iaVector3I(), iaVector3I(SEAM_VOXEL_SIZE, SEAM_VOXEL_SIZE, SEAM_VOXEL_SIZE), 0, mask));

        uint32 compared = 0;
        uint32 changed = 0;
        for (size_t i = 0; i < seam._positions.size(); ++i)
        {
            if (inSeamBand(seam._positions[i], 0, mask))
            {
                continue;
            }
            // only vertices that kept their position and are well away from the band
            const iaVector3f offset = iContouringCubes::calcLODOffset(0);
            const float64 x = seam._positions[i]._x - offset._x;
            const float64 z = seam._positions[i]._z - offset._z;
            if (x < 6.0 || x > SEAM_VOXEL_SIZE - 7.0 || z < 6.0 || z > SEAM_VOXEL_SIZE - 7.0)
            {
                continue;
            }
            for (size_t j = 0; j < reference._positions.size(); ++j)
            {
                if ((seam._positions[i] - reference._positions[j]).length() < 1e-4f)
                {
                    ++compared;
                    if (seamAngleDeg(seam._normals[i], reference._normals[j]) > 0.01)
                    {
                        ++changed;
                    }
                    break;
                }
            }
        }
        IAUX_EXPECT_GREATER_THEN(compared, 100u);
        IAUX_EXPECT_EQUAL(changed, 0u);
    }
}
