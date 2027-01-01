// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/terrain/iVoxelTerrainPreview.h>

#include <igor/terrain/data/iVoxelBlock.h>

#include <algorithm>
#include <cmath>

namespace igor
{
    namespace
    {
        struct PreviewColor
        {
            float64 _r = 0.0;
            float64 _g = 0.0;
            float64 _b = 0.0;
        };

        struct PreviewVertex
        {
            float64 _x = 0.0;
            float64 _y = 0.0;
        };

        inline float64 clamp01(float64 v)
        {
            return v < 0.0 ? 0.0 : (v > 1.0 ? 1.0 : v);
        }

        inline PreviewColor mixColor(const PreviewColor &a, const PreviewColor &b, float64 t)
        {
            const float64 u = clamp01(t);
            return {a._r + (b._r - a._r) * u, a._g + (b._g - a._g) * u, a._b + (b._b - a._b) * u};
        }

        PreviewColor terrainColor(float64 height, float64 seaLevel, float64 landRange)
        {
            const PreviewColor deepWaterBed = {0.10, 0.20, 0.32};
            const PreviewColor shallowBed = {0.62, 0.66, 0.50};
            const PreviewColor sand = {0.82, 0.76, 0.55};
            const PreviewColor grass = {0.30, 0.55, 0.24};
            const PreviewColor rock = {0.48, 0.43, 0.38};
            const PreviewColor snow = {0.92, 0.92, 0.94};

            const float64 above = height - seaLevel;
            if (above < 0.0)
            {
                return mixColor(shallowBed, deepWaterBed, clamp01(-above / 40.0));
            }

            const float64 t = clamp01(above / std::max(landRange, 1.0));
            if (t < 0.06)
            {
                return mixColor(sand, grass, t / 0.06);
            }
            if (t < 0.55)
            {
                return mixColor(grass, rock, (t - 0.06) / 0.49);
            }
            return mixColor(rock, snow, (t - 0.55) / 0.45);
        }

        struct PreviewCanvas
        {
            uint32 _width = 0;
            uint32 _height = 0;
            std::vector<uint8> _rgba;
            std::vector<float64> _surface;
            std::vector<uint8> _covered;

            void put(int32 x, int32 y, const PreviewColor &color, float64 surfaceHeight)
            {
                if (x < 0 || y < 0 || x >= static_cast<int32>(_width) || y >= static_cast<int32>(_height))
                {
                    return;
                }

                const size_t index = static_cast<size_t>(y) * _width + static_cast<size_t>(x);
                const size_t p = index * 4;
                _rgba[p + 0] = static_cast<uint8>(std::lround(clamp01(color._r) * 255.0));
                _rgba[p + 1] = static_cast<uint8>(std::lround(clamp01(color._g) * 255.0));
                _rgba[p + 2] = static_cast<uint8>(std::lround(clamp01(color._b) * 255.0));
                _rgba[p + 3] = 255;
                _surface[index] = surfaceHeight;
                _covered[index] = 1;
            }

            void fillTriangle(const PreviewVertex &a, const PreviewVertex &b, const PreviewVertex &c, const PreviewColor &color, float64 surfaceHeight)
            {
                const int32 minX = std::max(0, static_cast<int32>(std::floor(std::min({a._x, b._x, c._x}))));
                const int32 maxX = std::min(static_cast<int32>(_width) - 1, static_cast<int32>(std::ceil(std::max({a._x, b._x, c._x}))));
                const int32 minY = std::max(0, static_cast<int32>(std::floor(std::min({a._y, b._y, c._y}))));
                const int32 maxY = std::min(static_cast<int32>(_height) - 1, static_cast<int32>(std::ceil(std::max({a._y, b._y, c._y}))));

                const float64 area = (b._x - a._x) * (c._y - a._y) - (b._y - a._y) * (c._x - a._x);
                if (std::abs(area) < 1e-9)
                {
                    return;
                }

                for (int32 y = minY; y <= maxY; ++y)
                {
                    for (int32 x = minX; x <= maxX; ++x)
                    {
                        const float64 px = x + 0.5;
                        const float64 py = y + 0.5;
                        const float64 w0 = ((b._x - px) * (c._y - py) - (b._y - py) * (c._x - px)) / area;
                        const float64 w1 = ((c._x - px) * (a._y - py) - (c._y - py) * (a._x - px)) / area;
                        const float64 w2 = 1.0 - w0 - w1;
                        if (w0 >= -1e-6 && w1 >= -1e-6 && w2 >= -1e-6)
                        {
                            put(x, y, color, surfaceHeight);
                        }
                    }
                }
            }

