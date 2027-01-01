#include <iaux/test/iaTest.h>

#include <igor/entities/components/iVoxelTerrainComponent.h>
#include <igor/terrain/iVoxelTerrainGenerator.h>
#include <igor/generation/iContouringCubes.h>
#include <igor/terrain/data/iVoxelBlock.h>
#include <igor/terrain/tasks/iTaskGenerateVoxels.h>

#include <memory>
#include <thread>
#include <vector>

using namespace igor;

namespace
{
    struct TerrainGeneratorCopyAccess
    {
        typedef iEntityComponentPtr (iVoxelTerrainComponent::*type)();
        friend type getTerrainGeneratorCopyAccess(TerrainGeneratorCopyAccess);
    };

    template <typename Tag, typename Tag::type Member>
    struct TerrainGeneratorAccess
    {
        friend typename Tag::type getTerrainGeneratorCopyAccess(Tag)
        {
            return Member;
        }
    };

    template struct TerrainGeneratorAccess<TerrainGeneratorCopyAccess, &iVoxelTerrainComponent::getCopy>;

    std::unique_ptr<iVoxelTerrainComponent> copyTerrain(iVoxelTerrainComponent &terrain)
    {
        auto getCopy = getTerrainGeneratorCopyAccess(TerrainGeneratorCopyAccess());
        return std::unique_ptr<iVoxelTerrainComponent>(static_cast<iVoxelTerrainComponent *>((terrain.*getCopy)()));
    }

    std::shared_ptr<iVoxelBlockInfo> createBlockInfo(std::shared_ptr<iVoxelData> data, int64 y = 0, uint32 lod = 1, uint64 size = 16)
    {
        auto info = std::make_shared<iVoxelBlockInfo>();
        info->_positionInLOD = iaVector3I(0, y, 0);
        info->_lod = lod;
        info->_size = size;
        info->_voxelData = data.get();
        return info;
    }

    std::vector<uint8> readDensities(iVoxelData &data)
    {
        std::vector<uint8> result;
        for (int64 x = 0; x < data.getWidth(); ++x)
        {
            for (int64 z = 0; z < data.getDepth(); ++z)
            {
                for (int64 y = 0; y < data.getHeight(); ++y)
                {
                    result.push_back(data.getVoxelDensity(iaVector3I(x, y, z)));
                }
            }
        }
        return result;
    }

    std::vector<uint8> generateBlock(iVoxelTerrainGenerateDelegate delegate, int64 y = 0, uint32 lod = 1, uint64 size = 16)
    {
        auto data = std::make_shared<iVoxelData>();
        auto info = createBlockInfo(data, y, lod, size);
        delegate(info.get());
        return readDensities(*data);
    }

    iVoxelTerrainGenerateDelegate bindGenerator(iVoxelTerrainGenerator &generator)
    {
        return iVoxelTerrainGenerateDelegate(&generator, &iVoxelTerrainGenerator::generate);
    }

    class TerrainGeneratorTestTask : public iTaskGenerateVoxels
    {
    public:
        TerrainGeneratorTestTask(std::shared_ptr<iVoxelBlockInfo> info, std::shared_ptr<iVoxelData> data, iVoxelTerrainGenerateDelegate delegate)
            : iTaskGenerateVoxels(std::move(info), std::move(data), 0, delegate)
        {
        }

        void execute()
        {
            run();
        }
    };

    void generateCustomTerrain(iVoxelBlockInfo *info)
    {
        info->_voxelData->setClearValue(77);
        info->_voxelData->initData(info->_size, info->_size, info->_size);
        info->_transition = false;
    }
}

IAUX_TEST(VoxelTerrainGeneratorTests, DefaultsAndSettings)
{
    iVoxelTerrainGenerator generator;
    IAUX_EXPECT_EQUAL(generator.getSeed(), 1337u);
    IAUX_EXPECT_EQUAL(generator.getOctaves(), 4);
    IAUX_EXPECT_NEAR(generator.getFrequency(), 0.008, 1e-12);
    IAUX_EXPECT_NEAR(generator.getPersistence(), 0.5, 1e-12);
    IAUX_EXPECT_NEAR(generator.getMinHeight(), 8.0, 1e-12);
    IAUX_EXPECT_NEAR(generator.getMaxHeight(), 48.0, 1e-12);

    generator.setSeed(42);
    generator.setOctaves(2);
    generator.setFrequency(0.02);
    generator.setPersistence(0.7);
    generator.setHeightRange(100.0, 120.0);

    IAUX_EXPECT_EQUAL(generator.getSeed(), 42u);
    IAUX_EXPECT_EQUAL(generator.getOctaves(), 2);
    IAUX_EXPECT_NEAR(generator.getFrequency(), 0.02, 1e-12);
    IAUX_EXPECT_NEAR(generator.getPersistence(), 0.7, 1e-12);
    IAUX_EXPECT_NEAR(generator.getMinHeight(), 100.0, 1e-12);
    IAUX_EXPECT_NEAR(generator.getMaxHeight(), 120.0, 1e-12);

    iVoxelTerrainGenerator copy(generator);
    IAUX_EXPECT_EQUAL(copy.getSeed(), 42u);
    IAUX_EXPECT_TRUE(generateBlock(bindGenerator(copy)) == generateBlock(bindGenerator(generator)));
}

