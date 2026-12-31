#include <iaux/test/iaTest.h>

#include <igor/terrain/data/iVoxelBlock.h>
#include <igor/terrain/data/iVoxelData.h>
#include <igor/terrain/operations/iVoxelOperationSphere.h>

#include <cmath>

using namespace igor;

namespace
{
    const int64 GRID = 34;

    // block of LOD 0 at the origin covering voxels [0, 31] plus overlap
    iVoxelBlock makeBlock(uint8 initialDensity)
    {
        iVoxelBlock block;
        block._lod = 0;
        block._size = iVoxelBlock::VOXEL_BLOCK_SIZE;
        block._positionInLOD.set(0, 0, 0);
        block._voxelData = std::make_shared<iVoxelData>();
        block._voxelData->initData(GRID, GRID, GRID);
        if (initialDensity != 0)
        {
            for (int64 x = 0; x < GRID; ++x)
            {
                for (int64 y = 0; y < GRID; ++y)
                {
                    for (int64 z = 0; z < GRID; ++z)
                    {
                        block._voxelData->setVoxelDensity(iaVector3I(x, y, z), initialDensity);
                    }
                }
            }
        }
        return block;
    }

    bool isInside(const iaSphereI &sphere, int64 x, int64 y, int64 z)
    {
        const float64 dx = static_cast<float64>(x - sphere._center._x);
        const float64 dy = static_cast<float64>(y - sphere._center._y);
        const float64 dz = static_cast<float64>(z - sphere._center._z);
        return std::sqrt(dx * dx + dy * dy + dz * dz) <= static_cast<float64>(sphere._radius);
    }

    // counts voxels whose density does not match whether they are inside the sphere
    int64 countMismatches(const iVoxelBlock &block, const iaSphereI &sphere, uint8 insideDensity, uint8 outsideDensity)
    {
        int64 mismatches = 0;
        for (int64 x = 0; x < GRID; ++x)
        {
            for (int64 y = 0; y < GRID; ++y)
            {
                for (int64 z = 0; z < GRID; ++z)
                {
                    const uint8 expected = isInside(sphere, x, y, z) ? insideDensity : outsideDensity;
                    if (block._voxelData->getVoxelDensity(iaVector3I(x, y, z)) != expected)
                    {
                        mismatches++;
                    }
                }
            }
        }
        return mismatches;
    }
} // namespace

IAUX_TEST(VoxelOperationSphereTests, Boundings)
{
    iaSphereI sphere(iaVector3I(16, 16, 16), 4);
    iVoxelOperationSphere operation(sphere, 200);

    iAABoxI boundings;
    operation.getBoundings(boundings);

    IAUX_EXPECT_EQUAL(boundings._center, iaVector3I(16, 16, 16));
    IAUX_EXPECT_EQUAL(boundings._halfWidths, iaVector3I(4, 4, 4));
}

IAUX_TEST(VoxelOperationSphereTests, SetsDensityInsideSphere)
{
    iVoxelBlock block = makeBlock(0);

    iaSphereI sphere(iaVector3I(16, 16, 16), 4);
    iVoxelOperationSphere operation(sphere, 200);
    operation.apply(&block);

    IAUX_EXPECT_EQUAL(block._voxelData->getVoxelDensity(iaVector3I(16, 16, 16)), 200);
    IAUX_EXPECT_EQUAL(countMismatches(block, sphere, 200, 0), 0);
}

IAUX_TEST(VoxelOperationSphereTests, LeavesOutsideUnchanged)
{
    iVoxelBlock block = makeBlock(50);

    iaSphereI sphere(iaVector3I(16, 16, 16), 4);
    iVoxelOperationSphere operation(sphere, 200);
    operation.apply(&block);

    IAUX_EXPECT_EQUAL(countMismatches(block, sphere, 200, 50), 0);
}

IAUX_TEST(VoxelOperationSphereTests, SphereOutsideBlockChangesNothing)
{
    iVoxelBlock block = makeBlock(50);

    iaSphereI sphere(iaVector3I(500, 500, 500), 4);
    iVoxelOperationSphere operation(sphere, 200);
    operation.apply(&block);

    IAUX_EXPECT_EQUAL(countMismatches(block, sphere, 200, 50), 0);
}
