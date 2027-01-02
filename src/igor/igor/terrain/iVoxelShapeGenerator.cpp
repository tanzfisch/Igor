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

#include <igor/terrain/iVoxelShapeGenerator.h>

#include <igor/generation/iContouringCubes.h>
#include <igor/generation/iNoise.h>
#include <igor/terrain/data/iVoxelBlock.h>
#include <igor/terrain/tasks/iTaskGenerateVoxels.h>

#include <algorithm>
#include <cmath>

namespace igor
{

    namespace
    {
        constexpr float64 SHAPE_PI = 3.14159265358979323846;

        /*! clamps settings through the terrain generator
         */
        iVoxelTerrainGeneratorSettings clampShapeSettings(const iVoxelTerrainGeneratorSettings &settings)
        {
            iVoxelTerrainGenerator generator;
            generator.setSettings(settings);
            return generator.getSettings();
        }

        /*! samples a terrain column with a thread local generator so the seeded Perlin noise is reused between samples
         */
        iVoxelTerrainColumnSample sampleColumnCached(float64 x, float64 z, const iVoxelTerrainGeneratorSettings &s)
        {
            thread_local iVoxelTerrainGenerator generator;
            thread_local bool initialized = false;
            if (!initialized || !iVoxelTerrainGenerator::settingsEqual(generator.getSettings(), s))
            {
                generator.setSettings(s);
                initialized = true;
            }
            return generator.sampleColumn(x, z, 1.0);
        }

        /*! samples the terrain column height triplanarly along a direction, without seams
         */
        float64 sampleTriplanarHeight(const iaVector3d &position, const iaVector3d &normal, const iVoxelTerrainGeneratorSettings &s)
        {
            iaVector3d w(std::pow(std::abs(normal._x), 4.0), std::pow(std::abs(normal._y), 4.0), std::pow(std::abs(normal._z), 4.0));
            const float64 sum = w._x + w._y + w._z;
            if (sum > 1e-12)
            {
                w._x /= sum;
                w._y /= sum;
                w._z /= sum;
            }

            float64 height = 0.0;
            if (w._x > 1e-6)
            {
                height += w._x * sampleColumnCached(position._z, position._y, s)._height;
            }
            if (w._y > 1e-6)
            {
                height += w._y * sampleColumnCached(position._x, position._z, s)._height;
            }
            if (w._z > 1e-6)
            {
                height += w._z * sampleColumnCached(position._x, position._y, s)._height;
            }
            return height;
        }

        /*! terrain noise displacement in world units, centered around zero
         */
        float64 sampleDisplacement(const iaVector3d &position, const iaVector3d &normal, const iVoxelTerrainGeneratorSettings &s, float64 scale)
        {
            if (s._shapeDisplacement <= 0.0)
            {
                return 0.0;
            }
            const float64 reference = s._baseElevation + 0.5 * s._reliefAmplitude;
            return (sampleTriplanarHeight(position, normal, s) - reference) * s._shapeDisplacement * scale;
        }

        /*! crater depression of an asteroid surface, as a fraction of the shape radius
         */
        float64 sampleCraters(const iaVector3d &direction, const iVoxelTerrainGeneratorSettings &s)
        {
            if (s._craterStrength <= 0.0)
            {
                return 0.0;
            }

            const uint64 seed = static_cast<uint64>(s._seed) ^ 0xA24BAED4963EE407ULL;
            const float64 frequency = 2.5;
            const iaVector3d p = direction * frequency;
            const int64 bx = static_cast<int64>(std::floor(p._x));
            const int64 by = static_cast<int64>(std::floor(p._y));
            const int64 bz = static_cast<int64>(std::floor(p._z));

            float64 depression = 0.0;
            for (int64 dz = -1; dz <= 1; ++dz)
            {
                for (int64 dy = -1; dy <= 1; ++dy)
                {
                    for (int64 dx = -1; dx <= 1; ++dx)
                    {
                        const int64 cx = bx + dx;
                        const int64 cy = by + dy;
                        const int64 cz = bz + dz;
                        const uint64 h = iNoise::hash3D(cx, cy, cz, seed);
                        if (iNoise::hashToUnit(h) < 0.35)
                        {
                            continue;
                        }
                        const iaVector3d feature(static_cast<float64>(cx) + iNoise::hashToUnit(h ^ 0x9E3779B97F4A7C15ULL),
                                                 static_cast<float64>(cy) + iNoise::hashToUnit(h ^ 0xBF58476D1CE4E5B9ULL),
                                                 static_cast<float64>(cz) + iNoise::hashToUnit(h ^ 0x94D049BB133111EBULL));
                        const iaVector3d d = feature - p;
                        const float64 distance = d.length();
                        const float64 radius = 0.25 + 0.35 * iNoise::hashToUnit(h ^ 0x2545F4914F6CDD1DULL);
                        if (distance >= radius)
                        {
                            continue;
                        }
                        const float64 t = distance / radius;
                        const float64 bowl = (1.0 - t * t) * (1.0 - t * t);
                        const float64 rim = std::exp(-((t - 1.0) * (t - 1.0)) / 0.02) * 0.15;
                        depression = std::max(depression, bowl * (0.5 + 0.5 * iNoise::hashToUnit(h ^ 0x517CC1B727220A95ULL)));
                        depression -= rim;
                    }
                }
            }
            return depression * s._craterStrength;
        }