IAUX_TEST(VoxelTerrainGeneratorTests, SolidBelowAndEmptyAboveHeightRange)
{
    iVoxelTerrainGenerator generator;

    auto belowData = std::make_shared<iVoxelData>();
    auto belowInfo = createBlockInfo(belowData, 0, 0, 4);
    belowInfo->_transition = true;
    generator.generate(belowInfo.get());
    const auto below = readDensities(*belowData);
    IAUX_EXPECT_FALSE(below.empty());
    for (uint8 density : below)
    {
        IAUX_EXPECT_EQUAL(density, 255u);
    }
    IAUX_EXPECT_FALSE(belowInfo->_transition);

    auto aboveData = std::make_shared<iVoxelData>();
    auto aboveInfo = createBlockInfo(aboveData, 2, 0, 32);
    aboveInfo->_transition = true;
    generator.generate(aboveInfo.get());
    const auto above = readDensities(*aboveData);
    IAUX_EXPECT_FALSE(above.empty());
    for (uint8 density : above)
    {
        IAUX_EXPECT_EQUAL(density, 0u);
    }
    IAUX_EXPECT_FALSE(aboveInfo->_transition);

    generator.setHeightRange(200.0, 210.0);
    IAUX_EXPECT_EQUAL(generateBlock(bindGenerator(generator), 2, 0, 32)[0], 255u);
}

IAUX_TEST(VoxelTerrainGeneratorTests, SeedsAndConcurrentGeneration)
{
    iVoxelTerrainGenerator first;
    iVoxelTerrainGenerator second;
    const auto original = generateBlock(bindGenerator(first));

    IAUX_EXPECT_TRUE(original == generateBlock(bindGenerator(second)));

    second.setSeed(2024);
    IAUX_EXPECT_TRUE(original != generateBlock(bindGenerator(second)));

    second.setSeed(1337);
    IAUX_EXPECT_TRUE(original == generateBlock(bindGenerator(second)));

    std::vector<std::vector<uint8>> results(4);
    std::vector<std::thread> threads;
    for (size_t i = 0; i < results.size(); ++i)
    {
        threads.emplace_back([&first, &results, i]()
                             { results[i] = generateBlock(bindGenerator(first)); });
    }
    for (auto &thread : threads)
    {
        thread.join();
    }
    for (const auto &result : results)
    {
        IAUX_EXPECT_TRUE(original == result);
    }
}

IAUX_TEST(VoxelTerrainGeneratorTests, ComponentAppliesChangesOnReset)
{
    iVoxelTerrainComponent terrain;
    IAUX_EXPECT_TRUE(terrain.getTerrainGenerator() != nullptr);
    auto generator = terrain.getTerrainGenerator();

    iVoxelTerrainGenerator reference;
    const auto original = generateBlock(bindGenerator(reference));
    IAUX_EXPECT_TRUE(generateBlock(terrain.getGenerateVoxelsDelegate()) == original);

    // settings changed before the reset are not visible to workers
    generator->setSeed(99);
    generator->setFrequency(0.03);
    IAUX_EXPECT_TRUE(generateBlock(terrain.getGenerateVoxelsDelegate()) == original);

    terrain.reset();
    reference.setSeed(99);
    reference.setFrequency(0.03);
    const auto changed = generateBlock(terrain.getGenerateVoxelsDelegate());
    IAUX_EXPECT_TRUE(changed == generateBlock(bindGenerator(reference)));
    IAUX_EXPECT_TRUE(changed != original);
    IAUX_EXPECT_TRUE(terrain.getTerrainGenerator() == generator);
}

IAUX_TEST(VoxelTerrainGeneratorTests, ComponentCopyHasIndependentGenerator)
{
    auto terrain = std::make_unique<iVoxelTerrainComponent>();
    terrain->getTerrainGenerator()->setSeed(123);
    terrain->reset();

    auto copy = copyTerrain(*terrain);
    IAUX_EXPECT_TRUE(copy->getTerrainGenerator() != nullptr);
    IAUX_EXPECT_TRUE(copy->getTerrainGenerator() != terrain->getTerrainGenerator());
    IAUX_EXPECT_EQUAL(copy->getTerrainGenerator()->getSeed(), 123u);

    const auto original = generateBlock(terrain->getGenerateVoxelsDelegate());
    terrain.reset();

    IAUX_EXPECT_TRUE(generateBlock(copy->getGenerateVoxelsDelegate()) == original);

    copy->getTerrainGenerator()->setSeed(456);
    copy->reset();
    iVoxelTerrainGenerator reference;
    reference.setSeed(456);
    IAUX_EXPECT_TRUE(generateBlock(copy->getGenerateVoxelsDelegate()) == generateBlock(bindGenerator(reference)));
}

