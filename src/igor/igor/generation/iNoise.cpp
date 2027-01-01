// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/generation/iNoise.h>

#include <cmath>

namespace igor
{
    namespace
    {
        inline float64 lerpd(float64 a, float64 b, float64 t)
        {
            return a + (b - a) * t;
        }

        struct Grad2
        {
            float64 _x;
            float64 _z;
        };

        inline Grad2 grad2D(int64 ix, int64 iz, uint64 seed)
        {
            static constexpr float64 GRADS[16][2] = {
                {1.0000000, 0.0000000}, {0.9238795, 0.3826834},
                {0.7071068, 0.7071068}, {0.3826834, 0.9238795},
                {0.0000000, 1.0000000}, {-0.3826834, 0.9238795},
                {-0.7071068, 0.7071068}, {-0.9238795, 0.3826834},
                {-1.0000000, 0.0000000}, {-0.9238795, -0.3826834},
                {-0.7071068, -0.7071068}, {-0.3826834, -0.9238795},
                {0.0000000, -1.0000000}, {0.3826834, -0.9238795},
                {0.7071068, -0.7071068}, {0.9238795, -0.3826834}};
            const uint64 idx = iNoise::hash2D(ix, iz, seed) & 15ULL;
            return {GRADS[idx][0], GRADS[idx][1]};
        }

        inline float64 gradDot3D(uint64 h, float64 x, float64 y, float64 z)
        {
            switch (h & 15ULL)
            {
            case 0:
                return x + y;
            case 1:
                return -x + y;
            case 2:
                return x - y;
            case 3:
                return -x - y;
            case 4:
                return x + z;
            case 5:
                return -x + z;
            case 6:
                return x - z;
            case 7:
                return -x - z;
            case 8:
                return y + z;
            case 9:
                return -y + z;
            case 10:
                return y - z;
            case 11:
                return -y - z;
            case 12:
                return y + x;
            case 13:
                return -y + z;
            case 14:
                return y - x;
            default:
                return -y - z;
            }
        }
    }

    uint64 iNoise::hash2D(int64 x, int64 z, uint64 seed)
    {
        uint64 h = static_cast<uint64>(x) * 0x9E3779B97F4A7C15ULL ^
                   static_cast<uint64>(z) * 0xBF58476D1CE4E5B9ULL ^
                   (seed * 0x94D049BB133111EBULL + 0x517CC1B727220A95ULL);
        h = (h ^ (h >> 30)) * 0xBF58476D1CE4E5B9ULL;
        h = (h ^ (h >> 27)) * 0x94D049BB133111EBULL;
        return h ^ (h >> 31);
    }

    uint64 iNoise::hash3D(int64 x, int64 y, int64 z, uint64 seed)
    {
        uint64 h = static_cast<uint64>(x) * 0x9E3779B97F4A7C15ULL ^
                   static_cast<uint64>(y) * 0xD6E8FEB86659FD93ULL ^
                   static_cast<uint64>(z) * 0xBF58476D1CE4E5B9ULL ^
                   (seed * 0x94D049BB133111EBULL + 0x517CC1B727220A95ULL);
        h = (h ^ (h >> 30)) * 0xBF58476D1CE4E5B9ULL;
        h = (h ^ (h >> 27)) * 0x94D049BB133111EBULL;
        return h ^ (h >> 31);
    }

    float64 iNoise::hashToUnit(uint64 hash)
    {
        return static_cast<float64>(hash >> 11) * (1.0 / 9007199254740992.0);
    }

    iNoiseSample2 iNoise::gradient2D(float64 x, float64 z, uint64 seed)
    {
        const float64 fx = std::floor(x);
        const float64 fz = std::floor(z);
        const int64 ix = static_cast<int64>(fx);
        const int64 iz = static_cast<int64>(fz);

        const float64 tx = x - fx;
        const float64 tz = z - fz;

        const float64 u = tx * tx * tx * (tx * (tx * 6.0 - 15.0) + 10.0);
        const float64 v = tz * tz * tz * (tz * (tz * 6.0 - 15.0) + 10.0);
        const float64 du = 30.0 * tx * tx * (tx - 1.0) * (tx - 1.0);
        const float64 dv = 30.0 * tz * tz * (tz - 1.0) * (tz - 1.0);

        const Grad2 g00 = grad2D(ix, iz, seed);
        const Grad2 g10 = grad2D(ix + 1, iz, seed);
        const Grad2 g01 = grad2D(ix, iz + 1, seed);
        const Grad2 g11 = grad2D(ix + 1, iz + 1, seed);

        const float64 n00 = g00._x * tx + g00._z * tz;
        const float64 n10 = g10._x * (tx - 1.0) + g10._z * tz;
        const float64 n01 = g01._x * tx + g01._z * (tz - 1.0);
        const float64 n11 = g11._x * (tx - 1.0) + g11._z * (tz - 1.0);

        const float64 k0 = n00;
        const float64 k1 = n10 - n00;
        const float64 k2 = n01 - n00;
        const float64 k3 = n00 - n10 - n01 + n11;

        const float64 val = k0 + k1 * u + k2 * v + k3 * u * v;
        const float64 gx = lerpd(lerpd(g00._x, g10._x, u), lerpd(g01._x, g11._x, u), v) + du * (k1 + k3 * v);
        const float64 gz = lerpd(lerpd(g00._z, g10._z, u), lerpd(g01._z, g11._z, u), v) + dv * (k2 + k3 * u);

        constexpr float64 SCALE = 1.4142135623730951;
        return {val * SCALE, gx * SCALE, gz * SCALE};
    }

