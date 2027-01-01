#include <iaux/test/iaTest.h>

#include <igor/entities/components/iVoxelTerrainComponent.h>
#include <igor/terrain/iVoxelTerrainGenerator.h>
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
