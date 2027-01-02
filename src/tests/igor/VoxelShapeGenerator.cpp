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

#include <iaux/test/iaTest.h>

#include <igor/entities/components/iVoxelTerrainComponent.h>
#include <igor/entities/iEntitySystemModule.h>
#include <igor/resources/prefab/iPrefab.h>
#include <igor/resources/config/iConfig.h>
#include <igor/resources/prefab/loader/iPrefabIO.h>
#include <igor/resources/iResourceManager.h>
#include <igor/terrain/data/iVoxelData.h>
#include <igor/terrain/iVoxelShapeGenerator.h>
#include <igor/terrain/iVoxelTerrainGenerator.h>
#include <igor/terrain/tasks/iTaskGenerateVoxels.h>
#include <igor/system/iTimer.h>

#include <cmath>
#include <cstdio>

using namespace igor;
#include <fstream>
#include <memory>
#include <sstream>
#include <vector>

namespace
{
    uint64 hashHeightFieldBlocks()
    {
        uint64 hash = 1469598103934665603ULL;
        for (auto preset : iVoxelTerrainGenerator::getPresets())
        {
            iVoxelTerrainGenerator g;
            g.applyPreset(preset);
            for (uint32 lod = 0; lod < 3; ++lod)
            {
                for (int64 by = -2; by <= 4; ++by)
                {
                    for (int64 bx = -1; bx <= 1; ++bx)
                    {
                        auto data = std::make_shared<iVoxelData>();
                        iVoxelBlockInfo info;
                        info._positionInLOD = iaVector3I(bx, by, 1 - bx);
                        info._lod = lod;
                        info._size = 34;
                        info._voxelData = data.get();
                        g.generate(&info);
                        for (int64 x = 0; x < data->getWidth(); ++x)
                        {
                            for (int64 z = 0; z < data->getDepth(); ++z)
                            {
                                for (int64 y = 0; y < data->getHeight(); ++y)
                                {
                                    hash ^= data->getVoxelDensity(iaVector3I(x, y, z));
                                    hash *= 1099511628211ULL;
                                }
                            }
                        }
                        hash ^= info._transition ? 1 : 0;
                        hash *= 1099511628211ULL;
                    }
                }
            }
        }
        return hash;
    }

    float64 surfaceRadius(const iVoxelShapeGenerator &generator, const iaVector3d &direction, float64 maxRadius)
    {
        float64 inside = 0.0;
        float64 outside = maxRadius;
        for (int32 i = 0; i < 60; ++i)
        {
            const float64 mid = 0.5 * (inside + outside);
            if (generator.sampleDensity(direction * mid) > 0.0)
            {
                inside = mid;
            }
            else
            {
                outside = mid;
            }
        }
        return 0.5 * (inside + outside);
    }

    std::vector<iaVector3d> sphereDirections()
    {
        std::vector<iaVector3d> directions;
        for (int32 i = 0; i < 24; ++i)
        {
            const float64 a = static_cast<float64>(i) * 2.39996323;
            const float64 y = 1.0 - 2.0 * (static_cast<float64>(i) + 0.5) / 24.0;
            const float64 r = std::sqrt(std::max(0.0, 1.0 - y * y));
            directions.push_back(iaVector3d(r * std::cos(a), y, r * std::sin(a)));
        }
        return directions;
    }
}

IAUX_TEST(VoxelShapeGeneratorTests, DefaultShapeIsHeightField)
{
    iVoxelTerrainGeneratorSettings settings;
    IAUX_EXPECT_TRUE(settings._shapeType == iVoxelShapeType::HeightField);
}

IAUX_TEST(VoxelShapeGeneratorTests, HeightFieldMatchesPreviousDensity)
{
    IAUX_EXPECT_EQUAL(iVoxelTerrainGenerator::getPresets().size(), static_cast<size_t>(13));
    IAUX_EXPECT_EQUAL(hashHeightFieldBlocks(), 0x4561e7f2fab17b6eULL);

    iVoxelTerrainGenerator generator;
    iVoxelShapeGenerator shape;
    shape.setSettings(generator.getSettings());
    for (int32 i = 0; i < 40; ++i)
    {
        const float64 x = -90.0 + 4.7 * i;
        const float64 z = 30.0 - 3.1 * i;
        const float64 y = -10.0 + 2.3 * i;
        const iVoxelTerrainColumnSample column = generator.sampleColumn(x, z, 1.0);
        IAUX_EXPECT_EQUAL(shape.sampleDensity(iaVector3d(x, y, z)), generator.sampleSignedDensity(x, y, z, column));
    }
}

