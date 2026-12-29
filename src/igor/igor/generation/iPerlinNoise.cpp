// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/generation/iPerlinNoise.h>

#include <stdlib.h>
#include <cmath>
#include <algorithm>

namespace igor
{

    iPerlinNoise::iPerlinNoise()
    {
        generateBase(1337);
    }

    void iPerlinNoise::generateBase(uint32 seed)
    {
        _rand.setSeed(seed);

        for (int64 i = 0; i < RANDOM_NUMBERS_COUNT; ++i)
        {
            p[i] = i;
        }

        for (int64 i = 0; i < 5000; ++i)
        {
            int64 src = _rand.getNext() % RANDOM_NUMBERS_COUNT;
            int64 dst = _rand.getNext() % RANDOM_NUMBERS_COUNT;

            int64 value = p[dst];
            p[dst] = p[src];
            p[src] = value;
        }

        for (int64 i = 0; i < RANDOM_NUMBERS_COUNT; ++i)
        {
            p[i + RANDOM_NUMBERS_COUNT] = p[i];
        }
    }

    float64 iPerlinNoise::getValue(const float64 pos, int64 octaves, float64 persistence)
    {
        float64 total = 0;
        float64 frequency = 1;
        float64 amplitude = 1;
        float64 maxValue = 0; // Used for normalizing result to 0.0 - 1.0

        for (int64 i = 0; i < octaves; i++)
        {
            float64 temp = pos;
            temp *= frequency;

            total += getValue(temp) * amplitude;

            maxValue += amplitude;

            amplitude *= persistence;
            frequency *= 2;
        }

        return total / maxValue;
    }

    float64 iPerlinNoise::getValue(const iaVector3d &pos, int64 octaves, float64 persistence)
    {
        float64 total = 0;
        float64 frequency = 1;
        float64 amplitude = 1;
        float64 maxValue = 0; // Used for normalizing result to 0.0 - 1.0

        for (int64 i = 0; i < octaves; i++)
        {
            iaVector3d temp = pos;
            temp *= frequency;

            total += getValue(temp) * amplitude;

            maxValue += amplitude;

            amplitude *= persistence;
            frequency *= 2;
        }

        return total / maxValue;
    }

    float64 iPerlinNoise::getValue(const iaVector2d &pos, int64 octaves, float64 persistence)
    {
        float64 total = 0;
        float64 frequency = 1;
        float64 amplitude = 1;
        float64 maxValue = 0; // Used for normalizing result to 0.0 - 1.0

        for (int64 i = 0; i < octaves; i++)
        {
            iaVector2d temp = pos;
            temp *= frequency;

            total += getValue(temp) * amplitude;

            maxValue += amplitude;

            amplitude *= persistence;
            frequency *= 2;
        }

        return total / maxValue;
    }

    float64 iPerlinNoise::getValue(const iaVector4d &pos, int64 octaves, float64 persistence)
    {
        float64 total = 0;
        float64 frequency = 1;
        float64 amplitude = 1;
        float64 maxValue = 0; // Used for normalizing result to 0.0 - 1.0

        for (int64 i = 0; i < octaves; i++)
        {
            iaVector4d temp = pos;
            temp._x *= frequency;
            temp._y *= frequency;
            temp._z *= frequency;
            temp._w *= frequency;

            total += getValue(temp) * amplitude;

            maxValue += amplitude;

            amplitude *= persistence;
            frequency *= 2;
        }

        return total / maxValue;
    }

    float64 iPerlinNoise::getValue(const float64 pos)
    {
        float64 x = pos;

        x = fmod(x, RANDOM_NUMBERS_COUNT);
        const float64 xFloor = std::floor(x);
        int64 xi = static_cast<int64>(xFloor) & 255;
        float64 xf = x - xFloor;
        float64 u = fade(xf);

        return lerp(p[xi], p[inc(xi)], u) / 255.0;
    }

    float64 iPerlinNoise::getValue(const iaVector3d &pos)
    {
        float64 intpart;
        float64 x = pos._x;
        float64 y = pos._y;
        float64 z = pos._z;

        x = fmod(x, RANDOM_NUMBERS_COUNT);
        y = fmod(y, RANDOM_NUMBERS_COUNT);
        z = fmod(z, RANDOM_NUMBERS_COUNT);

        // floor (not truncation) so negative coordinates land in the correct cell
        const float64 xFloor = std::floor(x);
        const float64 yFloor = std::floor(y);
        const float64 zFloor = std::floor(z);

        int64 xi = static_cast<int64>(xFloor) & 255; // Calculate the "unit cube" that the point asked will be located in
        int64 yi = static_cast<int64>(yFloor) & 255; // The left bound is ( |_x_|,|_y_|,|_z_| ) and the right bound is that
        int64 zi = static_cast<int64>(zFloor) & 255; // plus 1.  Next we calculate the location (from 0.0 to 1.0) in that cube.

        float64 xf = x - xFloor;
        float64 yf = y - yFloor;
        float64 zf = z - zFloor;

        float64 u = fade(xf);
        float64 v = fade(yf);
        float64 w = fade(zf);

        int64 aaa, aba, aab, abb, baa, bba, bab, bbb;
        aaa = p[p[p[xi] + yi] + zi];
        aba = p[p[p[xi] + inc(yi)] + zi];
        aab = p[p[p[xi] + yi] + inc(zi)];
        abb = p[p[p[xi] + inc(yi)] + inc(zi)];
        baa = p[p[p[inc(xi)] + yi] + zi];
        bba = p[p[p[inc(xi)] + inc(yi)] + zi];
        bab = p[p[p[inc(xi)] + yi] + inc(zi)];
        bbb = p[p[p[inc(xi)] + inc(yi)] + inc(zi)];

        // The gradient function calculates the dot product between a pseudorandom
        // gradient vector and the vector from the input coordinate to the 8
        // surrounding points in its unit cube.
        // This is all then lerped together as a sort of weighted average based on the faded (u,v,w)
        // values we made earlier.

        float64 x1, x2, y1, y2;
        x1 = lerp(grad(aaa, xf, yf, zf), grad(baa, xf - 1, yf, zf), u);
        x2 = lerp(grad(aba, xf, yf - 1, zf), grad(bba, xf - 1, yf - 1, zf), u);
        y1 = lerp(x1, x2, v);

        x1 = lerp(grad(aab, xf, yf, zf - 1), grad(bab, xf - 1, yf, zf - 1), u);
        x2 = lerp(grad(abb, xf, yf - 1, zf - 1), grad(bbb, xf - 1, yf - 1, zf - 1), u);
        y2 = lerp(x1, x2, v);

        return (lerp(y1, y2, w) + 1.0) / 2.0; // For convenience we bind the result to 0 - 1 (theoretical min/max before is [-1, 1])
    }