IAUX_TEST(VoxelTerrainGeneratorTests, CustomDelegateOverridesDefaultGenerator)
{
    iVoxelTerrainComponent terrain;
    iVoxelTerrainGenerateDelegate custom(&generateCustomTerrain);
    terrain.setGenerateVoxelsDelegate(custom);

    auto allCustom = [](const std::vector<uint8> &densities)
    {
        if (densities.empty())
        {
            return false;
        }
        for (uint8 density : densities)
        {
            if (density != 77u)
            {
                return false;
            }
        }
        return true;
    };

    IAUX_EXPECT_TRUE(allCustom(generateBlock(terrain.getGenerateVoxelsDelegate(), 0, 0, 4)));

    terrain.getTerrainGenerator()->setSeed(5);
    terrain.reset();
    terrain.setLODCount(3);
    IAUX_EXPECT_TRUE(allCustom(generateBlock(terrain.getGenerateVoxelsDelegate(), 0, 0, 4)));

    auto copy = copyTerrain(terrain);
    IAUX_EXPECT_TRUE(allCustom(generateBlock(copy->getGenerateVoxelsDelegate(), 0, 0, 4)));
    copy->reset();
    IAUX_EXPECT_TRUE(allCustom(generateBlock(copy->getGenerateVoxelsDelegate(), 0, 0, 4)));

    iVoxelTerrainComponent constructed(custom);
    IAUX_EXPECT_TRUE(allCustom(generateBlock(constructed.getGenerateVoxelsDelegate(), 0, 0, 4)));
    constructed.reset();
    IAUX_EXPECT_TRUE(allCustom(generateBlock(constructed.getGenerateVoxelsDelegate(), 0, 0, 4)));
}

IAUX_TEST(VoxelTerrainGeneratorTests, TaskKeepsGeneratorAlive)
{
    auto generator = std::make_shared<iVoxelTerrainGenerator>();
    std::weak_ptr<iVoxelTerrainGenerator> weak = generator;
    const auto expected = generateBlock(bindGenerator(*generator));

    auto data = std::make_shared<iVoxelData>();
    auto info = createBlockInfo(data);
    {
        TerrainGeneratorTestTask task(info, data, bindGenerator(*generator));
        task.setTerrainGenerator(generator);
        generator.reset();

        IAUX_EXPECT_FALSE(weak.expired());
        task.execute();
        IAUX_EXPECT_TRUE(readDensities(*data) == expected);
    }
    IAUX_EXPECT_TRUE(weak.expired());
}

IAUX_TEST(VoxelTerrainGeneratorTests, SignedDensityEncodingMatchesContouringCubes)
{
    // density 0 outside, 1..255 rescaled with iso 0.5 at sd = 0 (density 128)
    IAUX_EXPECT_EQUAL(iVoxelTerrainGenerator::signedDensityToVoxel(-10.0, 1.0), 0u);
    IAUX_EXPECT_EQUAL(iVoxelTerrainGenerator::signedDensityToVoxel(-2.0, 1.0), 0u);
    IAUX_EXPECT_EQUAL(iVoxelTerrainGenerator::signedDensityToVoxel(0.0, 1.0), 128u);
    IAUX_EXPECT_EQUAL(iVoxelTerrainGenerator::signedDensityToVoxel(2.0, 1.0), 255u);
    IAUX_EXPECT_EQUAL(iVoxelTerrainGenerator::signedDensityToVoxel(10.0, 1.0), 255u);

    IAUX_EXPECT_TRUE(iVoxelTerrainGenerator::signedDensityToVoxel(0.1, 1.0) >= 128u);
    IAUX_EXPECT_TRUE(iVoxelTerrainGenerator::signedDensityToVoxel(-0.1, 1.0) < 128u);
}

IAUX_TEST(VoxelTerrainGeneratorTests, PresetsApplyAndAreDeterministic)
{
    const iVoxelTerrainPreset presets[] = {
        iVoxelTerrainPreset::RollingHills,
        iVoxelTerrainPreset::Mountains,
        iVoxelTerrainPreset::Archipelago,
        iVoxelTerrainPreset::KarstIslands,
        iVoxelTerrainPreset::VolcanicIslands,
        iVoxelTerrainPreset::RingAtolls,
        iVoxelTerrainPreset::BraidedDelta};

    for (iVoxelTerrainPreset preset : presets)
    {
        iVoxelTerrainGenerator first;
        iVoxelTerrainGenerator second;
        first.applyPreset(preset);
        second.applyPreset(preset);

        IAUX_EXPECT_FALSE(iVoxelTerrainGenerator::getPresetName(preset).isEmpty());

        const auto blockA = generateBlock(bindGenerator(first), 0, 1, 16);
        const auto blockB = generateBlock(bindGenerator(second), 0, 1, 16);
        IAUX_EXPECT_TRUE(blockA == blockB);

        const auto colA = first.sampleColumn(120.0, 240.0, 1.0);
        const auto colB = second.sampleColumn(120.0, 240.0, 1.0);
        IAUX_EXPECT_NEAR(colA._height, colB._height, 1e-12);
        IAUX_EXPECT_TRUE(std::isfinite(colA._height));
        IAUX_EXPECT_TRUE(colA._invSlope > 0.0 && colA._invSlope <= 1.0);
    }

    iVoxelTerrainGenerator m1;
    m1.applyPreset(iVoxelTerrainPreset::Mountains);
    iVoxelTerrainGenerator m2(m1);
    m2.setSeed(9999);
    IAUX_EXPECT_TRUE(std::abs(m1.sampleColumn(350.0, 420.0, 1.0)._height -
                              m2.sampleColumn(350.0, 420.0, 1.0)._height) > 1e-3);
}

