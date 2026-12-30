// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <iaux/test/iaTest.h>

#include <igor/generation/iContouringCubes.h>
#include <igor/resources/mesh/iMesh.h>
#include <igor/terrain/data/iVoxelData.h>
#include <igor/terrain/tasks/iTaskGenerateVoxelMesh.h>
#include <igor/threading/iTaskManager.h>

#include <cmath>
#include <iostream>
#include <vector>

using namespace igor;
using namespace iaux;

namespace
{
    const int64 ISO_VOXEL_SIZE = 34;
    const float64 ISO_SLOPE = 0.2;
    const float64 ISO_BASE_HEIGHT = 12.0;

    /*! encodes a linear density ramp that is four voxels wide, same encoding as 05_Voxels

    \param diff signed vertical distance below the surface (positive inside)
    \returns encoded density
    */
    uint8 encodeIsoDensity(float64 diff)
    {
        const float64 density = std::min(1.0, std::max(0.0, (diff + 2.0) * 0.25));
        return density > 0.0 ? static_cast<uint8>(static_cast<int>(density * 254.0) + 1) : 0;
    }

    /*! fills voxel data with a gentle slope whose density is 0.5 at h(x) = 12 + 0.2 * x
    */
    void fillIsoSlope(iVoxelData &voxelData)
    {
        voxelData.setClearValue(0);
        voxelData.initData(ISO_VOXEL_SIZE, ISO_VOXEL_SIZE, ISO_VOXEL_SIZE);
        for (int64 x = 0; x < ISO_VOXEL_SIZE; ++x)
        {
            for (int64 y = 0; y < ISO_VOXEL_SIZE; ++y)
            {
                const float64 height = ISO_BASE_HEIGHT + ISO_SLOPE * static_cast<float64>(x);
                const uint8 density = encodeIsoDensity(height - static_cast<float64>(y));
                for (int64 z = 0; z < ISO_VOXEL_SIZE; ++z)
                {
                    voxelData.setVoxelDensity(iaVector3I(x, y, z), density);
                }
            }
        }
    }

    struct IsoMesh
    {
        std::vector<iaVector3f> _positions;
        std::vector<iaVector3f> _normals;
    };

    IsoMesh readIsoMesh(iMeshPtr mesh)
    {
        IsoMesh result;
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

    struct TerraceMetrics
    {
        uint32 _vertices = 0;
        float64 _rms = 0.0;
        float64 _maxError = 0.0;
        float64 _meanNormalAngle = 0.0;
        float64 _maxNormalAngle = 0.0;
    };

    /*! compares the mesh with the plane y = height + slope * x

    only vertices away from the volume border are measured
    */
    TerraceMetrics measureTerraces(const char *label, const IsoMesh &mesh, float64 slope, float64 height)
    {
        TerraceMetrics metrics;
        const float64 length = std::sqrt(1.0 + slope * slope);
        const iaVector3f expectedNormal(static_cast<float32>(-slope / length), static_cast<float32>(1.0 / length), 0.0f);
        float64 sumSquared = 0.0;
        float64 sumAngle = 0.0;

        for (size_t i = 0; i < mesh._positions.size(); ++i)
        {
            const iaVector3f &p = mesh._positions[i];
            if (p._x < 3.0f || p._x > ISO_VOXEL_SIZE - 5.0f || p._z < 3.0f || p._z > ISO_VOXEL_SIZE - 5.0f)
            {
                continue;
            }

            // perpendicular distance to the plane
            const float64 error = std::fabs(p._y - (height + slope * p._x)) / length;
            sumSquared += error * error;
            metrics._maxError = std::max(metrics._maxError, error);

            const iaVector3f &n = mesh._normals[i];
            const float64 nl = n.length();
            float64 angle = 180.0;
            if (nl > 1e-12)
            {
                const float64 c = std::max(-1.0, std::min(1.0, static_cast<float64>(n.dot(expectedNormal)) / nl));
                angle = std::acos(c) * 180.0 / M_PI;
            }
            sumAngle += angle;
            metrics._maxNormalAngle = std::max(metrics._maxNormalAngle, angle);
            ++metrics._vertices;
        }

        if (metrics._vertices > 0)
        {
            metrics._rms = std::sqrt(sumSquared / metrics._vertices);
            metrics._meanNormalAngle = sumAngle / metrics._vertices;
        }

        std::cerr << "[          ] " << label << ": vertices " << metrics._vertices
                  << ", rms " << metrics._rms << ", max error " << metrics._maxError
                  << ", mean normal angle " << metrics._meanNormalAngle
                  << ", max normal angle " << metrics._maxNormalAngle << std::endl;
        return metrics;
    }
}

/*! contouring cubes should follow the halfway iso surface on a gentle slope with a soft density
ramp, instead of the staircase where the density drops to zero
*/
IAUX_TEST(ContouringCubesIso, GentleSlopeFollowsIsoSurfaceWithoutTerraces)
{
    iVoxelData voxelData;
    fillIsoSlope(voxelData);

    iContouringCubes contouringCubes;
    contouringCubes.setVoxelData(&voxelData);
    const TerraceMetrics cc = measureTerraces("contouring cubes gentle slope", readIsoMesh(contouringCubes.compile(iaVector3I(), iaVector3I(ISO_VOXEL_SIZE, ISO_VOXEL_SIZE, ISO_VOXEL_SIZE))), ISO_SLOPE, ISO_BASE_HEIGHT);

    IAUX_EXPECT_GREATER_THEN(cc._vertices, 0u);
    IAUX_EXPECT_LESS_THEN(cc._rms, 0.1);
    IAUX_EXPECT_LESS_THEN(cc._maxError, 0.25);
    IAUX_EXPECT_LESS_THEN(cc._meanNormalAngle, 5.0);
}

namespace
{
    /*! mesh task that can be run synchronously by a test
    */
    class TestIsoVoxelMeshTask : public iTaskGenerateVoxelMesh
    {
    public:
        TestIsoVoxelMeshTask(std::shared_ptr<iVoxelMeshTaskData> data, uint32 priority)
            : iTaskGenerateVoxelMesh(std::move(data), priority)
        {
        }

