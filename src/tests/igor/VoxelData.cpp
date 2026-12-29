#include <iaux/test/iaTest.h>

#include <igor/terrain/data/iVoxelData.h>

using namespace igor;

IAUX_TEST(VoxelDataTests, InitAndDefaults)
{
    iVoxelData data;
    IAUX_EXPECT_FALSE(data.hasData());
    IAUX_EXPECT_EQUAL(data.getWidth(), 0);
    IAUX_EXPECT_EQUAL(data.getHeight(), 0);
    IAUX_EXPECT_EQUAL(data.getDepth(), 0);
    IAUX_EXPECT_EQUAL(data.getClearValue(), 0);

    data.initData(4, 8, 4);
    IAUX_EXPECT_TRUE(data.hasData());
    IAUX_EXPECT_EQUAL(data.getWidth(), 4);
    IAUX_EXPECT_EQUAL(data.getHeight(), 8);
    IAUX_EXPECT_EQUAL(data.getDepth(), 4);

    bool allClear = true;
    for (int64 x = 0; x < 4; ++x)
    {
        for (int64 y = 0; y < 8; ++y)
        {
            for (int64 z = 0; z < 4; ++z)
            {
                if (data.getVoxelDensity(iaVector3I(x, y, z)) != 0 ||
                    data.getVoxelMaterial(iaVector3I(x, y, z)) != 0)
                {
                    allClear = false;
                }
            }
        }
    }
    IAUX_EXPECT_TRUE(allClear);

    // re-init with a different size
    data.initData(3, 3, 3);
    IAUX_EXPECT_EQUAL(data.getWidth(), 3);
    IAUX_EXPECT_EQUAL(data.getDepth(), 3);
}

IAUX_TEST(VoxelDataTests, DensityAndMaterial)
{
    iVoxelData data;
    data.initData(6, 6, 6);

    data.setVoxelDensity(iaVector3I(1, 2, 3), 200);
    IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(1, 2, 3)), 200);
    // neighbours stay clear
    IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(1, 3, 3)), 0);
    IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(2, 2, 3)), 0);
    IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(1, 2, 4)), 0);

    data.setVoxelDensity(iaVector3I(1, 2, 3), 50);
    IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(1, 2, 3)), 50);

    data.setVoxelMaterial(iaVector3I(3, 4, 5), 7);
    IAUX_EXPECT_EQUAL(data.getVoxelMaterial(iaVector3I(3, 4, 5)), 7);
    IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(3, 4, 5)), 0);
    IAUX_EXPECT_EQUAL(data.getVoxelMaterial(iaVector3I(3, 4, 4)), 0);

    // corners
    data.setVoxelDensity(iaVector3I(0, 0, 0), 1);
    data.setVoxelDensity(iaVector3I(5, 5, 5), 255);
    IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(0, 0, 0)), 1);
    IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(5, 5, 5)), 255);
}

IAUX_TEST(VoxelDataTests, Poles)
{
    iVoxelData data;
    data.initData(6, 6, 6);

    // pole from y = 1 with height 3
    data.setVoxelPole(iaVector3I(2, 1, 3), 3, 128);
    IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(2, 0, 3)), 0);
    IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(2, 1, 3)), 128);
    IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(2, 2, 3)), 128);
    IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(2, 3, 3)), 128);
    IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(2, 4, 3)), 0);

    iaRLE<uint8, uint8> &densityPole = data.getDensityPole(2, 3);
    IAUX_EXPECT_EQUAL(densityPole.getValue(2), 128);

    iaRLE<uint8, uint8> &materialPole = data.getMaterialPole(2, 3);
    materialPole.setValue(0, 9);
    IAUX_EXPECT_EQUAL(data.getVoxelMaterial(iaVector3I(2, 0, 3)), 9);
}