IAUX_TEST(VoxelTerrainGeneratorTests, SettingsLerpAnd3DSculpting)
{
    const auto a = iVoxelTerrainGenerator::getPresetSettings(iVoxelTerrainPreset::Mountains);
    const auto b = iVoxelTerrainGenerator::getPresetSettings(iVoxelTerrainPreset::Archipelago);
    const auto mid = iVoxelTerrainGenerator::lerpSettings(a, b, 0.5);

    IAUX_EXPECT_NEAR(mid._reliefAmplitude, 0.5 * (a._reliefAmplitude + b._reliefAmplitude), 1e-9);
    IAUX_EXPECT_NEAR(mid._maskStrength, 0.5 * (a._maskStrength + b._maskStrength), 1e-9);

    iVoxelTerrainGenerator karst;
    karst.applyPreset(iVoxelTerrainPreset::KarstIslands);
    auto settings = karst.getSettings();
    settings._sculptOnlyCells = false;
    karst.setSettings(settings);

    const auto col = karst.sampleColumn(50.0, 50.0, 1.0);
    const float64 yAtNotch = settings._seaLevel + 1.2;
    const float64 pureSd = (col._height - yAtNotch) * col._invSlope;
    const float64 sculptedSd = karst.sampleSignedDensity(50.0, yAtNotch, 50.0, col);
    IAUX_EXPECT_TRUE(std::isfinite(sculptedSd));
    IAUX_EXPECT_TRUE(std::abs(sculptedSd - pureSd) > 1e-3);
}

IAUX_TEST(VoxelTerrainGeneratorTests, SampleColumnHeightMatchesGeneratedSurface)
{
    const iVoxelTerrainPreset presets[] = {
        iVoxelTerrainPreset::RollingHills,
        iVoxelTerrainPreset::Archipelago,
        iVoxelTerrainPreset::KarstIslands};

    const int32 blockSize = iVoxelBlock::VOXEL_BLOCK_SIZE;

    for (const iVoxelTerrainPreset preset : presets)
    {
        iVoxelTerrainGenerator generator;
        generator.applyPreset(preset);
        const iVoxelTerrainGeneratorSettings &settings = generator.getSettings();

        const float64 points[][2] = {{5.0, 7.0}, {40.0, 21.0}, {77.0, 90.0}, {12.0, 110.0}};
        for (const auto &point : points)
        {
            const float64 worldX = point[0];
            const float64 worldZ = point[1];

            const float64 height = iVoxelTerrainGenerator::sampleColumnHeight(worldX, worldZ, settings);
            IAUX_EXPECT_NEAR(height, generator.sampleColumn(worldX, worldZ, 1.0)._height, 1e-12);
            IAUX_EXPECT_NEAR(height, iVoxelTerrainGenerator::sampleColumnHeight(worldX, worldZ, settings), 1e-12);

            const int64 bx = static_cast<int64>(std::floor(worldX / blockSize));
            const int64 bz = static_cast<int64>(std::floor(worldZ / blockSize));
            const int64 vx = static_cast<int64>(worldX) - bx * blockSize;
            const int64 vz = static_cast<int64>(worldZ) - bz * blockSize;

            bool found = false;
            float64 surface = 0.0;
            for (int64 by = 15; by >= 0 && !found; --by)
            {
                iVoxelData data;
                iVoxelBlockInfo info;
                info._positionInLOD = iaVector3I(bx, by, bz);
                info._lod = 0;
                info._lodOffset = iContouringCubes::calcLODOffset(0);
                info._size = blockSize + iVoxelBlock::VOXEL_BLOCK_OVERLAP;
                info._voxelData = &data;
                generator.generate(&info);

                for (int64 y = blockSize - 1; y >= 0; --y)
                {
                    if (data.getVoxelDensity(iaVector3I(vx, y, vz)) >= 128)
                    {
                        surface = static_cast<float64>(by * blockSize + y);
                        found = true;
                        break;
                    }
                }
            }

            IAUX_EXPECT_TRUE(found);
            IAUX_EXPECT_TRUE(std::abs(surface - height) <= 1.0 + 1e-6);
        }
    }
}