        void execute()
        {
            run();
        }
    };

    /*! fills voxel data with one density up to y=9 and another density above
    */
    void fillIsoTwoLayers(iVoxelData &voxelData, uint8 lower, uint8 upper)
    {
        voxelData.setClearValue(upper);
        voxelData.initData(ISO_VOXEL_SIZE, ISO_VOXEL_SIZE, ISO_VOXEL_SIZE);
        for (int64 x = 0; x < ISO_VOXEL_SIZE; ++x)
        {
            for (int64 z = 0; z < ISO_VOXEL_SIZE; ++z)
            {
                for (int64 y = 0; y <= 9; ++y)
                {
                    voxelData.setVoxelDensity(iaVector3I(x, y, z), lower);
                }
            }
        }
    }

    float64 rescaleIsoDensity(uint8 density)
    {
        return density > 0 ? (static_cast<float64>(density) - 1.0) / 254.0 : 0.0;
    }
}

/*! a flat transition between two densities above zero, contouring cubes must place the surface
at the linearly interpolated iso crossing, and a custom iso level must move it accordingly
*/
IAUX_TEST(ContouringCubesIso, TwoIntermediateDensitiesInterpolateAtIsoLevel)
{
    iVoxelData voxelData;
    fillIsoTwoLayers(voxelData, 201, 51);

    const float64 a = rescaleIsoDensity(201);
    const float64 b = rescaleIsoDensity(51);

    for (float64 iso : {0.5, 0.3, 0.7})
    {
        iContouringCubes contouringCubes;
        contouringCubes.setVoxelData(&voxelData);
        IAUX_EXPECT_NEAR(contouringCubes.getIsoLevel(), 0.5, 1e-12);
        contouringCubes.setIsoLevel(iso);
        IAUX_EXPECT_NEAR(contouringCubes.getIsoLevel(), iso, 1e-12);

        const IsoMesh mesh = readIsoMesh(contouringCubes.compile(iaVector3I(), iaVector3I(ISO_VOXEL_SIZE, ISO_VOXEL_SIZE, ISO_VOXEL_SIZE)));
        IAUX_EXPECT_GREATER_THEN(mesh._positions.size(), 0u);

        const float64 expected = 9.0 + (iso - a) / (b - a);
        float64 maxError = 0.0;
        for (const auto &p : mesh._positions)
        {
            if (p._x < 3.0f || p._x > ISO_VOXEL_SIZE - 5.0f || p._z < 3.0f || p._z > ISO_VOXEL_SIZE - 5.0f)
            {
                continue;
            }
            maxError = std::max(maxError, std::fabs(static_cast<float64>(p._y) - expected));
        }
        std::cerr << "[          ] contouring cubes two layers iso " << iso << ": expected y " << expected << ", max error " << maxError << std::endl;
        IAUX_EXPECT_LESS_THEN(maxError, 1e-3);
    }

    // both layers are on the same side of the iso level
    for (float64 iso : {0.1, 0.9})
    {
        iContouringCubes contouringCubes;
        contouringCubes.setVoxelData(&voxelData);
        contouringCubes.setIsoLevel(iso);
        const IsoMesh mesh = readIsoMesh(contouringCubes.compile(iaVector3I(), iaVector3I(ISO_VOXEL_SIZE, ISO_VOXEL_SIZE, ISO_VOXEL_SIZE)));
        IAUX_EXPECT_EQUAL(mesh._positions.size(), 0u);
    }
}

/*! the mesh task passes the shared iso level to contouring cubes
*/
IAUX_TEST(ContouringCubesIso, MeshTaskPassesIsoLevelToContouringCubes)
{
    auto data = std::make_shared<iVoxelMeshTaskData>();
    data->_voxelData = new iVoxelData();
    fillIsoTwoLayers(*data->_voxelData, 201, 51);
    data->_isoLevel = 0.7;

    TestIsoVoxelMeshTask task(data, iTask::TASK_PRIORITY_DEFAULT);
    task.execute();

    const IsoMesh mesh = readIsoMesh(data->_mesh);
    IAUX_EXPECT_GREATER_THEN(mesh._positions.size(), 0u);
    const float64 a = rescaleIsoDensity(201);
    const float64 b = rescaleIsoDensity(51);
    const float64 expected = 9.0 + (0.7 - a) / (b - a);
    float64 maxError = 0.0;
    for (const auto &p : mesh._positions)
    {
        if (p._x < 3.0f || p._x > ISO_VOXEL_SIZE - 5.0f || p._z < 3.0f || p._z > ISO_VOXEL_SIZE - 5.0f)
        {
            continue;
        }
        maxError = std::max(maxError, std::fabs(static_cast<float64>(p._y) - expected));
    }
    IAUX_EXPECT_LESS_THEN(maxError, 1e-3);
}