IAUX_TEST(VoxelShapeGeneratorTests, PlanetIsSolidInsideAndEmptyOutside)
{
    iVoxelTerrainGeneratorSettings settings;
    settings._shapeType = iVoxelShapeType::Planet;
    settings._shapeRadius = 200.0;
    settings._shapeDisplacement = 0.0;
    settings._caveStrength = 0.0;
    iVoxelShapeGenerator generator;
    generator.setSettings(settings);

    IAUX_EXPECT_TRUE(generator.sampleDensity(iaVector3d(0.0, 0.0, 0.0)) > 0.0);
    IAUX_EXPECT_TRUE(generator.sampleDensity(iaVector3d(150.0, 0.0, 0.0)) > 0.0);
    IAUX_EXPECT_TRUE(generator.sampleDensity(iaVector3d(0.0, -190.0, 0.0)) > 0.0);
    IAUX_EXPECT_TRUE(generator.sampleDensity(iaVector3d(0.0, 260.0, 0.0)) < 0.0);
    IAUX_EXPECT_TRUE(generator.sampleDensity(iaVector3d(400.0, 300.0, -200.0)) < 0.0);

    for (const iaVector3d &direction : sphereDirections())
    {
        IAUX_EXPECT_NEAR(surfaceRadius(generator, direction, 1000.0), 200.0, 0.01);
    }

    settings._shapeCenter = iaVector3d(1000.0, 50.0, -300.0);
    generator.setSettings(settings);
    IAUX_EXPECT_TRUE(generator.sampleDensity(iaVector3d(1000.0, 50.0, -300.0)) > 0.0);
    IAUX_EXPECT_TRUE(generator.sampleDensity(iaVector3d(1000.0, 260.0, -300.0)) < 0.0);
    IAUX_EXPECT_TRUE(generator.sampleDensity(iaVector3d(0.0, 0.0, 0.0)) < 0.0);
}

IAUX_TEST(VoxelShapeGeneratorTests, PlanetSurfaceIsDisplacedByNoise)
{
    iVoxelTerrainGeneratorSettings settings;
    settings._shapeType = iVoxelShapeType::Planet;
    settings._shapeRadius = 200.0;
    settings._shapeDisplacement = 1.0;
    settings._noiseMode = iVoxelTerrainNoiseMode::Multifractal;
    settings._reliefAmplitude = 40.0;
    settings._caveStrength = 0.0;
    iVoxelShapeGenerator generator;
    generator.setSettings(settings);

    float64 minRadius = 1e9;
    float64 maxRadius = -1e9;
    for (const iaVector3d &direction : sphereDirections())
    {
        const float64 r = surfaceRadius(generator, direction, 1000.0);
        minRadius = std::min(minRadius, r);
        maxRadius = std::max(maxRadius, r);
        IAUX_EXPECT_TRUE(r > 200.0 - 60.0 && r < 200.0 + 60.0);
    }
    IAUX_EXPECT_TRUE(maxRadius - minRadius > 2.0);

    IAUX_EXPECT_TRUE(generator.sampleDensity(iaVector3d(0.0, 0.0, 0.0)) > 0.0);
    IAUX_EXPECT_TRUE(generator.sampleDensity(iaVector3d(0.0, 0.0, 400.0)) < 0.0);
}