IAUX_TEST(VoxelTerrainGeneratorTests, WarpAndCaveDefaultsKeepPresetsDeterministic)
{
    const iVoxelTerrainGeneratorSettings defaults;
    IAUX_EXPECT_NEAR(defaults._warpScale, 0.55, 1e-12);
    IAUX_EXPECT_EQUAL(defaults._warpOctaves, static_cast<int64>(1));
    IAUX_EXPECT_TRUE(defaults._warpType == iVoxelTerrainWarpType::Gradient);
    IAUX_EXPECT_NEAR(defaults._warp2Amplitude, 0.0, 1e-12);
    IAUX_EXPECT_NEAR(defaults._verticalWarp, 0.0, 1e-12);
    IAUX_EXPECT_TRUE(defaults._caveStyle == iVoxelTerrainCaveStyle::Spaghetti);
    IAUX_EXPECT_EQUAL(defaults._caveOctaves, static_cast<int64>(2));
    IAUX_EXPECT_NEAR(defaults._caveWidth, 0.24, 1e-12);
    IAUX_EXPECT_NEAR(defaults._caveVerticalStretch, 0.85, 1e-12);
    IAUX_EXPECT_NEAR(defaults._caveMinDepth, -2.0, 1e-12);
    IAUX_EXPECT_NEAR(defaults._caveMaxDepth, 0.0, 1e-12);
    IAUX_EXPECT_NEAR(defaults._caveMinHeightOffset, -6.0, 1e-12);
    IAUX_EXPECT_NEAR(defaults._caveEntranceStrength, 1.0, 1e-12);
    IAUX_EXPECT_EQUAL(defaults._caveSeedOffset, 0u);

    const auto mountains = iVoxelTerrainGenerator::getPresetSettings(iVoxelTerrainPreset::Mountains);
    auto secondWarp = mountains;
    secondWarp._warp2Amplitude = 0.0;
    secondWarp._warp2Scale = 3.7;
    for (int32 i = 0; i < 64; ++i)
    {
        const float64 x = i * 17.3;
        const float64 z = i * -9.1;
        IAUX_EXPECT_EQUAL(iVoxelTerrainGenerator::sampleColumnHeight(x, z, mountains), iVoxelTerrainGenerator::sampleColumnHeight(x, z, secondWarp));
    }

    auto warped = mountains;
    warped._warp2Amplitude = 25.0;
    bool changed = false;
    for (int32 i = 0; i < 64 && !changed; ++i)
    {
        const float64 x = i * 17.3;
        const float64 z = i * -9.1;
        changed = iVoxelTerrainGenerator::sampleColumnHeight(x, z, mountains) != iVoxelTerrainGenerator::sampleColumnHeight(x, z, warped);
    }
    IAUX_EXPECT_TRUE(changed);

    iVoxelTerrainGenerator first;
    iVoxelTerrainGenerator second;
    first.applyPreset(iVoxelTerrainPreset::CavernousCliffs);
    second.applyPreset(iVoxelTerrainPreset::CavernousCliffs);
    IAUX_EXPECT_FALSE(iVoxelTerrainGenerator::getPresetName(iVoxelTerrainPreset::CavernousCliffs).isEmpty());
    IAUX_EXPECT_TRUE(generateBlock(bindGenerator(first), 0, 0, 33) == generateBlock(bindGenerator(second), 0, 0, 33));
}

IAUX_TEST(VoxelTerrainGeneratorTests, CavesOffKeepsDensityIdentical)
{
    auto settings = iVoxelTerrainGenerator::getPresetSettings(iVoxelTerrainPreset::Mountains);
    settings._sculptOnlyCells = false;
    settings._overhangStrength = 0.0;
    settings._notchDepth = 0.0;

    auto strengthOff = settings;
    strengthOff._caveStrength = 0.0;
    strengthOff._caveStyle = iVoxelTerrainCaveStyle::Cheese;
    strengthOff._caveThreshold = -0.5;

    auto styleNone = settings;
    styleNone._caveStrength = 0.9;
    styleNone._caveStyle = iVoxelTerrainCaveStyle::None;

    iVoxelTerrainGenerator a;
    iVoxelTerrainGenerator b;
    iVoxelTerrainGenerator c;
    a.setSettings(settings);
    b.setSettings(strengthOff);
    c.setSettings(styleNone);

    for (int32 i = 0; i < 24; ++i)
    {
        const float64 x = i * 11.0;
        const float64 z = i * 7.0;
        const auto col = a.sampleColumn(x, z, 1.0);
        for (int32 j = 0; j < 40; ++j)
        {
            const float64 y = col._height - j * 2.0;
            const float64 sd = col._height - y;
            IAUX_EXPECT_EQUAL(a.sampleSignedDensity(x, y, z, col), sd);
            IAUX_EXPECT_EQUAL(b.sampleSignedDensity(x, y, z, col), sd);
            IAUX_EXPECT_EQUAL(c.sampleSignedDensity(x, y, z, col), sd);
        }
    }
}