IAUX_TEST(VoxelDataTests, Lines)
{
    iVoxelData data;
    data.initData(8, 8, 8);

    data.setVoxelLine(iaVector3I(1, 1, 1), iaVector3I(5, 1, 1), 77);
    for (int64 x = 1; x <= 5; ++x)
    {
        IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(x, 1, 1)), 77);
    }
    IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(0, 1, 1)), 0);
    IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(6, 1, 1)), 0);

    // diagonal line includes both end points
    data.setVoxelLine(iaVector3I(6, 6, 6), iaVector3I(2, 2, 2), 33);
    IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(6, 6, 6)), 33);
    IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(2, 2, 2)), 33);
    IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(4, 4, 4)), 33);

    std::vector<uint8> line;
    data.getVoxelLine(iaVector3I(1, 1, 1), iaVector3I(5, 1, 1), line);
    IAUX_EXPECT_EQUAL(line.size(), 5);
    bool allSet = line.size() == 5;
    for (auto value : line)
    {
        if (value != 77)
        {
            allSet = false;
        }
    }
    IAUX_EXPECT_TRUE(allSet);

    std::vector<uint8> single;
    data.getVoxelLine(iaVector3I(0, 0, 0), iaVector3I(0, 0, 0), single);
    IAUX_EXPECT_EQUAL(single.size(), 1);
}

IAUX_TEST(VoxelDataTests, CopyClearAndClearValue)
{
    iVoxelData data;
    data.initData(6, 6, 6);
    data.setVoxelDensity(iaVector3I(1, 1, 1), 99);
    data.setVoxelMaterial(iaVector3I(2, 2, 2), 5);

    iVoxelData copy;
    data.getCopy(copy);
    IAUX_EXPECT_TRUE(copy.hasData());
    IAUX_EXPECT_EQUAL(copy.getWidth(), 6);
    IAUX_EXPECT_EQUAL(copy.getHeight(), 6);
    IAUX_EXPECT_EQUAL(copy.getDepth(), 6);
    IAUX_EXPECT_EQUAL(copy.getVoxelDensity(iaVector3I(1, 1, 1)), 99);
    IAUX_EXPECT_EQUAL(copy.getVoxelMaterial(iaVector3I(2, 2, 2)), 5);

    // copies are independent
    copy.setVoxelDensity(iaVector3I(1, 1, 1), 1);
    IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(1, 1, 1)), 99);

    data.clear();
    IAUX_EXPECT_EQUAL(data.getWidth(), 6);
    IAUX_EXPECT_EQUAL(data.getHeight(), 6);
    IAUX_EXPECT_EQUAL(data.getDepth(), 6);
    IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(1, 1, 1)), 0);
    IAUX_EXPECT_EQUAL(data.getVoxelMaterial(iaVector3I(2, 2, 2)), 0);

    iVoxelData cleared;
    cleared.setClearValue(11);
    IAUX_EXPECT_EQUAL(cleared.getClearValue(), 11);
    cleared.initData(3, 3, 3);
    IAUX_EXPECT_EQUAL(cleared.getVoxelDensity(iaVector3I(1, 1, 1)), 11);
    IAUX_EXPECT_EQUAL(cleared.getVoxelMaterial(iaVector3I(1, 1, 1)), 11);
}

IAUX_TEST(VoxelDataTests, Intersection)
{
    iVoxelData data;
    data.initData(8, 8, 8);

    // solid block at x = 4
    data.setVoxelDensity(iaVector3I(4, 3, 3), 150);

    iaVector3I hit;
    uint8 value = 0;
    IAUX_EXPECT_TRUE(data.getIntersection(iaVector3I(0, 3, 3), iaVector3I(7, 0, 0), hit, value));
    IAUX_EXPECT_EQUAL(hit._x, 4);
    IAUX_EXPECT_EQUAL(hit._y, 3);
    IAUX_EXPECT_EQUAL(hit._z, 3);
    IAUX_EXPECT_EQUAL(value, 150);

    // ray that misses the block
    IAUX_EXPECT_FALSE(data.getIntersection(iaVector3I(0, 5, 3), iaVector3I(7, 0, 0), hit, value));

    // ray that stops before the block
    IAUX_EXPECT_FALSE(data.getIntersection(iaVector3I(0, 3, 3), iaVector3I(3, 0, 0), hit, value));
}