IAUX_TEST(VoxelShapeGeneratorTests, AsteroidIsBoundedWithSurfaceVariation)
{
    iVoxelTerrainGeneratorSettings settings;
    settings._shapeType = iVoxelShapeType::Asteroid;
    settings._shapeRadius = 120.0;
    settings._shapeRadii = iaVector3d(1.0, 0.75, 1.2);
    iVoxelShapeGenerator generator;
    generator.setSettings(settings);

    IAUX_EXPECT_TRUE(generator.sampleDensity(iaVector3d(0.0, 0.0, 0.0)) > 0.0);

    const float64 extent = generator.getMaxExtent();
    IAUX_EXPECT_TRUE(extent > 120.0);
    for (const iaVector3d &direction : sphereDirections())
    {
        IAUX_EXPECT_TRUE(generator.sampleDensity(direction * (extent + 1.0)) < 0.0);
        IAUX_EXPECT_TRUE(generator.sampleDensity(direction * (extent * 3.0)) < 0.0);
    }

    float64 minRadius = 1e9;
    float64 maxRadius = -1e9;
    for (const iaVector3d &direction : sphereDirections())
    {
        const float64 r = surfaceRadius(generator, direction, extent * 2.0);
        minRadius = std::min(minRadius, r);
        maxRadius = std::max(maxRadius, r);
    }
    IAUX_EXPECT_TRUE(maxRadius - minRadius > 10.0);
}

IAUX_TEST(VoxelShapeGeneratorTests, FloatingIslandsHaveAirAboveAndBelow)
{
    iVoxelTerrainGeneratorSettings settings;
    settings._shapeType = iVoxelShapeType::FloatingIslands;
    settings._shapeCenter = iaVector3d(0.0, 0.0, 0.0);
    settings._islandRadius = 60.0;
    settings._islandThickness = 40.0;
    settings._islandCount = 1;
    settings._islandBandCenter = 100.0;
    settings._islandBandHeight = 0.0;
    settings._caveStrength = 0.0;
    iVoxelShapeGenerator generator;
    generator.setSettings(settings);

    bool foundSolid = false;
    for (float64 y = 0.0; y <= 200.0 && !foundSolid; y += 1.0)
    {
        foundSolid = generator.sampleDensity(iaVector3d(0.0, y, 0.0)) > 0.0;
    }
    IAUX_EXPECT_TRUE(foundSolid);

    IAUX_EXPECT_TRUE(generator.sampleDensity(iaVector3d(0.0, 100.0, 0.0)) > 0.0);
    IAUX_EXPECT_TRUE(generator.sampleDensity(iaVector3d(0.0, 400.0, 0.0)) < 0.0);
    IAUX_EXPECT_TRUE(generator.sampleDensity(iaVector3d(0.0, -200.0, 0.0)) < 0.0);
    IAUX_EXPECT_TRUE(generator.sampleDensity(iaVector3d(0.0, 0.0, 0.0)) < 0.0);
    IAUX_EXPECT_TRUE(generator.sampleDensity(iaVector3d(300.0, 100.0, 0.0)) < 0.0);

    bool airBelow = false;
    bool solid = false;
    bool airAbove = false;
    for (float64 y = -300.0; y <= 400.0; y += 1.0)
    {
        const bool inside = generator.sampleDensity(iaVector3d(5.0, y, -3.0)) > 0.0;
        if (!solid && !inside)
        {
            airBelow = true;
        }
        if (inside)
        {
            solid = true;
        }
        if (solid && !inside)
        {
            airAbove = true;
        }
    }
    IAUX_EXPECT_TRUE(airBelow && solid && airAbove);
}

IAUX_TEST(VoxelShapeGeneratorTests, BoundedVoxelDataAndMesh)
{
    iVoxelTerrainGeneratorSettings settings;
    settings._shapeType = iVoxelShapeType::Planet;
    settings._shapeRadius = 40.0;
    settings._shapeDisplacement = 0.1;
    iVoxelShapeGenerator generator;
    generator.setSettings(settings);

    std::shared_ptr<iVoxelData> data = generator.generateVoxelData(iaVector3d(-64.0, -64.0, -64.0), iaVector3I(64, 64, 64), 2.0);
    IAUX_EXPECT_TRUE(data != nullptr);
    if (data != nullptr)
    {
        IAUX_EXPECT_EQUAL(data->getWidth(), static_cast<int64>(66));
        IAUX_EXPECT_EQUAL(data->getVoxelDensity(iaVector3I(33, 33, 33)), static_cast<uint8>(255));
        IAUX_EXPECT_EQUAL(data->getVoxelDensity(iaVector3I(1, 1, 1)), static_cast<uint8>(0));
    }

    iMeshPtr mesh = generator.generateMesh(iaVector3d(-64.0, -64.0, -64.0), iaVector3I(64, 64, 64), 2.0);
    IAUX_EXPECT_TRUE(mesh != nullptr);
    if (mesh != nullptr)
    {
        IAUX_EXPECT_TRUE(mesh->getVertexCount() > 0);
    }

    settings._shapeType = iVoxelShapeType::HeightField;
    generator.setSettings(settings);
    std::shared_ptr<iVoxelData> heightField = generator.generateVoxelData(iaVector3d(0.0, -32.0, 0.0), iaVector3I(16, 64, 16), 1.0);
    IAUX_EXPECT_TRUE(heightField != nullptr);
    if (heightField != nullptr)
    {
        IAUX_EXPECT_EQUAL(heightField->getVoxelDensity(iaVector3I(2, 2, 2)), static_cast<uint8>(255));
    }
}