IAUX_TEST(VoxelTerrainGeneratorTests, CheeseCavesThresholdAndDepthBand)
{
    auto settings = iVoxelTerrainGenerator::getPresetSettings(iVoxelTerrainPreset::Mountains);
    settings._sculptOnlyCells = false;
    settings._overhangStrength = 0.0;
    settings._notchDepth = 0.0;
    settings._caveStrength = 0.8;
    settings._caveStyle = iVoxelTerrainCaveStyle::Cheese;
    settings._caveMinDepth = 4.0;
    settings._caveMaxDepth = 60.0;
    settings._caveMinHeightOffset = -1000.0;

    auto hollowFraction = [](const iVoxelTerrainGeneratorSettings &s, float64 depthFrom, float64 depthTo)
    {
        iVoxelTerrainGenerator g;
        g.setSettings(s);
        int32 hollow = 0;
        int32 total = 0;
        for (int32 ix = 0; ix < 40; ++ix)
        {
            for (int32 iz = 0; iz < 40; ++iz)
            {
                const float64 x = ix * 6.0;
                const float64 z = iz * 6.0;
                const auto col = g.sampleColumn(x, z, 1.0);
                for (float64 d = depthFrom; d < depthTo; d += 2.0)
                {
                    const float64 sd = g.sampleSignedDensity(x, col._height - d, z, col);
                    if (sd < 0.0)
                    {
                        hollow++;
                    }
                    total++;
                }
            }
        }
        return static_cast<float64>(hollow) / static_cast<float64>(total);
    };

    auto low = settings;
    low._caveThreshold = -0.5;
    auto mid = settings;
    mid._caveThreshold = 0.0;
    auto high = settings;
    high._caveThreshold = 1.0;

    const float64 fractionLow = hollowFraction(low, 8.0, 56.0);
    const float64 fractionMid = hollowFraction(mid, 8.0, 56.0);
    const float64 fractionHigh = hollowFraction(high, 8.0, 56.0);
    IAUX_EXPECT_TRUE(fractionLow > fractionMid);
    IAUX_EXPECT_TRUE(fractionMid > fractionHigh);
    IAUX_EXPECT_NEAR(fractionHigh, 0.0, 1e-12);

    IAUX_EXPECT_NEAR(hollowFraction(low, 64.0, 90.0), 0.0, 1e-12);
    IAUX_EXPECT_NEAR(hollowFraction(low, 0.5, 3.0), 0.0, 1e-12);
}

IAUX_TEST(VoxelTerrainGeneratorTests, CaveSurfaceOpeningsOffKeepsSurfaceIntact)
{
    auto settings = iVoxelTerrainGenerator::getPresetSettings(iVoxelTerrainPreset::CavernousCliffs);
    settings._verticalWarp = 0.0;
    settings._overhangStrength = 0.0;
    settings._notchDepth = 0.0;
    settings._caveMinDepth = -2.0;

    auto countSurfaceAir = [](const iVoxelTerrainGeneratorSettings &s)
    {
        iVoxelTerrainGenerator g;
        g.setSettings(s);
        int32 air = 0;
        for (int32 ix = 0; ix < 60; ++ix)
        {
            for (int32 iz = 0; iz < 60; ++iz)
            {
                const float64 x = ix * 9.0;
                const float64 z = iz * 9.0;
                const auto col = g.sampleColumn(x, z, 1.0);
                if (g.sampleSignedDensity(x, col._height - 0.5, z, col) < 0.0)
                {
                    air++;
                }
            }
        }
        return air;
    };

    auto closed = settings;
    closed._caveEntranceStrength = 0.0;
    auto open = settings;
    open._caveEntranceStrength = 1.0;

    IAUX_EXPECT_EQUAL(countSurfaceAir(closed), 0);
    IAUX_EXPECT_TRUE(countSurfaceAir(open) > 0);
}

IAUX_TEST(VoxelTerrainGeneratorTests, VolcanicConeBaseHasNoCliff)
{
    const auto settings = iVoxelTerrainGenerator::getPresetSettings(iVoxelTerrainPreset::VolcanicIslands);
    float64 best = -1e300;
    float64 bx = 0.0;
    float64 bz = 0.0;
    for (float64 z = -3000.0; z <= 3000.0; z += 20.0)
    {
        for (float64 x = -3000.0; x <= 3000.0; x += 20.0)
        {
            const float64 h = iVoxelTerrainGenerator::sampleColumnHeight(x, z, settings);
            if (h > best)
            {
                best = h;
                bx = x;
                bz = z;
            }
        }
    }

    float64 maxStep = 0.0;
    float64 previous = iVoxelTerrainGenerator::sampleColumnHeight(bx, bz, settings);
    for (float64 d = 1.0; d <= 700.0; d += 1.0)
    {
        const float64 h = iVoxelTerrainGenerator::sampleColumnHeight(bx + d, bz, settings);
        maxStep = std::max(maxStep, std::abs(h - previous));
        previous = h;
    }
    IAUX_EXPECT_TRUE(maxStep < 4.0);
}

IAUX_TEST(VoxelTerrainGeneratorTests, KarstColumnsStaySteep)
{
    auto settings = iVoxelTerrainGenerator::getPresetSettings(iVoxelTerrainPreset::KarstIslands);
    settings._cellWallSteepness = 6.0;
    float64 best = -1e300;
    float64 bx = 0.0;
    float64 bz = 0.0;
    for (float64 z = -3000.0; z <= 3000.0; z += 20.0)
    {
        for (float64 x = -3000.0; x <= 3000.0; x += 20.0)
        {
            const float64 h = iVoxelTerrainGenerator::sampleColumnHeight(x, z, settings);
            if (h > best)
            {
                best = h;
                bx = x;
                bz = z;
            }
        }
    }

    float64 maxStep = 0.0;
    float64 previous = iVoxelTerrainGenerator::sampleColumnHeight(bx, bz, settings);
    for (float64 d = 1.0; d <= 400.0; d += 1.0)
    {
        const float64 h = iVoxelTerrainGenerator::sampleColumnHeight(bx + d, bz, settings);
        maxStep = std::max(maxStep, std::abs(h - previous));
        previous = h;
    }

    IAUX_EXPECT_TRUE(maxStep > 8.0);
}

