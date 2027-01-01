#include <iaux/test/iaTest.h>
#include <igor/terrain/iVoxelTerrainPreview.h>

using namespace igor;

IAUX_TEST(VoxelTerrainPreviewTests, ImageHasRequestedDimensionsAndIsDeterministic)
{
    iVoxelTerrainPreviewSettings preview;
    preview._width = 200;
    preview._height = 160;

    const auto settings = iVoxelTerrainGenerator::getPresetSettings(iVoxelTerrainPreset::RollingHills);
    const iVoxelTerrainPreviewImage a = iVoxelTerrainPreview::render(settings, preview);
    const iVoxelTerrainPreviewImage b = iVoxelTerrainPreview::render(settings, preview);

    IAUX_EXPECT_EQUAL(a._width, 200u);
    IAUX_EXPECT_EQUAL(a._height, 160u);
    IAUX_EXPECT_EQUAL(a._rgba.size(), static_cast<size_t>(200 * 160 * 4));
    IAUX_EXPECT_TRUE(a._rgba == b._rgba);

    bool opaque = false;
    for (size_t i = 3; i < a._rgba.size(); i += 4)
    {
        if (a._rgba[i] == 255)
        {
            opaque = true;
            break;
        }
    }
    IAUX_EXPECT_TRUE(opaque);
}

IAUX_TEST(VoxelTerrainPreviewTests, WaterTintBelowSeaLevel)
{
    auto countDifferent = [](const iVoxelTerrainPreviewImage &a, const iVoxelTerrainPreviewImage &b)
    {
        size_t count = 0;
        for (size_t i = 0; i + 3 < a._rgba.size() && i + 3 < b._rgba.size(); i += 4)
        {
            if (a._rgba[i] != b._rgba[i] || a._rgba[i + 1] != b._rgba[i + 1] || a._rgba[i + 2] != b._rgba[i + 2])
            {
                count++;
            }
        }
        return count;
    };

    auto countBlueDominant = [](const iVoxelTerrainPreviewImage &image)
    {
        size_t count = 0;
        for (size_t i = 0; i + 3 < image._rgba.size(); i += 4)
        {
            if (image._rgba[i + 3] == 255 && image._rgba[i + 2] > image._rgba[i] + 30 && image._rgba[i + 2] > image._rgba[i + 1])
            {
                count++;
            }
        }
        return count;
    };

    const auto islands = iVoxelTerrainGenerator::getPresetSettings(iVoxelTerrainPreset::KarstIslands);
    iVoxelTerrainPreviewSettings withWater;
    iVoxelTerrainPreviewSettings withoutWater;
    withoutWater._showWater = false;

    const iVoxelTerrainPreviewImage wet = iVoxelTerrainPreview::render(islands, withWater);
    const iVoxelTerrainPreviewImage dry = iVoxelTerrainPreview::render(islands, withoutWater);
    IAUX_EXPECT_TRUE(countDifferent(wet, dry) > 1000);
    IAUX_EXPECT_TRUE(countBlueDominant(wet) > countBlueDominant(dry));

    const auto hills = iVoxelTerrainGenerator::getPresetSettings(iVoxelTerrainPreset::RollingHills);
    const iVoxelTerrainPreviewImage hillsWet = iVoxelTerrainPreview::render(hills, withWater);
    const iVoxelTerrainPreviewImage hillsDry = iVoxelTerrainPreview::render(hills, withoutWater);
    IAUX_EXPECT_EQUAL(countDifferent(hillsWet, hillsDry), static_cast<size_t>(0));
}

IAUX_TEST(VoxelTerrainPreviewTests, DensityModeShowsOverhangsAndIsDeterministic)
{
    auto settings = iVoxelTerrainGenerator::getPresetSettings(iVoxelTerrainPreset::CavernousCliffs);
    iVoxelTerrainPreviewSettings preview;
    preview._width = 96;
    preview._height = 96;
    preview._mode = iVoxelTerrainPreviewMode::Heightfield;
    const iVoxelTerrainPreviewImage heightfield = iVoxelTerrainPreview::render(settings, preview);

    preview._mode = iVoxelTerrainPreviewMode::Density3D;
    const iVoxelTerrainPreviewImage density = iVoxelTerrainPreview::render(settings, preview);
    const iVoxelTerrainPreviewImage densityAgain = iVoxelTerrainPreview::render(settings, preview);

    size_t different = 0;
    for (size_t i = 0; i + 3 < heightfield._rgba.size(); i += 4)
    {
        if (heightfield._rgba[i] != density._rgba[i] ||
            heightfield._rgba[i + 1] != density._rgba[i + 1] ||
            heightfield._rgba[i + 2] != density._rgba[i + 2] ||
            heightfield._rgba[i + 3] != density._rgba[i + 3])
        {
            different++;
        }
    }

    IAUX_EXPECT_TRUE(different > 100);
    IAUX_EXPECT_TRUE(density._rgba == densityAgain._rgba);

    preview._mode = iVoxelTerrainPreviewMode::Auto;
    const iVoxelTerrainPreviewImage automatic = iVoxelTerrainPreview::render(settings, preview);
    IAUX_EXPECT_TRUE(automatic._rgba == density._rgba);
}