    float64 iNoise::gradient3D(float64 x, float64 y, float64 z, uint64 seed)
    {
        const float64 fx = std::floor(x);
        const float64 fy = std::floor(y);
        const float64 fz = std::floor(z);
        const int64 ix = static_cast<int64>(fx);
        const int64 iy = static_cast<int64>(fy);
        const int64 iz = static_cast<int64>(fz);

        const float64 tx = x - fx;
        const float64 ty = y - fy;
        const float64 tz = z - fz;

        const float64 u = tx * tx * tx * (tx * (tx * 6.0 - 15.0) + 10.0);
        const float64 v = ty * ty * ty * (ty * (ty * 6.0 - 15.0) + 10.0);
        const float64 w = tz * tz * tz * (tz * (tz * 6.0 - 15.0) + 10.0);

        const float64 n000 = gradDot3D(hash3D(ix, iy, iz, seed), tx, ty, tz);
        const float64 n100 = gradDot3D(hash3D(ix + 1, iy, iz, seed), tx - 1.0, ty, tz);
        const float64 n010 = gradDot3D(hash3D(ix, iy + 1, iz, seed), tx, ty - 1.0, tz);
        const float64 n110 = gradDot3D(hash3D(ix + 1, iy + 1, iz, seed), tx - 1.0, ty - 1.0, tz);
        const float64 n001 = gradDot3D(hash3D(ix, iy, iz + 1, seed), tx, ty, tz - 1.0);
        const float64 n101 = gradDot3D(hash3D(ix + 1, iy, iz + 1, seed), tx - 1.0, ty, tz - 1.0);
        const float64 n011 = gradDot3D(hash3D(ix, iy + 1, iz + 1, seed), tx, ty - 1.0, tz - 1.0);
        const float64 n111 = gradDot3D(hash3D(ix + 1, iy + 1, iz + 1, seed), tx - 1.0, ty - 1.0, tz - 1.0);

        const float64 x00 = lerpd(n000, n100, u);
        const float64 x10 = lerpd(n010, n110, u);
        const float64 x01 = lerpd(n001, n101, u);
        const float64 x11 = lerpd(n011, n111, u);

        return lerpd(lerpd(x00, x10, v), lerpd(x01, x11, v), w);
    }

    float64 iNoise::fbm3D(float64 x, float64 y, float64 z, int32 octaves, uint64 seed)
    {
        float64 sum = 0.0;
        float64 amp = 0.5;
        float64 norm = 0.0;

        for (int32 i = 0; i < octaves; ++i)
        {
            sum += amp * gradient3D(x, y, z, seed + static_cast<uint64>(i) * 1013ULL);
            norm += amp;
            x *= 2.03;
            y *= 2.03;
            z *= 2.03;
            amp *= 0.5;
        }

        return norm > 0.0 ? sum / norm : 0.0;
    }

    iWorleySample2 iNoise::worley2D(float64 x, float64 z, float64 jitter, uint64 seed)
    {
        const float64 fx = std::floor(x);
        const float64 fz = std::floor(z);
        const int64 ix = static_cast<int64>(fx);
        const int64 iz = static_cast<int64>(fz);

        iWorleySample2 res;
        float64 bestD2 = 1e9;
        float64 secondD2 = 1e9;

        for (int64 dz = -1; dz <= 1; ++dz)
        {
            for (int64 dx = -1; dx <= 1; ++dx)
            {
                const int64 cx = ix + dx;
                const int64 cz = iz + dz;
                const uint64 h1 = hash2D(cx, cz, seed);
                const uint64 h2 = hash2D(cx, cz, seed ^ 0xA5A5A5A55A5A5A5AULL);

                const float64 px = static_cast<float64>(cx) + 0.5 + (hashToUnit(h1) - 0.5) * jitter;
                const float64 pz = static_cast<float64>(cz) + 0.5 + (hashToUnit(h2) - 0.5) * jitter;

                const float64 rx = x - px;
                const float64 rz = z - pz;
                const float64 d2 = rx * rx + rz * rz;

                if (d2 < bestD2)
                {
                    secondD2 = bestD2;
                    bestD2 = d2;
                    res._dx = rx;
                    res._dz = rz;
                    res._cellHash = hashToUnit(hash2D(cx, cz, seed + 7919ULL));
                    res._cellHash2 = hashToUnit(hash2D(cx, cz, seed + 15485863ULL));
                    res._cellHash3 = hashToUnit(hash2D(cx, cz, seed + 32452843ULL));
                }
                else if (d2 < secondD2)
                {
                    secondD2 = d2;
                }
            }
        }

        res._f1 = std::sqrt(bestD2);
        res._f2 = std::sqrt(secondD2);
        return res;
    }

} // namespace igor