        /*! applies the terrain generator's 3D overhang and cave sculpting to a shape density

        The sculpting is evaluated by the terrain generator at a column height chosen so that its
        heightfield density equals the shape density. Vertical warp and waterline notches are
        heightfield specific and disabled, and the cave height limits relative to sea level are opened.
         */
        float64 sculptShape(const iaVector3d &worldPosition, float64 sd, const iVoxelTerrainGeneratorSettings &s)
        {
            if (s._overhangStrength <= 0.001 && !(s._caveStrength > 0.001 && s._caveStyle != iVoxelTerrainCaveStyle::None))
            {
                return sd;
            }

            iVoxelTerrainGeneratorSettings sculpt = s;
            sculpt._verticalWarp = 0.0;
            sculpt._notchDepth = 0.0;
            sculpt._sculptOnlyCells = false;
            sculpt._caveMinHeightOffset = -1.0e12;
            sculpt._caveMaxHeightOffset = 0.0;

            iVoxelTerrainColumnSample column;
            column._height = worldPosition._y + sd;
            column._cellWallMask = 1.0;
            return iVoxelTerrainGenerator::sampleSignedDensity(worldPosition._x, worldPosition._y, worldPosition._z, column, sculpt);
        }

        float64 samplePlanet(const iaVector3d &worldPosition, const iVoxelTerrainGeneratorSettings &s)
        {
            const iaVector3d p = worldPosition - s._shapeCenter;
            const float64 r = p.length();
            const iaVector3d normal = r > 1e-9 ? p * (1.0 / r) : iaVector3d(0.0, 1.0, 0.0);
            const iaVector3d surfacePosition = s._shapeCenter + normal * s._shapeRadius;
            const float64 displacement = sampleDisplacement(surfacePosition, normal, s, 1.0);
            return sculptShape(worldPosition, s._shapeRadius + displacement - r, s);
        }

        float64 sampleAsteroid(const iaVector3d &worldPosition, const iVoxelTerrainGeneratorSettings &s)
        {
            const iaVector3d radii(s._shapeRadius * s._shapeRadii._x, s._shapeRadius * s._shapeRadii._y, s._shapeRadius * s._shapeRadii._z);
            const iaVector3d p = worldPosition - s._shapeCenter;
            const iaVector3d q(p._x / radii._x, p._y / radii._y, p._z / radii._z);
            const float64 e = q.length();
            const float64 minRadius = std::min(radii._x, std::min(radii._y, radii._z));

            const iaVector3d normal = p.length() > 1e-9 ? p * (1.0 / p.length()) : iaVector3d(0.0, 1.0, 0.0);
            const iaVector3d surfacePosition = s._shapeCenter + iaVector3d(normal._x * radii._x, normal._y * radii._y, normal._z * radii._z);

            const float64 jagged = sampleDisplacement(surfacePosition, normal, s, 1.0);
            iVoxelTerrainGeneratorSettings detail = s;
            detail._frequency = s._frequency * 4.0;
            const float64 detailNoise = sampleDisplacement(surfacePosition, normal, detail, 0.25);
            const float64 craters = sampleCraters(normal, s) * s._shapeRadius;

            const float64 sd = (1.0 - e) * minRadius + jagged + detailNoise - craters;
            return sculptShape(worldPosition, sd, s);
        }