            void fillQuad(const PreviewVertex &a, const PreviewVertex &b, const PreviewVertex &c, const PreviewVertex &d, const PreviewColor &color, float64 surfaceHeight)
            {
                fillTriangle(a, b, c, color, surfaceHeight);
                fillTriangle(a, c, d, color, surfaceHeight);
            }
        };

        bool previewUsesDensity(const iVoxelTerrainGeneratorSettings &s, iVoxelTerrainPreviewMode mode)
        {
            if (mode == iVoxelTerrainPreviewMode::Heightfield)
            {
                return false;
            }
            if (mode == iVoxelTerrainPreviewMode::Density3D)
            {
                return true;
            }
            const bool caves = s._caveStrength > 0.001 && s._caveStyle != iVoxelTerrainCaveStyle::None;
            return s._overhangStrength > 0.001 || s._notchDepth > 0.001 || caves || s._verticalWarp > 0.001;
        }

        iVoxelTerrainColumnSample lerpColumn(const iVoxelTerrainColumnSample &a, const iVoxelTerrainColumnSample &b, float64 t)
        {
            iVoxelTerrainColumnSample r;
            r._height = a._height + (b._height - a._height) * t;
            r._gradX = a._gradX + (b._gradX - a._gradX) * t;
            r._gradZ = a._gradZ + (b._gradZ - a._gradZ) * t;
            r._invSlope = a._invSlope + (b._invSlope - a._invSlope) * t;
            r._cellWallMask = a._cellWallMask + (b._cellWallMask - a._cellWallMask) * t;
            r._erosionMask = a._erosionMask + (b._erosionMask - a._erosionMask) * t;
            r._channelBankMask = a._channelBankMask + (b._channelBankMask - a._channelBankMask) * t;
            return r;
        }

        float64 windowSize(float64 extent)
        {
            const float64 maxSize = static_cast<float64>(iVoxelTerrainPreview::MAX_BLOCKS * iVoxelBlock::VOXEL_BLOCK_SIZE);
            if (extent > 0.0 && extent < maxSize)
            {
                return extent;
            }
            return maxSize;
        }
    }