namespace
{
    struct PrefabEnvironment
    {
        bool _createdTimer = !iTimer::isInstantiated();
        bool _createdModule = !iEntitySystemModule::isInstantiated();
        bool _createdConfig = !iConfig::isInstantiated();
        bool _createdResourceManager = !iResourceManager::isInstantiated();

        PrefabEnvironment()
        {
            if (_createdTimer)
            {
                iTimer::createInstance();
            }
            if (_createdModule)
            {
                iEntitySystemModule::createInstance();
            }
            if (_createdConfig)
            {
                iConfig::createInstance();
            }
            if (_createdResourceManager)
            {
                iResourceManager::createInstance();
            }
        }
    };

    iVoxelTerrainComponent *loadTerrain(const char *path, iPrefabPtr &prefab, iEntityID &entityID)
    {
        prefab = iResourceManager::getInstance().createResource<iPrefab>();
        if (!iPrefabIO::read(path, prefab))
        {
            return nullptr;
        }
        iEntityScenePtr scene = iEntitySystemModule::getInstance().getScene(prefab->getSceneID());
        iEntityPtr entity = scene->getEntity(entityID);
        return entity != nullptr ? entity->getComponent<iVoxelTerrainComponent>() : nullptr;
    }
}

IAUX_TEST(VoxelShapeGeneratorTests, PrefabRoundTripAndOlderPrefabsDefaultToHeightField)
{
    PrefabEnvironment environment;

    iPrefabPtr srcPrefab = iResourceManager::getInstance().createResource<iPrefab>();
    iEntityScenePtr srcScene = iEntitySystemModule::getInstance().getScene(srcPrefab->getSceneID());
    iEntityPtr terrainEntity = srcScene->createEntity("terrain");
    auto srcTerrain = terrainEntity->addComponent(new iVoxelTerrainComponent());
    iVoxelTerrainGeneratorSettings settings = srcTerrain->getTerrainGenerator()->getSettings();
    settings._shapeType = iVoxelShapeType::FloatingIslands;
    settings._shapeCenter = iaVector3d(10.0, 20.0, 30.0);
    settings._shapeRadius = 321.0;
    settings._shapeRadii = iaVector3d(1.1, 0.7, 0.9);
    settings._shapeDisplacement = 0.6;
    settings._craterStrength = 0.4;
    settings._islandRadius = 75.0;
    settings._islandThickness = 33.0;
    settings._islandCount = 6;
    settings._islandSpacing = 210.0;
    settings._islandBandCenter = 140.0;
    settings._islandBandHeight = 60.0;
    srcTerrain->getTerrainGenerator()->setSettings(settings);
    const iEntityID entityID = terrainEntity->getID();

    const char *path = "/tmp/igor_test_voxel_shape_roundtrip.prefab";
    IAUX_EXPECT_TRUE(iPrefabIO::write(path, srcPrefab));
    iEntitySystemModule::getInstance().destroyScene(srcScene->getID());
    srcPrefab.reset();

    iPrefabPtr dstPrefab;
    iEntityID id = entityID;
    iVoxelTerrainComponent *dstTerrain = loadTerrain(path, dstPrefab, id);
    IAUX_EXPECT_TRUE(dstTerrain != nullptr);
    if (dstTerrain != nullptr)
    {
        const iVoxelTerrainGeneratorSettings &loaded = dstTerrain->getTerrainGenerator()->getSettings();
        IAUX_EXPECT_TRUE(loaded._shapeType == iVoxelShapeType::FloatingIslands);
        IAUX_EXPECT_NEAR(loaded._shapeCenter._x, 10.0, 1e-9);
        IAUX_EXPECT_NEAR(loaded._shapeCenter._y, 20.0, 1e-9);
        IAUX_EXPECT_NEAR(loaded._shapeCenter._z, 30.0, 1e-9);
        IAUX_EXPECT_NEAR(loaded._shapeRadius, 321.0, 1e-9);
        IAUX_EXPECT_NEAR(loaded._shapeRadii._y, 0.7, 1e-9);
        IAUX_EXPECT_NEAR(loaded._shapeDisplacement, 0.6, 1e-9);
        IAUX_EXPECT_NEAR(loaded._craterStrength, 0.4, 1e-9);
        IAUX_EXPECT_NEAR(loaded._islandRadius, 75.0, 1e-9);
        IAUX_EXPECT_NEAR(loaded._islandThickness, 33.0, 1e-9);
        IAUX_EXPECT_EQUAL(loaded._islandCount, static_cast<int64>(6));
        IAUX_EXPECT_NEAR(loaded._islandSpacing, 210.0, 1e-9);
        IAUX_EXPECT_NEAR(loaded._islandBandCenter, 140.0, 1e-9);
        IAUX_EXPECT_NEAR(loaded._islandBandHeight, 60.0, 1e-9);
    }
    if (dstPrefab != nullptr)
    {
        iEntitySystemModule::getInstance().destroyScene(dstPrefab->getSceneID());
        dstPrefab.reset();
    }

    std::ifstream in(path);
    std::stringstream buffer;
    buffer << in.rdbuf();
    in.close();
    std::string json = buffer.str();
    const size_t key = json.find("\"shapeType\"");
    IAUX_EXPECT_TRUE(key != std::string::npos);
    if (key != std::string::npos)
    {
        const size_t valueStart = json.find(':', key) + 1;
        const size_t valueEnd = json.find_first_of(",}", valueStart);
        json.replace(valueStart, valueEnd - valueStart, " \"planet\"");
        std::ofstream out(path);
        out << json;
    }

    iPrefabPtr planetPrefab;
    iVoxelTerrainComponent *planetTerrain = loadTerrain(path, planetPrefab, id);
    IAUX_EXPECT_TRUE(planetTerrain != nullptr);
    if (planetTerrain != nullptr)
    {
        IAUX_EXPECT_TRUE(planetTerrain->getTerrainGenerator()->getSettings()._shapeType == iVoxelShapeType::Planet);
    }
    if (planetPrefab != nullptr)
    {
        iEntitySystemModule::getInstance().destroyScene(planetPrefab->getSceneID());
        planetPrefab.reset();
    }

    std::ifstream in2(path);
    std::stringstream buffer2;
    buffer2 << in2.rdbuf();
    in2.close();
    json = buffer2.str();
    const size_t key2 = json.find("\"shapeType\"");
    if (key2 != std::string::npos)
    {
        size_t eraseStart = key2;
        size_t eraseEnd = json.find_first_of(",}", key2);
        if (json[eraseEnd] == ',')
        {
            eraseEnd++;
        }
        else if (eraseStart > 0 && json[eraseStart - 1] == ',')
        {
            eraseStart--;
        }
        json.erase(eraseStart, eraseEnd - eraseStart);
        std::ofstream out(path);
        out << json;
    }

    iPrefabPtr oldPrefab;
    iVoxelTerrainComponent *oldTerrain = loadTerrain(path, oldPrefab, id);
    IAUX_EXPECT_TRUE(oldTerrain != nullptr);
    if (oldTerrain != nullptr)
    {
        IAUX_EXPECT_TRUE(oldTerrain->getTerrainGenerator()->getSettings()._shapeType == iVoxelShapeType::HeightField);
    }
    if (oldPrefab != nullptr)
    {
        iEntitySystemModule::getInstance().destroyScene(oldPrefab->getSceneID());
        oldPrefab.reset();
    }
    std::remove(path);
}