        float64 sampleFloatingIslands(const iaVector3d &worldPosition, const iVoxelTerrainGeneratorSettings &s)
        {
            const uint64 seed = static_cast<uint64>(s._seed) ^ 0xD1B54A32D192ED03ULL;
            float64 best = -1.0e12;

            for (int64 i = 0; i < s._islandCount; ++i)
            {
                const uint64 h = iNoise::hash3D(i, 17, 31, seed);
                iaVector3d center = s._shapeCenter;
                if (s._islandCount > 1)
                {
                    const float64 angle = 2.0 * SHAPE_PI * (static_cast<float64>(i) + 0.35 * iNoise::hashToUnit(h)) / static_cast<float64>(s._islandCount);
                    const float64 distance = s._islandSpacing * (0.75 + 0.5 * iNoise::hashToUnit(h ^ 0x9E3779B97F4A7C15ULL));
                    center._x += std::cos(angle) * distance;
                    center._z += std::sin(angle) * distance;
                }
                center._y += s._islandBandCenter + (iNoise::hashToUnit(h ^ 0xBF58476D1CE4E5B9ULL) - 0.5) * s._islandBandHeight;

                const float64 radius = s._islandRadius * (0.8 + 0.4 * iNoise::hashToUnit(h ^ 0x94D049BB133111EBULL));
                const float64 dx = worldPosition._x - center._x;
                const float64 dz = worldPosition._z - center._z;
                const float64 horizontal = std::sqrt(dx * dx + dz * dz);
                if (horizontal > radius * 1.5)
                {
                    best = std::max(best, radius - horizontal);
                    continue;
                }

                const float64 outline = iNoise::gradient2D(dx / radius * 1.3 + static_cast<float64>(i) * 7.1, dz / radius * 1.3, seed)._value;
                const float64 localRadius = radius * (1.0 + 0.18 * outline);

                const float64 topNoise = sampleDisplacement(iaVector3d(worldPosition._x, 0.0, worldPosition._z), iaVector3d(0.0, 1.0, 0.0), s, 0.5);
                const float64 top = center._y + 0.25 * s._islandThickness + topNoise * (0.3 + 0.7 * s._ridgeWeight);

                const float64 normalized = std::min(1.0, horizontal / std::max(localRadius, 1e-6));
                const float64 taper = std::pow(std::max(0.0, 1.0 - normalized * normalized), 0.8);
                const float64 undersideNoise = iNoise::fbm3D(worldPosition._x * 0.03, worldPosition._y * 0.03, worldPosition._z * 0.03, 2, seed ^ 0x2545F4914F6CDD1DULL);
                const float64 bottom = top - s._islandThickness * taper * (1.0 + 0.2 * undersideNoise);

                const float64 layer = std::sin((worldPosition._y - top) / std::max(1.0, s._islandThickness) * 9.0 + static_cast<float64>(i));
                const float64 layeredRadius = localRadius * (1.0 + 0.08 * layer * taper);

                const float64 sd = std::min(layeredRadius - horizontal, std::min(top - worldPosition._y, worldPosition._y - bottom));
                best = std::max(best, sd);
            }

            return sculptShape(worldPosition, best, s);
        }
    }

    void iVoxelShapeGenerator::setSettings(const iVoxelTerrainGeneratorSettings &settings)
    {
        _settings = clampShapeSettings(settings);
    }

    const iVoxelTerrainGeneratorSettings &iVoxelShapeGenerator::getSettings() const
    {
        return _settings;
    }

    float64 iVoxelShapeGenerator::sampleDensity(const iaVector3d &worldPosition) const
    {
        return sampleDensity(worldPosition, _settings);
    }

    float64 iVoxelShapeGenerator::sampleDensity(const iaVector3d &worldPosition,
                                                const iVoxelTerrainGeneratorSettings &settings)
    {
        switch (settings._shapeType)
        {
        case iVoxelShapeType::Planet:
            return samplePlanet(worldPosition, settings);
        case iVoxelShapeType::Asteroid:
            return sampleAsteroid(worldPosition, settings);
        case iVoxelShapeType::FloatingIslands:
            return sampleFloatingIslands(worldPosition, settings);
        case iVoxelShapeType::HeightField:
        default:
        {
            const iVoxelTerrainColumnSample column = sampleColumnCached(worldPosition._x, worldPosition._z, settings);
            return iVoxelTerrainGenerator::sampleSignedDensity(worldPosition._x, worldPosition._y, worldPosition._z, column, settings);
        }
        }
    }

    float64 iVoxelShapeGenerator::getMaxExtent() const
    {
        return getMaxExtent(_settings);
    }

    float64 iVoxelShapeGenerator::getMaxExtent(const iVoxelTerrainGeneratorSettings &settings)
    {
        const float64 displacement = settings._reliefAmplitude * settings._shapeDisplacement + settings._overhangStrength;
        switch (settings._shapeType)
        {
        case iVoxelShapeType::Planet:
            return settings._shapeRadius + displacement + 1.0;
        case iVoxelShapeType::Asteroid:
        {
            const float64 maxAxis = std::max(settings._shapeRadii._x, std::max(settings._shapeRadii._y, settings._shapeRadii._z));
            return settings._shapeRadius * maxAxis + displacement + 0.25 * settings._shapeDisplacement * settings._reliefAmplitude + 1.0;
        }
        case iVoxelShapeType::FloatingIslands:
        {
            const float64 ring = settings._islandCount > 1 ? settings._islandSpacing * 1.25 : 0.0;
            return ring + settings._islandRadius * 1.2 * 1.5 + std::abs(settings._islandBandCenter) + 0.5 * settings._islandBandHeight + settings._islandThickness * 1.5 + displacement + 1.0;
        }
        case iVoxelShapeType::HeightField:
        default:
            return 0.0;
        }
    }