    iVoxelTerrainPreviewImage iVoxelTerrainPreview::render(const iVoxelTerrainGeneratorSettings &generatorSettings,
                                                           const iVoxelTerrainPreviewSettings &previewSettings)
    {
        if (previewUsesDensity(generatorSettings, previewSettings._mode) &&
            generatorSettings._verticalWarp > 0.001 &&
            (previewSettings._width > 128 || previewSettings._height > 128))
        {
            iVoxelTerrainPreviewSettings small = previewSettings;
            const float64 factor = 128.0 / static_cast<float64>(std::max(previewSettings._width, previewSettings._height));
            small._width = std::max<uint32>(16, static_cast<uint32>(std::lround(previewSettings._width * factor)));
            small._height = std::max<uint32>(16, static_cast<uint32>(std::lround(previewSettings._height * factor)));
            const iVoxelTerrainPreviewImage low = render(generatorSettings, small);
            iVoxelTerrainPreviewImage image;
            image._width = std::max<uint32>(16, previewSettings._width);
            image._height = std::max<uint32>(16, previewSettings._height);
            image._rgba.resize(static_cast<size_t>(image._width) * image._height * 4);
            for (uint32 y = 0; y < image._height; ++y)
            {
                const uint32 sy = std::min(low._height - 1, static_cast<uint32>(static_cast<uint64>(y) * low._height / image._height));
                for (uint32 x = 0; x < image._width; ++x)
                {
                    const uint32 sx = std::min(low._width - 1, static_cast<uint32>(static_cast<uint64>(x) * low._width / image._width));
                    const size_t dst = (static_cast<size_t>(y) * image._width + x) * 4;
                    const size_t src = (static_cast<size_t>(sy) * low._width + sx) * 4;
                    for (int32 c = 0; c < 4; ++c)
                    {
                        image._rgba[dst + c] = low._rgba[src + c];
                    }
                }
            }
            return image;
        }

        iVoxelTerrainPreviewImage image;
        image._width = std::max<uint32>(16, previewSettings._width);
        image._height = std::max<uint32>(16, previewSettings._height);
        image._rgba.assign(static_cast<size_t>(image._width) * image._height * 4, 0);

        iVoxelTerrainGenerator sampler;
        sampler.setSettings(generatorSettings);

        const float64 spacing = std::max(0.25, previewSettings._sampleSpacing);
        const float64 sizeX = windowSize(previewSettings._extentX);
        const float64 sizeZ = windowSize(previewSettings._extentZ);
        const int32 cellsX = std::max(1, static_cast<int32>(std::lround(sizeX / spacing)));
        const int32 cellsZ = std::max(1, static_cast<int32>(std::lround(sizeZ / spacing)));
        const int32 countX = cellsX + 1;
        const int32 countZ = cellsZ + 1;
        float64 centerX = previewSettings._centerX;
        float64 centerZ = previewSettings._centerZ;
        if (previewSettings._centerOnHighGround)
        {
            const float64 searchRadius = 4096.0;
            const float64 searchStep = 64.0;
            float64 bestHeight = sampler.sampleColumn(centerX, centerZ)._height;
            for (float64 z = previewSettings._centerZ - searchRadius; z <= previewSettings._centerZ + searchRadius; z += searchStep)
            {
                for (float64 x = previewSettings._centerX - searchRadius; x <= previewSettings._centerX + searchRadius; x += searchStep)
                {
                    const float64 h = sampler.sampleColumn(x, z)._height;
                    if (h > bestHeight + 1e-9)
                    {
                        bestHeight = h;
                        centerX = x;
                        centerZ = z;
                    }
                }
            }
        }

        const float64 originX = centerX - 0.5 * cellsX * spacing;
        const float64 originZ = centerZ - 0.5 * cellsZ * spacing;

        std::vector<float64> heights(static_cast<size_t>(countX) * countZ);
        float64 minHeight = 1e300;
        float64 maxHeight = -1e300;
        for (int32 j = 0; j < countZ; ++j)
        {
            for (int32 i = 0; i < countX; ++i)
            {
                const float64 h = sampler.sampleColumn(originX + i * spacing, originZ + j * spacing)._height;
                heights[static_cast<size_t>(j) * countX + i] = h;
                minHeight = std::min(minHeight, h);
                maxHeight = std::max(maxHeight, h);
            }
        }

        auto heightAt = [&](int32 i, int32 j) -> float64
        {
            i = std::max(0, std::min(countX - 1, i));
            j = std::max(0, std::min(countZ - 1, j));
            return heights[static_cast<size_t>(j) * countX + i];
        };

        const float64 seaLevel = generatorSettings._seaLevel;
        const float64 base = std::min(minHeight, seaLevel) - 0.05 * std::max(1.0, maxHeight - minHeight);
        const float64 landRange = std::max(maxHeight - seaLevel, 1.0);

        // 2:1 isometric projection, vertical exaggeration fitted to the image
        const float64 footprintWidth = static_cast<float64>(cellsX + cellsZ);
        const float64 footprintHeight = 0.5 * static_cast<float64>(cellsX + cellsZ);
        const float64 margin = 4.0;
        const float64 tile = std::max(0.01, std::min((image._width - 2.0 * margin) / footprintWidth,
                                                     (image._height - 2.0 * margin) / (footprintHeight + 0.45 * footprintHeight)));
        const float64 heightRange = std::max(1.0, std::max(maxHeight, seaLevel) - base);
        const float64 verticalScale = std::min(tile * 1.5, (0.40 * image._height) / heightRange);

        const float64 projectedWidth = footprintWidth * tile;
        const float64 projectedTop = -(std::max(maxHeight, seaLevel) - base) * verticalScale;
        const float64 projectedBottom = footprintHeight * tile;
        const float64 offsetX = 0.5 * image._width + 0.5 * static_cast<float64>(cellsZ - cellsX) * tile;
        const float64 offsetY = 0.5 * image._height - 0.5 * (projectedTop + projectedBottom);

        auto project = [&](int32 i, int32 j, float64 h) -> PreviewVertex
        {
            return {offsetX + (i - j) * tile, offsetY + (i + j) * 0.5 * tile - (h - base) * verticalScale};
        };

        PreviewCanvas canvas;
        canvas._width = image._width;
        canvas._height = image._height;
        canvas._rgba = image._rgba;
        canvas._surface.assign(static_cast<size_t>(image._width) * image._height, 0.0);
        canvas._covered.assign(static_cast<size_t>(image._width) * image._height, 0);

        const float64 lightLength = std::sqrt(0.45 * 0.45 + 0.8 * 0.8 + 0.4 * 0.4);
        const float64 lightX = -0.45 / lightLength;
        const float64 lightY = 0.8 / lightLength;
        const float64 lightZ = -0.4 / lightLength;


        const bool densityMode = previewUsesDensity(generatorSettings, previewSettings._mode);
        if (densityMode)
        {
            std::vector<iVoxelTerrainColumnSample> columns(static_cast<size_t>(countX) * countZ);
            for (int32 j = 0; j < countZ; ++j)
            {
                for (int32 i = 0; i < countX; ++i)
                {
                    columns[static_cast<size_t>(j) * countX + i] = sampler.sampleColumn(originX + i * spacing, originZ + j * spacing);
                }
            }

            auto columnAt = [&](float64 gi, float64 gj) -> iVoxelTerrainColumnSample
            {
                gi = std::max(0.0, std::min(static_cast<float64>(cellsX), gi));
                gj = std::max(0.0, std::min(static_cast<float64>(cellsZ), gj));
                const int32 i0 = std::min(cellsX - 1, static_cast<int32>(std::floor(gi)));
                const int32 j0 = std::min(cellsZ - 1, static_cast<int32>(std::floor(gj)));
                const float64 tx = gi - i0;
                const float64 tz = gj - j0;
                const iVoxelTerrainColumnSample c00 = columns[static_cast<size_t>(j0) * countX + i0];
                const iVoxelTerrainColumnSample c10 = columns[static_cast<size_t>(j0) * countX + i0 + 1];
                const iVoxelTerrainColumnSample c01 = columns[static_cast<size_t>(j0 + 1) * countX + i0];
                const iVoxelTerrainColumnSample c11 = columns[static_cast<size_t>(j0 + 1) * countX + i0 + 1];
                return lerpColumn(lerpColumn(c00, c10, tx), lerpColumn(c01, c11, tx), tz);
            };

            const float64 sculptMargin = std::abs(generatorSettings._overhangStrength) + std::abs(generatorSettings._verticalWarp) + 8.0;
            const float64 top = maxHeight + sculptMargin;
            const float64 dhPerB = (0.5 * tile) / std::max(1e-6, verticalScale);

            auto densityAt = [&](float64 gi, float64 gj, float64 h) -> float64
            {
                const iVoxelTerrainColumnSample column = columnAt(gi, gj);
                return sampler.sampleSignedDensity(originX + gi * spacing, h, originZ + gj * spacing, column);
            };

            for (int32 py = 0; py < static_cast<int32>(image._height); ++py)
            {
                for (int32 px = 0; px < static_cast<int32>(image._width); ++px)
                {
                    const float64 sx = px + 0.5;
                    const float64 sy = py + 0.5;
                    const float64 a = (sx - offsetX) / tile;
                    const float64 bAtBase = (sy - offsetY) / (0.5 * tile);
                    // h = base + (b - bAtBase) * dhPerB, so the ray keeps a constant screen position
                    float64 bMax = std::min(2.0 * cellsX - a, 2.0 * cellsZ + a);
                    float64 bMin = std::max(-a, a);
                    const float64 bTop = bAtBase + (top - base) / std::max(1e-6, dhPerB);
                    const float64 bBottom = bAtBase + (base - base) / std::max(1e-6, dhPerB);
                    bMax = std::min(bMax, bTop);
                    bMin = std::max(bMin, bBottom);
                    if (bMax <= bMin)
                    {
                        continue;
                    }

                    const float64 step = 0.45;
                    float64 b = bMax;
                    float64 prevB = b;
                    bool hit = false;
                    float64 hitB = b;
                    while (b >= bMin)
                    {
                        const float64 h = base + (b - bAtBase) * dhPerB;
                        const float64 gi = 0.5 * (a + b);
                        const float64 gj = 0.5 * (b - a);
                        const iVoxelTerrainColumnSample column = columnAt(gi, gj);
                        if (h > column._height + sculptMargin)
                        {
                            prevB = b;
                            b -= step * 2.0;
                            continue;
                        }
                        const float64 density = sampler.sampleSignedDensity(originX + gi * spacing, h, originZ + gj * spacing, column);
                        if (density >= 0.0)
                        {
                            hit = true;
                            hitB = b;
                            break;
                        }
                        prevB = b;
                        b -= step;
                    }

                    if (!hit)
                    {
                        continue;
                    }

                    float64 lo = hitB;
                    float64 hi = prevB;
                    for (int32 k = 0; k < 5; ++k)
                    {
                        const float64 mid = 0.5 * (lo + hi);
                        const float64 h = base + (mid - bAtBase) * dhPerB;
                        const float64 gi = 0.5 * (a + mid);
                        const float64 gj = 0.5 * (mid - a);
                        if (densityAt(gi, gj, h) >= 0.0)
                        {
                            lo = mid;
                        }
                        else
                        {
                            hi = mid;
                        }
                    }
                    hitB = lo;
                    const float64 h = base + (hitB - bAtBase) * dhPerB;
                    const float64 gi = 0.5 * (a + hitB);
                    const float64 gj = 0.5 * (hitB - a);
                    const float64 e = 0.6;
                    const float64 dx = densityAt(gi + e / spacing, gj, h) - densityAt(gi - e / spacing, gj, h);
                    const float64 dy = densityAt(gi, gj, h + e) - densityAt(gi, gj, h - e);
                    const float64 dz = densityAt(gi, gj + e / spacing, h) - densityAt(gi, gj - e / spacing, h);
                    // density grows into the solid, so the outward normal points against the gradient
                    float64 nx = -dx;
                    float64 ny = -dy;
                    float64 nz = -dz;
                    const float64 nlen = std::sqrt(nx * nx + ny * ny + nz * nz);
                    if (nlen > 1e-9)
                    {
                        nx /= nlen;
                        ny /= nlen;
                        nz /= nlen;
                    }
                    else
                    {
                        ny = 1.0;
                    }
                    const float64 lambert = clamp01(nx * lightX + ny * lightY + nz * lightZ);
                    float64 shade = 0.40 + 0.60 * lambert;
                    const bool onSide = gi > cellsX - 0.35 || gj > cellsZ - 0.35;
                    if (onSide && h < columnAt(gi, gj)._height - 0.5)
                    {
                        shade *= 0.55;
                    }
                    PreviewColor color = terrainColor(h, seaLevel, landRange);
                    color._r *= shade;
                    color._g *= shade;
                    color._b *= shade;
                    canvas.put(px, py, color, h);
                }
            }
        }
        else
        {
        for (int32 sum = 0; sum <= cellsX + cellsZ - 2; ++sum)
        {
            for (int32 i = 0; i < cellsX; ++i)
            {
                const int32 j = sum - i;
                if (j < 0 || j >= cellsZ)
                {
                    continue;
                }

                const float64 h00 = heightAt(i, j);
                const float64 h10 = heightAt(i + 1, j);
                const float64 h01 = heightAt(i, j + 1);
                const float64 h11 = heightAt(i + 1, j + 1);
                const float64 cellHeight = 0.25 * (h00 + h10 + h01 + h11);

                const float64 dhdx = ((h10 - h00) + (h11 - h01)) / (2.0 * spacing);
                const float64 dhdz = ((h01 - h00) + (h11 - h10)) / (2.0 * spacing);
                const float64 normalLength = std::sqrt(dhdx * dhdx + 1.0 + dhdz * dhdz);
                const float64 lambert = clamp01((-dhdx * lightX + lightY - dhdz * lightZ) / normalLength);
                const float64 shade = 0.40 + 0.60 * lambert;

                PreviewColor top = terrainColor(cellHeight, seaLevel, landRange);
                top._r *= shade;
                top._g *= shade;
                top._b *= shade;

                const PreviewVertex p00 = project(i, j, h00);
                const PreviewVertex p10 = project(i + 1, j, h10);
                const PreviewVertex p11 = project(i + 1, j + 1, h11);
                const PreviewVertex p01 = project(i, j + 1, h01);

                PreviewColor side = top;
                side._r *= 0.55;
                side._g *= 0.55;
                side._b *= 0.55;
                const PreviewVertex b10 = project(i + 1, j, base);
                const PreviewVertex b11 = project(i + 1, j + 1, base);
                const PreviewVertex b01 = project(i, j + 1, base);
                canvas.fillQuad(p10, p11, b11, b10, side, std::min(h10, h11));
                canvas.fillQuad(p01, p11, b11, b01, side, std::min(h01, h11));

                canvas.fillQuad(p00, p10, p11, p01, top, cellHeight);
            }
        }

        }

        if (!previewSettings._showWater)
        {
            image._rgba = canvas._rgba;
            return image;
        }

        const PreviewColor water = {0.12, 0.38, 0.72};
        const float64 waterBlend = 0.55;
        for (size_t index = 0; index < canvas._covered.size(); ++index)
        {
            if (canvas._covered[index] == 0 || canvas._surface[index] >= seaLevel)
            {
                continue;
            }

            const size_t p = index * 4;
            const float64 depth = clamp01((seaLevel - canvas._surface[index]) / 30.0);
            const float64 blend = waterBlend + 0.25 * depth;
            canvas._rgba[p + 0] = static_cast<uint8>(std::lround(canvas._rgba[p + 0] * (1.0 - blend) + water._r * 255.0 * blend));
            canvas._rgba[p + 1] = static_cast<uint8>(std::lround(canvas._rgba[p + 1] * (1.0 - blend) + water._g * 255.0 * blend));
            canvas._rgba[p + 2] = static_cast<uint8>(std::lround(canvas._rgba[p + 2] * (1.0 - blend) + water._b * 255.0 * blend));
        }

        image._rgba = canvas._rgba;
        return image;
    }

} // namespace igor
