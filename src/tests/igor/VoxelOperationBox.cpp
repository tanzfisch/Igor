#include <iaux/test/iaTest.h>

#include <igor/data/iAABox.h>
#include <igor/terrain/data/iVoxelBlock.h>
#include <igor/terrain/data/iVoxelData.h>
#include <igor/terrain/operations/iVoxelOperationBox.h>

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

    int64 countDensity(const iVoxelBlock &block, uint8 density)
    {
        int64 count = 0;
        for (int64 x = 0; x < GRID; ++x)
        {
            for (int64 y = 0; y < GRID; ++y)
            {
                for (int64 z = 0; z < GRID; ++z)
                {
                    if (block._voxelData->getVoxelDensity(iaVector3I(x, y, z)) == density)
                    {
                        count++;
                    }
                }
            }
        }
        return count;
    }
} // namespace

IAUX_TEST(VoxelOperationBoxTests, Boundings)
{
    iAABoxI box(iaVector3I(10, 12, 14), iaVector3I(3, 4, 5));
    iVoxelOperationBox operation(box, 200);

    iAABoxI boundings;
    operation.getBoundings(boundings);

    IAUX_EXPECT_EQUAL(boundings._center, iaVector3I(10, 12, 14));
    IAUX_EXPECT_EQUAL(boundings._halfWidths, iaVector3I(3, 4, 5));
}

IAUX_TEST(VoxelOperationBoxTests, SetsDensityInsideBox)
{
    iVoxelBlock block = makeBlock(0);

    // box covering terrain voxels x,y,z in [8, 12]
    iAABoxI box = iAABoxI::fromMinMax(iaVector3I(8, 8, 8), iaVector3I(12, 12, 12));
    iVoxelOperationBox operation(box, 200);
    operation.apply(&block);

    IAUX_EXPECT_EQUAL(countDensity(block, 200), 5 * 5 * 5);
    IAUX_EXPECT_EQUAL(countDensity(block, 0), GRID * GRID * GRID - 5 * 5 * 5);
}

IAUX_TEST(VoxelOperationBoxTests, LeavesOutsideUnchanged)
{
    iVoxelBlock block = makeBlock(50);

    iAABoxI box = iAABoxI::fromMinMax(iaVector3I(8, 8, 8), iaVector3I(12, 12, 12));
    iVoxelOperationBox operation(box, 200);
    operation.apply(&block);

    IAUX_EXPECT_EQUAL(countDensity(block, 200), 5 * 5 * 5);
    IAUX_EXPECT_EQUAL(countDensity(block, 50), GRID * GRID * GRID - 5 * 5 * 5);
}

IAUX_TEST(VoxelOperationBoxTests, BoxOutsideBlockChangesNothing)
{
    iVoxelBlock block = makeBlock(50);

    iAABoxI box = iAABoxI::fromMinMax(iaVector3I(500, 500, 500), iaVector3I(510, 510, 510));
    iVoxelOperationBox operation(box, 200);
    operation.apply(&block);

    IAUX_EXPECT_EQUAL(countDensity(block, 50), GRID * GRID * GRID);
}