IAUX_TEST(VoxelTerrainGeneratorTests, RidgedMountainsDetailFalloffLimitsLod0Roughness)
{
    const auto settings = iVoxelTerrainGenerator::getPresetSettings(iVoxelTerrainPreset::Mountains);
    IAUX_EXPECT_TRUE(settings._detailFalloff > 0.0);

    auto roughness = [](const iVoxelTerrainGeneratorSettings &s)
    {
        float64 sum = 0.0;
        int32 count = 0;
        for (float64 z = -400.0; z <= 400.0; z += 8.0)
        {
            for (float64 x = -400.0; x <= 400.0; x += 1.0)
            {
                const float64 a = iVoxelTerrainGenerator::sampleColumnHeight(x - 1.0, z, s);
                const float64 b = iVoxelTerrainGenerator::sampleColumnHeight(x, z, s);
                const float64 c = iVoxelTerrainGenerator::sampleColumnHeight(x + 1.0, z, s);
                sum += std::abs(a - 2.0 * b + c);
                count++;
            }
        }
        return sum / std::max(1, count);
    };

    auto plain = settings;
    plain._detailFalloff = 0.0;
    plain._detailMaxAmplitude = 0.0;
    plain._ridgeFeedbackLimit = 0.0;

    const float64 tuned = roughness(settings);
    const float64 before = roughness(plain);
    IAUX_EXPECT_TRUE(tuned < before * 0.75);
}

IAUX_TEST(VoxelTerrainGeneratorTests, AllPresetsAreDeterministicAndHaveSolidAndAir)
{
    const std::vector<iVoxelTerrainPreset> presets = iVoxelTerrainGenerator::getPresets();
    IAUX_EXPECT_TRUE(presets.size() >= 13);
    IAUX_EXPECT_TRUE(presets.front() == iVoxelTerrainPreset::RollingHills);

    for (const iVoxelTerrainPreset preset : presets)
    {
        iVoxelTerrainGenerator first;
        iVoxelTerrainGenerator second;
        first.applyPreset(preset);
        second.applyPreset(preset);
        IAUX_EXPECT_FALSE(iVoxelTerrainGenerator::getPresetName(preset).isEmpty());
        IAUX_EXPECT_TRUE(iVoxelTerrainGenerator::getPresetName(preset) != "Custom");

        bool solid = false;
        bool air = false;
        bool deterministic = true;
        for (int64 by = -2; by <= 4; ++by)
        {
            for (int64 bx = -1; bx <= 1; ++bx)
            {
                const auto a = generateBlock(bindGenerator(first), by, 0, 32);
                const auto b = generateBlock(bindGenerator(second), by, 0, 32);
                deterministic = deterministic && a == b;
                for (const uint8 density : a)
                {
                    solid = solid || density >= 128;
                    air = air || density < 128;
                }
            }
        }
        IAUX_EXPECT_TRUE(deterministic);
        IAUX_EXPECT_TRUE(solid);
        IAUX_EXPECT_TRUE(air);
    }
}

IAUX_TEST(VoxelTerrainGeneratorTests, CavePresetsHaveInteriorAirBelowSurface)
{
    const iVoxelTerrainPreset cavePresets[] = {
        iVoxelTerrainPreset::KarstIslands,
        iVoxelTerrainPreset::CavernousCliffs,
        iVoxelTerrainPreset::SwissCheeseHighlands};

    for (const iVoxelTerrainPreset preset : cavePresets)
    {
        const auto settings = iVoxelTerrainGenerator::getPresetSettings(preset);
        IAUX_EXPECT_TRUE(settings._caveStrength > 0.0);
        IAUX_EXPECT_TRUE(settings._caveStyle != iVoxelTerrainCaveStyle::None);

        size_t interiorAir = 0;
        for (float64 z = -600.0; z <= 600.0; z += 6.0)
        {
            for (float64 x = -600.0; x <= 600.0; x += 6.0)
            {
                const iVoxelTerrainColumnSample column = iVoxelTerrainGenerator::sampleColumn(x, z, 1.0, settings);
                if (column._height < settings._seaLevel + 4.0)
                {
                    continue;
                }
                for (float64 y = settings._seaLevel - 4.0; y < column._height - 6.0; y += 2.0)
                {
                    if (iVoxelTerrainGenerator::sampleSignedDensity(x, y, z, column, settings) < 0.0)
                    {
                        interiorAir++;
                    }
                }
            }
        }
        iaString info("cave preset ");
        info += iVoxelTerrainGenerator::getPresetName(preset);
        info += " interior air samples ";
        info += iaString(std::to_string(interiorAir).c_str());
        con_info(info);
        IAUX_EXPECT_TRUE(interiorAir > 20);
    }
}