    float64 iPerlinNoise::getValue(const iaVector2d &pos)
    {
        const float64 x = fmod(pos._x, RANDOM_NUMBERS_COUNT);
        const float64 y = fmod(pos._y, RANDOM_NUMBERS_COUNT);

        const float64 xFloor = std::floor(x);
        const float64 yFloor = std::floor(y);

        const int64 xi = static_cast<int64>(xFloor) & 255;
        const int64 yi = static_cast<int64>(yFloor) & 255;

        const float64 xf = x - xFloor;
        const float64 yf = y - yFloor;

        const float64 u = fade(xf);
        const float64 v = fade(yf);

        const int64 aa = p[p[xi] + yi];
        const int64 ab = p[p[xi] + inc(yi)];
        const int64 ba = p[p[inc(xi)] + yi];
        const int64 bb = p[p[inc(xi)] + inc(yi)];

        const float64 x1 = lerp(grad(aa, xf, yf), grad(ba, xf - 1, yf), u);
        const float64 x2 = lerp(grad(ab, xf, yf - 1), grad(bb, xf - 1, yf - 1), u);

        // with these gradients the raw value stays within [-1, 1]
        const float64 value = std::clamp(lerp(x1, x2, v), -1.0, 1.0);

        return (value + 1.0) / 2.0;
    }

    float64 iPerlinNoise::getValue(const iaVector4d &pos)
    {
        const float64 x = fmod(pos._x, RANDOM_NUMBERS_COUNT);
        const float64 y = fmod(pos._y, RANDOM_NUMBERS_COUNT);
        const float64 z = fmod(pos._z, RANDOM_NUMBERS_COUNT);
        const float64 w = fmod(pos._w, RANDOM_NUMBERS_COUNT);

        const float64 xFloor = std::floor(x);
        const float64 yFloor = std::floor(y);
        const float64 zFloor = std::floor(z);
        const float64 wFloor = std::floor(w);

        const int64 xi[2] = {static_cast<int64>(xFloor) & 255, inc(static_cast<int64>(xFloor) & 255)};
        const int64 yi[2] = {static_cast<int64>(yFloor) & 255, inc(static_cast<int64>(yFloor) & 255)};
        const int64 zi[2] = {static_cast<int64>(zFloor) & 255, inc(static_cast<int64>(zFloor) & 255)};
        const int64 wi[2] = {static_cast<int64>(wFloor) & 255, inc(static_cast<int64>(wFloor) & 255)};

        const float64 xf = x - xFloor;
        const float64 yf = y - yFloor;
        const float64 zf = z - zFloor;
        const float64 wf = w - wFloor;

        const float64 u = fade(xf);
        const float64 v = fade(yf);
        const float64 s = fade(zf);
        const float64 t = fade(wf);

        // gradient contributions of the 16 corners of the unit hypercube, index bits are x, y, z, w
        float64 corners[16];
        for (int64 i = 0; i < 16; ++i)
        {
            const int64 cx = i & 1;
            const int64 cy = (i >> 1) & 1;
            const int64 cz = (i >> 2) & 1;
            const int64 cw = (i >> 3) & 1;

            const int64 hash = p[p[p[p[xi[cx]] + yi[cy]] + zi[cz]] + wi[cw]];
            corners[i] = grad(hash, xf - cx, yf - cy, zf - cz, wf - cw);
        }

        // interpolate along x, then y, then z, then w
        float64 alongX[8];
        for (int64 i = 0; i < 8; ++i)
        {
            alongX[i] = lerp(corners[i * 2], corners[i * 2 + 1], u);
        }

        float64 alongY[4];
        for (int64 i = 0; i < 4; ++i)
        {
            alongY[i] = lerp(alongX[i * 2], alongX[i * 2 + 1], v);
        }

        const float64 alongZ0 = lerp(alongY[0], alongY[1], s);
        const float64 alongZ1 = lerp(alongY[2], alongY[3], s);

        // the raw 4d value can slightly exceed [-1, 1] (about 1.16 measured), so scale it down
        // to roughly match the spread of the 2d and 3d variants and clamp to be safe
        static const float64 SCALE_4D = 0.86;
        const float64 value = std::clamp(lerp(alongZ0, alongZ1, t) * SCALE_4D, -1.0, 1.0);

        return (value + 1.0) / 2.0;
    }

} // namespace igor