    std::shared_ptr<iVoxelData> iVoxelShapeGenerator::generateVoxelData(const iaVector3d &minCorner,
                                                                       const iaVector3I &size,
                                                                       float64 voxelSize) const
    {
        const int64 overlap = iVoxelBlock::VOXEL_BLOCK_OVERLAP;
        if (size._x < 1 || size._z < 1 || size._y < 1 || size._y + overlap > 255)
        {
            con_err("invalid bounded voxel size");
            return nullptr;
        }

        auto data = std::make_shared<iVoxelData>();
        data->initData(size._x + overlap, size._y + overlap, size._z + overlap);
        data->setClearValue(0);
        data->clear();

        for (int64 x = 0; x < data->getWidth(); ++x)
        {
            for (int64 z = 0; z < data->getDepth(); ++z)
            {
                for (int64 y = 0; y < data->getHeight(); ++y)
                {
                    const iaVector3d position(minCorner._x + static_cast<float64>(x) * voxelSize,
                                              minCorner._y + static_cast<float64>(y) * voxelSize,
                                              minCorner._z + static_cast<float64>(z) * voxelSize);
                    const uint8 density = iVoxelTerrainGenerator::signedDensityToVoxel(sampleDensity(position), voxelSize);
                    if (density > 0)
                    {
                        data->setVoxelDensity(iaVector3I(x, y, z), density);
                    }
                }
            }
        }
        return data;
    }

    iMeshPtr iVoxelShapeGenerator::generateMesh(const iaVector3d &minCorner,
                                               const iaVector3I &size,
                                               float64 voxelSize) const
    {
        std::shared_ptr<iVoxelData> data = generateVoxelData(minCorner, size, voxelSize);
        if (data == nullptr)
        {
            return nullptr;
        }
        iContouringCubes contouringCubes;
        contouringCubes.setVoxelData(data.get());
        contouringCubes.setIsoLevel(0.5);
        iMeshPtr mesh = contouringCubes.compile(iaVector3I(), iaVector3I(data->getWidth(), data->getHeight(), data->getDepth()));
        if (mesh == nullptr)
        {
            return mesh;
        }

        return mesh;
    }

    void iVoxelShapeGenerator::generateBlock(iVoxelBlockInfo *voxelBlockInfo,
                                             const iVoxelTerrainGeneratorSettings &settings)
    {
        iVoxelData *voxelData = voxelBlockInfo->_voxelData;
        voxelData->initData(voxelBlockInfo->_size, voxelBlockInfo->_size, voxelBlockInfo->_size);
        voxelData->setClearValue(0);
        voxelData->clear();

        const int64 lodFactor = static_cast<int64>(1) << voxelBlockInfo->_lod;
        const float64 voxelStep = static_cast<float64>(lodFactor);
        const iaVector3I offset = voxelBlockInfo->_positionInLOD * (iVoxelBlock::VOXEL_BLOCK_SIZE * lodFactor);
        const iaVector3f &lodOffset = voxelBlockInfo->_lodOffset;

        bool hasSolid = false;
        bool hasAir = false;

        for (int64 x = 0; x < voxelData->getWidth(); ++x)
        {
            const float64 worldX = static_cast<float64>(x * lodFactor + offset._x + lodOffset._x);
            for (int64 z = 0; z < voxelData->getDepth(); ++z)
            {
                const float64 worldZ = static_cast<float64>(z * lodFactor + offset._z + lodOffset._z);
                for (int64 y = 0; y < voxelData->getHeight(); ++y)
                {
                    const float64 worldY = static_cast<float64>(y * lodFactor + offset._y + lodOffset._y);
                    const float64 sd = sampleDensity(iaVector3d(worldX, worldY, worldZ), settings);
                    const uint8 density = iVoxelTerrainGenerator::signedDensityToVoxel(sd, voxelStep);
                    if (density > 0)
                    {
                        voxelData->setVoxelDensity(iaVector3I(x, y, z), density);
                        hasSolid = true;
                    }
                    else
                    {
                        hasAir = true;
                    }
                }
            }
        }

        voxelBlockInfo->_transition = hasSolid && hasAir;
    }

} // namespace igor