IAUX_TEST(VoxelTerrainGeneratorTests, RollingHillsWithCavesHaveInteriorAirBelowSurface)
{
    auto settings = iVoxelTerrainGenerator::getPresetSettings(iVoxelTerrainPreset::RollingHills);
    settings._caveStrength = 0.8;
    settings._caveStyle = iVoxelTerrainCaveStyle::Spaghetti;
    settings._caveScale = 0.02;
    settings._caveWidth = 0.24;
    settings._sculptOnlyCells = true;
    IAUX_EXPECT_TRUE(settings._cellProfile == iVoxelTerrainCellProfile::None);

    size_t interiorAir = 0;
    for (float64 z = -400.0; z <= 400.0; z += 4.0)
    {
        for (float64 x = -400.0; x <= 400.0; x += 4.0)
        {
            const iVoxelTerrainColumnSample column = iVoxelTerrainGenerator::sampleColumn(x, z, 1.0, settings);
            for (float64 y = column._height - 60.0; y < column._height - 6.0; y += 2.0)
            {
                if (iVoxelTerrainGenerator::sampleSignedDensity(x, y, z, column, settings) < 0.0)
                {
                    interiorAir++;
                }
            }
        }
    }
    IAUX_EXPECT_TRUE(interiorAir > 20);

    iVoxelTerrainGenerator generator;
    generator.setSettings(settings);
    size_t blockAir = 0;
    for (int64 by = -2; by <= 1; ++by)
    {
        const auto densities = generateBlock(bindGenerator(generator), by, 0, 32);
        for (const uint8 density : densities)
        {
            if (density < 128)
            {
                blockAir++;
            }
        }
    }
    IAUX_EXPECT_TRUE(blockAir > 0);
}

IAUX_TEST(VoxelTerrainGeneratorTests, NegativeBlockCoordinatesMatchWorldDensity)
{
    iVoxelTerrainGenerator generator;
    generator.applyPreset(iVoxelTerrainPreset::CavernousCliffs);
    const auto settings = generator.getSettings();

    const iaVector3I blocks[] = {iaVector3I(-1, 0, -1), iaVector3I(-3, -1, 2), iaVector3I(0, 0, -2)};
    for (const iaVector3I &block : blocks)
    {
        for (const uint32 lod : {0u, 1u})
        {
            auto data = std::make_shared<iVoxelData>();
            auto info = createBlockInfo(data, 0, lod, 32);
            info->_positionInLOD = block;
            generator.generate(info.get());

            const int64 lodFactor = int64(1) << lod;
            size_t mismatches = 0;
            size_t checked = 0;
            for (int64 z = 0; z < data->getDepth(); z += 3)
            {
                for (int64 x = 0; x < data->getWidth(); x += 3)
                {
                    const float64 worldX = static_cast<float64>((block._x * 32 + x) * lodFactor);
                    const float64 worldZ = static_cast<float64>((block._z * 32 + z) * lodFactor);
                    const iVoxelTerrainColumnSample column = iVoxelTerrainGenerator::sampleColumn(worldX, worldZ, static_cast<float64>(lodFactor), settings);
                    for (int64 y = 0; y < data->getHeight(); y += 3)
                    {
                        const float64 worldY = static_cast<float64>((block._y * 32 + y) * lodFactor);
                        const float64 sd = iVoxelTerrainGenerator::sampleSignedDensity(worldX, worldY, worldZ, column, settings);
                        const uint8 expected = iVoxelTerrainGenerator::signedDensityToVoxel(sd, static_cast<float64>(lodFactor));
                        if (data->getVoxelDensity(iaVector3I(x, y, z)) != expected)
                        {
                            mismatches++;
                        }
                        checked++;
                    }
                }
            }
            IAUX_EXPECT_TRUE(checked > 0);
            IAUX_EXPECT_EQUAL(mismatches, size_t(0));
        }
    }
}

IAUX_TEST(VoxelTerrainGeneratorTests, AdjacentBlocksShareBoundaryDensitiesAcrossOrigin)
{
    iVoxelTerrainGenerator generator;
    generator.applyPreset(iVoxelTerrainPreset::Mountains);

    auto generateAt = [&](const iaVector3I &position)
    {
        auto data = std::make_shared<iVoxelData>();
        auto info = createBlockInfo(data, 0, 0, 34);
        info->_positionInLOD = position;
        generator.generate(info.get());
        return data;
    };

    auto negative = generateAt(iaVector3I(-1, 0, 0));
    auto zero = generateAt(iaVector3I(0, 0, 0));
    size_t mismatches = 0;
    for (int64 y = 0; y < 32; ++y)
    {
        for (int64 z = 0; z < 32; ++z)
        {
            if (negative->getVoxelDensity(iaVector3I(32, y, z)) != zero->getVoxelDensity(iaVector3I(0, y, z)))
            {
                mismatches++;
            }
        }
    }
    IAUX_EXPECT_EQUAL(mismatches, size_t(0));

    auto negativeZ = generateAt(iaVector3I(0, 0, -1));
    mismatches = 0;
    for (int64 y = 0; y < 32; ++y)
    {
        for (int64 x = 0; x < 32; ++x)
        {
            if (negativeZ->getVoxelDensity(iaVector3I(x, y, 32)) != zero->getVoxelDensity(iaVector3I(x, y, 0)))
            {
                mismatches++;
            }
        }
    }
    IAUX_EXPECT_EQUAL(mismatches, size_t(0));
}