IAUX_TEST(VoxelDataTests, NonCubicDimensions)
{
    // width 4, height 8, depth 6: all three dimensions differ
    iVoxelData data;
    data.initData(4, 8, 6);
    IAUX_EXPECT_EQUAL(data.getWidth(), 4);
    IAUX_EXPECT_EQUAL(data.getHeight(), 8);
    IAUX_EXPECT_EQUAL(data.getDepth(), 6);

    // every voxel gets its own value, so a wrong pole index shows up as a wrong value
    auto densityAt = [](int64 x, int64 y, int64 z) -> uint8
    {
        return static_cast<uint8>(1 + x + 4 * y + 32 * z);
    };
    auto materialAt = [](int64 x, int64 y, int64 z) -> uint8
    {
        return static_cast<uint8>(200 - x - 4 * y - 32 * z);
    };

    for (int64 x = 0; x < 4; ++x)
    {
        for (int64 y = 0; y < 8; ++y)
        {
            for (int64 z = 0; z < 6; ++z)
            {
                data.setVoxelDensity(iaVector3I(x, y, z), densityAt(x, y, z));
                data.setVoxelMaterial(iaVector3I(x, y, z), materialAt(x, y, z));
            }
        }
    }

    bool allMatch = true;
    for (int64 x = 0; x < 4; ++x)
    {
        for (int64 y = 0; y < 8; ++y)
        {
            for (int64 z = 0; z < 6; ++z)
            {
                if (data.getVoxelDensity(iaVector3I(x, y, z)) != densityAt(x, y, z) ||
                    data.getVoxelMaterial(iaVector3I(x, y, z)) != materialAt(x, y, z))
                {
                    allMatch = false;
                }
            }
        }
    }
    IAUX_EXPECT_TRUE(allMatch);

    // pole accessors address the same poles
    bool polesMatch = true;
    for (int64 x = 0; x < 4; ++x)
    {
        for (int64 z = 0; z < 6; ++z)
        {
            for (int64 y = 0; y < 8; ++y)
            {
                if (data.getDensityPole(x, z).getValue(static_cast<uint8>(y)) != densityAt(x, y, z) ||
                    data.getMaterialPole(x, z).getValue(static_cast<uint8>(y)) != materialAt(x, y, z))
                {
                    polesMatch = false;
                }
            }
        }
    }
    IAUX_EXPECT_TRUE(polesMatch);

    // setVoxelPole writes a vertical range of one pole only
    data.setVoxelPole(iaVector3I(3, 2, 5), 4, 250);
    IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(3, 1, 5)), densityAt(3, 1, 5));
    IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(3, 2, 5)), 250);
    IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(3, 5, 5)), 250);
    IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(3, 6, 5)), densityAt(3, 6, 5));
    IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(2, 3, 5)), densityAt(2, 3, 5));
    IAUX_EXPECT_EQUAL(data.getVoxelDensity(iaVector3I(3, 3, 4)), densityAt(3, 3, 4));

    // copy keeps the dimensions and the values
    iVoxelData copy;
    data.getCopy(copy);
    IAUX_EXPECT_EQUAL(copy.getWidth(), 4);
    IAUX_EXPECT_EQUAL(copy.getHeight(), 8);
    IAUX_EXPECT_EQUAL(copy.getDepth(), 6);
    IAUX_EXPECT_EQUAL(copy.getVoxelDensity(iaVector3I(0, 7, 5)), densityAt(0, 7, 5));
    IAUX_EXPECT_EQUAL(copy.getVoxelMaterial(iaVector3I(3, 0, 5)), materialAt(3, 0, 5));

    // clear keeps the dimensions and resets every voxel to the clear value
    data.setClearValue(3);
    data.clear();
    IAUX_EXPECT_EQUAL(data.getWidth(), 4);
    IAUX_EXPECT_EQUAL(data.getHeight(), 8);
    IAUX_EXPECT_EQUAL(data.getDepth(), 6);

    bool allClear = true;
    for (int64 x = 0; x < 4; ++x)
    {
        for (int64 y = 0; y < 8; ++y)
        {
            for (int64 z = 0; z < 6; ++z)
            {
                if (data.getVoxelDensity(iaVector3I(x, y, z)) != 3 ||
                    data.getVoxelMaterial(iaVector3I(x, y, z)) != 3)
                {
                    allClear = false;
                }
            }
        }
    }
    IAUX_EXPECT_TRUE(allClear);
}
