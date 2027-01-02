// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/terrain/iVoxelTerrainGenerator.h>
#include <igor/terrain/iVoxelShapeGenerator.h>

#include <igor/generation/iNoise.h>
#include <igor/terrain/data/iVoxelBlock.h>

#include <algorithm>
#include <cmath>

namespace igor
{
    namespace
    {
        inline float64 clampd(float64 v, float64 lo, float64 hi)
        {
            return v < lo ? lo : (v > hi ? hi : v);
        }

        inline float64 lerpd(float64 a, float64 b, float64 t)
        {
            return a + (b - a) * t;
        }

        inline float64 smoothstep(float64 edge0, float64 edge1, float64 x)
        {
            const float64 denom = edge1 - edge0;
            if (std::abs(denom) < 1e-12)
            {
                return x < edge0 ? 0.0 : 1.0;
            }
            const float64 t = clampd((x - edge0) / denom, 0.0, 1.0);
            return t * t * (3.0 - 2.0 * t);
        }

        inline float64 smootherstep(float64 edge0, float64 edge1, float64 x)
        {
            const float64 denom = edge1 - edge0;
            if (std::abs(denom) < 1e-12)
            {
                return x < edge0 ? 0.0 : 1.0;
            }
            const float64 t = clampd((x - edge0) / denom, 0.0, 1.0);
            return t * t * t * (t * (t * 6.0 - 15.0) + 10.0);
        }

        inline bool hasCaves(const iVoxelTerrainGeneratorSettings &s)
        {
            return s._caveStrength > 0.001 && s._caveStyle != iVoxelTerrainCaveStyle::None;
        }

        inline bool has3DSculpting(const iVoxelTerrainGeneratorSettings &s)
        {
            return s._overhangStrength > 0.001 || s._notchDepth > 0.001 || hasCaves(s) || s._verticalWarp > 0.001;
        }

        float64 warpNoise(float64 x, float64 z, const iVoxelTerrainGeneratorSettings &s, uint64 seed)
        {
            if (s._warpOctaves <= 1 && s._warpType == iVoxelTerrainWarpType::Gradient)
            {
                return iNoise::gradient2D(x, z, seed)._value;
            }

            float64 sum = 0.0;
            float64 norm = 0.0;
            float64 amp = 1.0;
            float64 freq = 1.0;
            for (int64 i = 0; i < s._warpOctaves; ++i)
            {
                const float64 n = iNoise::gradient2D(x * freq, z * freq, seed + static_cast<uint64>(i) * 1013ULL)._value;
                float64 v = n;
                if (s._warpType == iVoxelTerrainWarpType::Ridged)
                {
                    v = (1.0 - std::abs(n)) * 2.0 - 1.0;
                }
                else if (s._warpType == iVoxelTerrainWarpType::Turbulent)
                {
                    v = std::abs(n) * 2.0 - 1.0;
                }
                sum += amp * v;
                norm += amp;
                amp *= s._warpPersistence;
                freq *= 2.0;
            }
            return norm > 0.0 ? sum / norm : 0.0;
        }

        // Swiss-style warped ridged multifractal with per-octave rotation and derivative damping
        iNoiseSample2 evalMultifractal(float64 x,
                                       float64 z,
                                       float64 sampleSpacing,
                                       const iVoxelTerrainGeneratorSettings &s,
                                       uint64 seed)
        {
            float64 px = x;
            float64 pz = z;

            const float64 wf = s._frequency * s._warpScale;
            if (s._domainWarp > 0.001)
            {
                px += warpNoise(x * wf, z * wf, s, seed + 101ULL) * s._domainWarp;
                pz += warpNoise(x * wf + 17.3, z * wf - 9.7, s, seed + 211ULL) * s._domainWarp;
            }

            if (s._warp2Amplitude > 0.001)
            {
                const float64 wf2 = wf * s._warp2Scale;
                const float64 qx = px;
                const float64 qz = pz;
                px += warpNoise(qx * wf2 + 5.2, qz * wf2 + 1.3, s, seed + 307ULL) * s._warp2Amplitude;
                pz += warpNoise(qx * wf2 - 8.9, qz * wf2 + 2.8, s, seed + 401ULL) * s._warp2Amplitude;
            }

            float64 sum = 0.0;
            float64 gx = 0.0;
            float64 gz = 0.0;
            float64 norm = 0.0;
            float64 amp = 1.0;
            float64 freq = s._frequency;

            float64 rx = px;
            float64 rz = pz;

            // Per-octave orthogonal rotation matrix [0.8, -0.6; 0.6, 0.8]
            constexpr float64 M00 = 0.8;
            constexpr float64 M01 = -0.6;
            constexpr float64 M10 = 0.6;
            constexpr float64 M11 = 0.8;

            const float64 nyquist = sampleSpacing > 0.0 ? (0.5 / sampleSpacing) : 1e9;

            for (int64 i = 0; i < s._octaves; ++i)
            {
                const float64 lodFade = 1.0 - smoothstep(nyquist * 0.4, nyquist, freq);
                if (lodFade <= 0.001)
                {
                    break;
                }

                float64 feedbackX = gx;
                float64 feedbackZ = gz;
                if (s._ridgeFeedbackLimit > 0.0)
                {
                    const float64 feedbackLength = std::sqrt(gx * gx + gz * gz);
                    if (feedbackLength > s._ridgeFeedbackLimit)
                    {
                        const float64 scale = s._ridgeFeedbackLimit / feedbackLength;
                        feedbackX *= scale;
                        feedbackZ *= scale;
                    }
                }
                const float64 warpX = rx * freq + feedbackX * s._slopeWarp;
                const float64 warpZ = rz * freq + feedbackZ * s._slopeWarp;
                const iNoiseSample2 n = iNoise::gradient2D(warpX, warpZ, seed + static_cast<uint64>(i) * 1009ULL);

                const float64 smoothVal = 0.5 + 0.5 * n._value;
                float64 smoothDx = 0.5 * n._dx * freq;
                float64 smoothDz = 0.5 * n._dz * freq;

                const float64 absVal = std::abs(n._value);
                const float64 signVal = n._value >= 0.0 ? 1.0 : -1.0;
                const float64 ridgeBase = clampd(1.0 - absVal, 0.0, 1.0);
                const float64 ridgeVal = std::pow(ridgeBase, s._ridgeSharpness);
                const float64 ridgeDerivScale =
                    -s._ridgeSharpness * std::pow(std::max(ridgeBase, 1e-6), s._ridgeSharpness - 1.0) * signVal;
                const float64 ridgeDx = ridgeDerivScale * n._dx * freq;
                const float64 ridgeDz = ridgeDerivScale * n._dz * freq;

                const float64 v = lerpd(smoothVal, ridgeVal, s._ridgeWeight);
                const float64 dvx = lerpd(smoothDx, ridgeDx, s._ridgeWeight);
                const float64 dvz = lerpd(smoothDz, ridgeDz, s._ridgeWeight);

                const float64 gradSq = gx * gx + gz * gz;
                const float64 damp = 1.0 / (1.0 + s._derivativeDamping * gradSq);
                float64 octaveAmp = amp;
                if (i > 0 && s._detailFalloff > 0.0)
                {
                    octaveAmp *= std::pow(std::max(s._lacunarity, 1.0), -s._detailFalloff * static_cast<float64>(i));
                }
                if (i > 0 && s._detailMaxAmplitude > 0.0 && s._reliefAmplitude > 1e-6)
                {
                    octaveAmp = std::min(octaveAmp, s._detailMaxAmplitude / s._reliefAmplitude);
                }

                const float64 w = octaveAmp * damp * lodFade;

                sum += v * w;
                norm += amp * lodFade;
                gx += dvx * w;
                gz += dvz * w;

                const float64 nextX = M00 * rx + M01 * rz;
                const float64 nextZ = M10 * rx + M11 * rz;
                rx = nextX;
                rz = nextZ;

                freq *= s._lacunarity;
                amp *= s._persistence;
            }

            if (norm > 1e-9)
            {
                const float64 inv = 1.0 / norm;
                sum *= inv;
                gx *= inv;
                gz *= inv;
            }

            return {clampd(sum, 0.0, 1.0), gx, gz};
        }

        // Slope-oriented gully / erosion filter (inspired by Clayjohn's analytic gully filter)
        float64 evalGullyFilter(float64 x,
                                float64 z,
                                float64 gradX,
                                float64 gradZ,
                                float64 baseScale,
                                float64 detail,
                                uint64 seed)
        {
            const float64 gradMag = std::sqrt(gradX * gradX + gradZ * gradZ);
            if (gradMag < 1e-5)
            {
                return 0.0;
            }

            const float64 tx = -gradZ / gradMag;
            const float64 tz = gradX / gradMag;

            float64 acc = 0.0;
            float64 amp = 1.0;
            float64 norm = 0.0;
            float64 freq = baseScale;

            for (int32 oct = 0; oct < 3; ++oct)
            {
                const float64 px = x * freq;
                const float64 pz = z * freq;
                const float64 ix = std::floor(px);
                const float64 iz = std::floor(pz);
                const float64 fx = px - ix;
                const float64 fz = pz - iz;

                float64 num = 0.0;
                float64 den = 0.0;

                for (int32 dz = -1; dz <= 1; ++dz)
                {
                    for (int32 dx = -1; dx <= 1; ++dx)
                    {
                        const int64 cx = static_cast<int64>(ix) + dx;
                        const int64 cz = static_cast<int64>(iz) + dz;
                        const uint64 h = iNoise::hash2D(cx, cz, seed + static_cast<uint64>(oct) * 4099ULL);
                        const float64 jx = iNoise::hashToUnit(h) * 0.7;
                        const float64 jz = iNoise::hashToUnit(h ^ 0x55AA55AA55AA55AAULL) * 0.7;

                        const float64 rx = fx - (static_cast<float64>(dx) + jx);
                        const float64 rz = fz - (static_cast<float64>(dz) + jz);
                        const float64 d2 = rx * rx + rz * rz;
                        const float64 w = std::exp(-d2 * 3.0);

                        const float64 phase = (rx * tx + rz * tz) * 6.283185307179586;
                        const float64 ridge = 0.5 - 0.5 * std::cos(phase);
                        num += w * ridge;
                        den += w;
                    }
                }

                if (den > 1e-9)
                {
                    acc += amp * (num / den);
                    norm += amp;
                }

                freq *= 2.1;
                amp *= clampd(detail, 0.05, 0.95);
            }

            const float64 slopeFactor = smoothstep(0.05, 0.55, gradMag);
            return norm > 1e-9 ? (acc / norm) * slopeFactor : 0.0;
        }

        float64 applyTerracing(float64 height, float64 strength, float64 stepHeight)
        {
            if (strength <= 0.001 || stepHeight <= 0.1)
            {
                return height;
            }
            const float64 s = height / stepHeight;
            const float64 base = std::floor(s);
            const float64 frac = s - base;
            const float64 smoothFrac = smootherstep(0.15, 0.85, frac);
            const float64 terraced = (base + smoothFrac) * stepHeight;
            return lerpd(height, terraced, clampd(strength, 0.0, 1.0));
        }

        struct MaskEval
        {
            float64 _raw = 1.0;
            float64 _land = 1.0;
            float64 _shore = 0.0;
            float64 _shelf = 0.0;
        };

        MaskEval evalLandMask(float64 x, float64 z, const iVoxelTerrainGeneratorSettings &s, uint64 seed)
        {
            MaskEval out;
            if (s._maskStrength <= 0.001)
            {
                return out;
            }

            const float64 mf = s._maskScale;
            const iNoiseSample2 wx = iNoise::gradient2D(x * mf * 0.7, z * mf * 0.7, seed + 503ULL);
            const iNoiseSample2 wz = iNoise::gradient2D(x * mf * 0.7 + 13.1, z * mf * 0.7 - 7.9, seed + 607ULL);
            const float64 px = x * mf + wx._value * 0.45;
            const float64 pz = z * mf + wz._value * 0.45;

            const float64 n0 = 0.5 + 0.5 * iNoise::gradient2D(px, pz, seed + 709ULL)._value;
            const float64 n1 = 0.5 + 0.5 * iNoise::gradient2D(px * 2.07 + 4.3, pz * 2.07 - 2.9, seed + 809ULL)._value;
            const float64 n2 = 0.5 + 0.5 * iNoise::gradient2D(px * 4.21 - 6.1, pz * 4.21 + 5.3, seed + 907ULL)._value;
            const float64 raw = clampd(n0 * 0.62 + n1 * 0.27 + n2 * 0.11, 0.0, 1.0);

            const float64 threshold = 1.0 - clampd(s._maskCoverage, 0.05, 0.95);
            out._raw = raw;
            out._land = smoothstep(threshold - 0.02, threshold + 0.14, raw);
            out._shore = smoothstep(threshold - 0.01, threshold + 0.02, raw) *
                         (1.0 - smoothstep(threshold + 0.02, threshold + 0.02 + s._shoreApronWidth, raw));
            out._shelf = smoothstep(threshold - s._shelfWidth, threshold - 0.02, raw) *
                         (1.0 - smoothstep(threshold - 0.02, threshold + 0.01, raw));
            return out;
        }

        struct CellEval
        {
            float64 _height = 0.0;
            float64 _wallMask = 0.0;
            float64 _shelfMask = 0.0;
            float64 _shoreMask = 0.0;
            bool _overrideBasin = false;
            float64 _blend = 1.0;
        };

        CellEval evalCellularLayer(float64 x, float64 z, const iVoxelTerrainGeneratorSettings &s, uint64 seed)
        {
            CellEval out;
            if (s._cellProfile == iVoxelTerrainCellProfile::None || s._cellWeight <= 0.001)
            {
                return out;
            }

            const float64 invSize = 1.0 / std::max(s._cellSize, 8.0);
            const iNoiseSample2 wx = iNoise::gradient2D(x * invSize * 0.6, z * invSize * 0.6, seed + 1201ULL);
            const iNoiseSample2 wz = iNoise::gradient2D(x * invSize * 0.6 + 9.4, z * invSize * 0.6 - 5.2, seed + 1301ULL);

            const float64 cx = x * invSize + wx._value * 0.18;
            const float64 cz = z * invSize + wz._value * 0.18;
            const iWorleySample2 w = iNoise::worley2D(cx, cz, 0.78, seed + 1409ULL);

            if (s._cellProfile == iVoxelTerrainCellProfile::SteepColumns)
            {
                if (w._cellHash > s._cellCoverage)
                {
                    return out;
                }

                const float64 radius = lerpd(0.16, 0.38, w._cellHash2);
                const float64 angle = std::atan2(w._dz, w._dx);
                const float64 lobe = 1.0 + 0.14 * std::sin(angle * 3.0 + w._cellHash3 * 6.283185) +
                                     0.08 * std::cos(angle * 5.0 - w._cellHash * 6.283185);
                const float64 normR = w._f1 / std::max(radius * lobe, 0.05);

                if (normR < 1.15)
                {
                    const float64 steep = clampd(s._cellWallSteepness, 0.5, 8.0);
                    const float64 prof = std::pow(clampd(1.0 - smoothstep(0.0, 1.0, normR), 0.0, 1.0), 1.0 / steep);
                    const float64 capNoise = 0.85 + 0.30 * (0.5 + 0.5 * iNoise::gradient2D(x * 0.02, z * 0.02, seed + 1511ULL)._value);
                    const float64 towerH = s._cellHeight * lerpd(0.45, 1.0, w._cellHash3) * capNoise;

                    out._height = prof * towerH;
                    out._wallMask = smoothstep(0.15, 0.55, normR) * (1.0 - smoothstep(0.85, 1.12, normR));
                    out._overrideBasin = true;
                }
            }
            else if (s._cellProfile == iVoxelTerrainCellProfile::RadialCones)
            {
                if (w._cellHash > s._cellCoverage)
                {
                    return out;
                }

                const float64 radius = lerpd(0.32, 0.46, w._cellHash2);
                const float64 normR = w._f1 / radius;
                const float64 angle = std::atan2(w._dz, w._dx);

                const float64 spokeCount = std::floor(lerpd(5.0, 9.0, w._cellHash3));
                const float64 spokePhase = angle * spokeCount + w._cellHash * 6.283185;
                const float64 radialWave = 0.5 + 0.5 * std::cos(spokePhase + 0.6 * iNoise::gradient2D(x * 0.008, z * 0.008, seed + 1601ULL)._value);
                const float64 valleyMask = smoothstep(0.12, 0.35, normR) * (1.0 - smoothstep(0.75, 1.02, normR));
                const float64 carve = radialWave * valleyMask * s._cellRadialCarve;

                const float64 cone = std::pow(clampd(1.0 - normR, 0.0, 1.0), clampd(s._cellWallSteepness, 0.6, 5.0));
                const float64 peakH = s._cellHeight * lerpd(0.60, 1.0, w._cellHash3);
                float64 h = cone * peakH * (1.0 - 0.52 * carve);

                if (w._cellHash3 > 0.45 && normR < 0.20)
                {
                    const float64 caldera = (1.0 - smoothstep(0.0, 0.18, normR)) * peakH * 0.22;
                    h -= caldera;
                }

                const float64 ringDist = std::abs(normR - 1.18);
                if (ringDist < 0.14)
                {
                    const float64 ring = 1.0 - smoothstep(0.02, 0.14, ringDist);
                    out._shelfMask = ring;
                    if (h < 1.0)
                    {
                        h = std::max(h, -s._shelfDepth * 0.7 * (1.0 - ring) + ring * 0.6);
                    }
                }

                if (normR < 1.32)
                {
                    out._height = h;
                    out._wallMask = smoothstep(0.10, 0.40, normR) * (1.0 - smoothstep(0.75, 1.05, normR));
                    out._shoreMask = smoothstep(0.85, 0.96, normR) * (1.0 - smoothstep(0.96, 1.06, normR));
                    out._overrideBasin = true;
                    out._blend = 1.0 - smoothstep(0.78, 1.30, normR);
                }
            }
            else if (s._cellProfile == iVoxelTerrainCellProfile::RingRim)
            {
                if (w._cellHash > s._cellCoverage)
                {
                    return out;
                }

                const float64 ringRadius = lerpd(0.28, 0.42, w._cellHash2);
                const float64 rimHalfWidth = std::max(s._cellRimWidth, 0.03);
                const float64 angle = std::atan2(w._dz, w._dx);
                const float64 rimNoise = iNoise::gradient2D(x * 0.009, z * 0.009, seed + 1709ULL)._value;
                const float64 distortedR = w._f1 + rimNoise * 0.04;
                const float64 distToRim = std::abs(distortedR - ringRadius);

                const float64 passAngle = w._cellHash3 * 6.283185 - 3.141592;
                float64 dAngle = std::abs(angle - passAngle);
                if (dAngle > 3.141592)
                {
                    dAngle = 6.283185 - dAngle;
                }
                const float64 passMask = smoothstep(0.10, 0.28, dAngle);

                if (distToRim < rimHalfWidth * 1.5)
                {
                    const float64 rimProf = (1.0 - smoothstep(0.0, rimHalfWidth, distToRim)) * passMask;
                    const float64 motuNoise = 0.5 + 0.5 * iNoise::gradient2D(x * 0.015 + 3.1, z * 0.015 - 1.7, seed + 1811ULL)._value;
                    const float64 motu = smoothstep(0.45, 0.75, motuNoise);
                    out._height = rimProf * (s._cellHeight * (0.25 + 0.75 * motu)) - (1.0 - rimProf) * s._shelfDepth;
                    out._shoreMask = rimProf * motu;
                    out._shelfMask = rimProf * (1.0 - motu);
                    out._wallMask = rimProf;
                    out._overrideBasin = true;
                }
                else if (distortedR < ringRadius)
                {
                    const float64 mound = smoothstep(0.62, 0.85, 0.5 + 0.5 * iNoise::gradient2D(x * 0.035, z * 0.035, seed + 1907ULL)._value);
                    out._height = -s._cellBasinDepth * (1.0 - 0.75 * mound);
                    out._shelfMask = mound;
                    out._overrideBasin = true;
                }
            }

            return out;
        }

        struct ChannelEval
        {
            float64 _heightOffset = 0.0;
            float64 _bankMask = 0.0;
        };

        ChannelEval evalBraidedChannels(float64 x, float64 z, const iVoxelTerrainGeneratorSettings &s, uint64 seed)
        {
            ChannelEval out;
            if (s._channelWeight <= 0.001)
            {
                return out;
            }

            const float64 cf = s._channelScale;
            const iNoiseSample2 wx = iNoise::gradient2D(x * cf * 0.8, z * cf * 0.8, seed + 2111ULL);
            const iNoiseSample2 wz = iNoise::gradient2D(x * cf * 0.8 + 11.7, z * cf * 0.8 - 6.3, seed + 2207ULL);
            const float64 px = x * cf + wx._value * 0.75;
            const float64 pz = z * cf + wz._value * 0.75;

            const float64 c0 = std::abs(iNoise::gradient2D(px, pz, seed + 2311ULL)._value);
            const float64 c1 = std::abs(iNoise::gradient2D(px * 1.9 + 5.2, pz * 1.9 - 3.8, seed + 2411ULL)._value);

            const float64 channel0 = 1.0 - smoothstep(0.02, 0.16, c0);
            const float64 channel1 = 1.0 - smoothstep(0.02, 0.13, c1);
            const float64 cut = clampd(std::max(channel0, channel1 * 0.75), 0.0, 1.0);
            const float64 bank = 1.0 - cut;

            out._heightOffset = bank * s._channelBankHeight - cut * s._channelDepth;
            out._bankMask = bank;
            return out;
        }
    }

    iVoxelTerrainGenerator::iVoxelTerrainGenerator()
    {
        _perlinNoise.generateBase(_settings._seed);
    }

    iVoxelTerrainGeneratorSettings iVoxelTerrainGenerator::clampSettings(const iVoxelTerrainGeneratorSettings &in)
    {
        iVoxelTerrainGeneratorSettings s = in;
        s._octaves = std::max<int64>(1, std::min<int64>(16, s._octaves));
        s._frequency = std::max(1e-6, s._frequency);
        s._persistence = clampd(s._persistence, 0.01, 1.0);
        s._lacunarity = clampd(s._lacunarity, 1.05, 4.0);
        s._reliefAmplitude = std::max(0.01, s._reliefAmplitude);
        s._domainWarp = std::max(0.0, s._domainWarp);
        s._ridgeWeight = clampd(s._ridgeWeight, 0.0, 1.0);
        s._ridgeSharpness = clampd(s._ridgeSharpness, 0.25, 6.0);
        s._slopeWarp = std::max(0.0, s._slopeWarp);
        s._heightExponent = clampd(s._heightExponent, 0.25, 5.0);
        s._derivativeDamping = std::max(0.0, s._derivativeDamping);
        s._gullyStrength = std::max(0.0, s._gullyStrength);
        s._gullyScale = std::max(1e-5, s._gullyScale);
        s._gullyDetail = clampd(s._gullyDetail, 0.05, 0.95);
        s._terraceStrength = clampd(s._terraceStrength, 0.0, 1.0);
        s._terraceStepHeight = std::max(0.5, s._terraceStepHeight);
        s._maskStrength = clampd(s._maskStrength, 0.0, 1.0);
        s._maskScale = std::max(1e-6, s._maskScale);
        s._maskCoverage = clampd(s._maskCoverage, 0.05, 0.95);
        s._basinDepth = std::max(0.0, s._basinDepth);
        s._shelfDepth = std::max(0.0, s._shelfDepth);
        s._shelfWidth = clampd(s._shelfWidth, 0.0, 0.5);
        s._shoreApronWidth = clampd(s._shoreApronWidth, 0.0, 0.5);
        s._cellWeight = clampd(s._cellWeight, 0.0, 1.0);
        s._cellSize = std::max(8.0, s._cellSize);
        s._cellHeight = std::max(0.0, s._cellHeight);
        s._cellCoverage = clampd(s._cellCoverage, 0.0, 1.0);
        s._cellWallSteepness = clampd(s._cellWallSteepness, 0.5, 8.0);
        s._cellRadialCarve = clampd(s._cellRadialCarve, 0.0, 1.0);
        s._cellRimWidth = clampd(s._cellRimWidth, 0.02, 0.45);
        s._cellBasinDepth = std::max(0.0, s._cellBasinDepth);
        s._channelWeight = clampd(s._channelWeight, 0.0, 1.0);
        s._channelScale = std::max(1e-5, s._channelScale);
        s._channelDepth = std::max(0.0, s._channelDepth);
        s._channelBankHeight = std::max(0.0, s._channelBankHeight);
        s._overhangStrength = std::max(0.0, s._overhangStrength);
        s._overhangScale = std::max(1e-5, s._overhangScale);
        s._notchDepth = std::max(0.0, s._notchDepth);
        s._notchHeight = std::max(0.25, s._notchHeight);
        s._caveStrength = clampd(s._caveStrength, 0.0, 1.0);
        s._caveScale = std::max(1e-5, s._caveScale);
        s._detailFalloff = std::max(0.0, s._detailFalloff);
        s._detailMaxAmplitude = std::max(0.0, s._detailMaxAmplitude);
        s._ridgeFeedbackLimit = std::max(0.0, s._ridgeFeedbackLimit);
        s._warpScale = std::max(1e-4, s._warpScale);
        s._warpOctaves = std::max<int64>(1, std::min<int64>(8, s._warpOctaves));
        s._warpPersistence = clampd(s._warpPersistence, 0.01, 1.0);
        s._warp2Amplitude = std::max(0.0, s._warp2Amplitude);
        s._warp2Scale = std::max(1e-4, s._warp2Scale);
        s._verticalWarp = std::max(0.0, s._verticalWarp);
        s._verticalWarpScale = std::max(1e-5, s._verticalWarpScale);
        s._caveOctaves = std::max<int64>(1, std::min<int64>(8, s._caveOctaves));
        s._caveThreshold = clampd(s._caveThreshold, -1.0, 1.0);
        s._caveWidth = clampd(s._caveWidth, 0.001, 1.0);
        s._caveVerticalStretch = clampd(s._caveVerticalStretch, 0.05, 20.0);
        s._caveMaxDepth = std::max(0.0, s._caveMaxDepth);
        s._caveDepthFade = std::max(0.0, s._caveDepthFade);
        s._caveEntranceStrength = clampd(s._caveEntranceStrength, 0.0, 1.0);
        if (s._caveMaxDepth > 0.0 && s._caveMaxDepth < s._caveMinDepth)
        {
            s._caveMaxDepth = s._caveMinDepth;
        }
        s._shapeRadius = std::max(1.0, s._shapeRadius);
        s._shapeRadii._x = std::max(0.05, s._shapeRadii._x);
        s._shapeRadii._y = std::max(0.05, s._shapeRadii._y);
        s._shapeRadii._z = std::max(0.05, s._shapeRadii._z);
        s._shapeDisplacement = std::max(0.0, s._shapeDisplacement);
        s._craterStrength = clampd(s._craterStrength, 0.0, 1.0);
        s._islandRadius = std::max(1.0, s._islandRadius);
        s._islandThickness = std::max(1.0, s._islandThickness);
        s._islandCount = std::max<int64>(1, std::min<int64>(64, s._islandCount));
        s._islandSpacing = std::max(0.0, s._islandSpacing);
        s._islandBandHeight = std::max(0.0, s._islandBandHeight);
        return s;
    }

    void iVoxelTerrainGenerator::setSettings(const iVoxelTerrainGeneratorSettings &settings)
    {
        const uint32 prevSeed = _settings._seed;
        _settings = clampSettings(settings);
        if (_settings._seed != prevSeed)
        {
            _perlinNoise.generateBase(_settings._seed);
        }
    }

    const iVoxelTerrainGeneratorSettings &iVoxelTerrainGenerator::getSettings() const
    {
        return _settings;
    }

    void iVoxelTerrainGenerator::applyPreset(iVoxelTerrainPreset preset)
    {
        setSettings(getPresetSettings(preset));
    }

    iVoxelTerrainGeneratorSettings iVoxelTerrainGenerator::getPresetSettings(iVoxelTerrainPreset preset)
    {
        iVoxelTerrainGeneratorSettings s;

        switch (preset)
        {
        case iVoxelTerrainPreset::RollingHills:
            return s;

        case iVoxelTerrainPreset::Mountains:
            s._noiseMode = iVoxelTerrainNoiseMode::Multifractal;
            s._seaLevel = 0.0;
            s._baseElevation = 10.0;
            s._reliefAmplitude = 150.0;
            s._octaves = 7;
            s._frequency = 0.0022;
            s._persistence = 0.50;
            s._lacunarity = 2.08;
            s._domainWarp = 48.0;
            s._ridgeWeight = 0.72;
            s._ridgeSharpness = 1.85;
            s._slopeWarp = 0.14;
            s._heightExponent = 1.55;
            s._derivativeDamping = 0.45;
            s._gullyStrength = 8.0;
            s._gullyScale = 0.0065;
            s._gullyDetail = 0.48;
            s._terraceStrength = 0.12;
            s._terraceStepHeight = 24.0;
            s._detailFalloff = 0.55;
            s._detailMaxAmplitude = 6.0;
            s._ridgeFeedbackLimit = 1.5;
            return s;

        case iVoxelTerrainPreset::Archipelago:
            s._noiseMode = iVoxelTerrainNoiseMode::Multifractal;
            s._seaLevel = 90.0;
            s._baseElevation = 0.0;
            s._reliefAmplitude = 110.0;
            s._octaves = 6;
            s._frequency = 0.0028;
            s._persistence = 0.48;
            s._lacunarity = 2.05;
            s._domainWarp = 42.0;
            s._ridgeWeight = 0.55;
            s._ridgeSharpness = 1.65;
            s._slopeWarp = 0.10;
            s._heightExponent = 1.45;
            s._derivativeDamping = 0.35;
            s._gullyStrength = 5.5;
            s._gullyScale = 0.006;
            s._gullyDetail = 0.45;
            s._maskStrength = 1.0;
            s._maskScale = 0.00095;
            s._maskCoverage = 0.39;
            s._basinDepth = 78.0;
            s._shelfDepth = 2.6;
            s._shelfWidth = 0.11;
            s._shoreApronWidth = 0.07;
            return s;

        case iVoxelTerrainPreset::KarstIslands:
            s._noiseMode = iVoxelTerrainNoiseMode::Multifractal;
            s._seaLevel = 24.0;
            s._baseElevation = 0.0;
            s._reliefAmplitude = 24.0;
            s._octaves = 5;
            s._frequency = 0.0042;
            s._persistence = 0.46;
            s._lacunarity = 2.05;
            s._domainWarp = 24.0;
            s._ridgeWeight = 0.40;
            s._ridgeSharpness = 1.5;
            s._derivativeDamping = 0.25;
            s._maskStrength = 1.0;
            s._maskScale = 0.0011;
            s._maskCoverage = 0.22;
            s._basinDepth = 18.0;
            s._shelfDepth = 2.0;
            s._shelfWidth = 0.08;
            s._shoreApronWidth = 0.04;
            s._cellProfile = iVoxelTerrainCellProfile::SteepColumns;
            s._cellWeight = 1.0;
            s._cellSize = 155.0;
            s._cellHeight = 118.0;
            s._cellCoverage = 0.42;
            s._cellWallSteepness = 3.2;
            s._overhangStrength = 3.6;
            s._overhangScale = 0.036;
            s._notchDepth = 3.2;
            s._notchHeight = 2.6;
            s._caveStrength = 0.9;
            s._caveScale = 0.024;
            s._caveStyle = iVoxelTerrainCaveStyle::Cheese;
            s._caveOctaves = 2;
            s._caveThreshold = 0.42;
            s._caveVerticalStretch = 0.7;
            s._caveMinDepth = 1.5;
            s._caveMaxDepth = 0.0;
            s._caveDepthFade = 2.0;
            s._caveMinHeightOffset = -10.0;
            s._caveMaxHeightOffset = 14.0;
            s._caveEntranceStrength = 1.0;
            s._sculptOnlyCells = true;
            return s;

        case iVoxelTerrainPreset::VolcanicIslands:
            s._noiseMode = iVoxelTerrainNoiseMode::Multifractal;
            s._seaLevel = 96.0;
            s._baseElevation = 0.0;
            s._reliefAmplitude = 55.0;
            s._octaves = 6;
            s._frequency = 0.0030;
            s._persistence = 0.50;
            s._lacunarity = 2.06;
            s._domainWarp = 30.0;
            s._ridgeWeight = 0.65;
            s._ridgeSharpness = 1.75;
            s._derivativeDamping = 0.40;
            s._gullyStrength = 6.5;
            s._gullyScale = 0.007;
            s._gullyDetail = 0.50;
            s._maskStrength = 1.0;
            s._maskScale = 0.00085;
            s._maskCoverage = 0.26;
            s._basinDepth = 84.0;
            s._shelfDepth = 3.0;
            s._shelfWidth = 0.09;
            s._shoreApronWidth = 0.05;
            s._cellProfile = iVoxelTerrainCellProfile::RadialCones;
            s._cellWeight = 0.92;
            s._cellSize = 460.0;
            s._cellHeight = 185.0;
            s._cellCoverage = 0.46;
            s._cellWallSteepness = 1.45;
            s._cellRadialCarve = 0.65;
            return s;

        case iVoxelTerrainPreset::RingAtolls:
            s._noiseMode = iVoxelTerrainNoiseMode::Multifractal;
            s._seaLevel = 90.0;
            s._baseElevation = 0.0;
            s._reliefAmplitude = 14.0;
            s._octaves = 4;
            s._frequency = 0.004;
            s._persistence = 0.45;
            s._lacunarity = 2.05;
            s._domainWarp = 18.0;
            s._maskStrength = 1.0;
            s._maskScale = 0.00075;
            s._maskCoverage = 0.14;
            s._basinDepth = 80.0;
            s._shelfDepth = 2.4;
            s._shelfWidth = 0.08;
            s._shoreApronWidth = 0.04;
            s._cellProfile = iVoxelTerrainCellProfile::RingRim;
            s._cellWeight = 1.0;
            s._cellSize = 420.0;
            s._cellHeight = 8.0;
            s._cellCoverage = 0.55;
            s._cellRimWidth = 0.11;
            s._cellBasinDepth = 15.0;
            return s;

        case iVoxelTerrainPreset::BraidedDelta:
            s._noiseMode = iVoxelTerrainNoiseMode::Multifractal;
            s._seaLevel = 16.0;
            s._baseElevation = 1.0;
            s._reliefAmplitude = 18.0;
            s._octaves = 5;
            s._frequency = 0.0035;
            s._persistence = 0.46;
            s._lacunarity = 2.05;
            s._domainWarp = 26.0;
            s._ridgeWeight = 0.18;
            s._heightExponent = 1.25;
            s._maskStrength = 0.35;
            s._maskScale = 0.0010;
            s._maskCoverage = 0.68;
            s._basinDepth = 10.0;
            s._shelfDepth = 1.8;
            s._shelfWidth = 0.08;
            s._shoreApronWidth = 0.08;
            s._channelWeight = 1.0;
            s._channelScale = 0.0024;
            s._channelDepth = 4.6;
            s._channelBankHeight = 5.2;
            return s;

        case iVoxelTerrainPreset::CavernousCliffs:
            s._noiseMode = iVoxelTerrainNoiseMode::Multifractal;
            s._seaLevel = 0.0;
            s._baseElevation = 10.0;
            s._reliefAmplitude = 90.0;
            s._octaves = 6;
            s._frequency = 0.0035;
            s._persistence = 0.5;
            s._lacunarity = 2.05;
            s._domainWarp = 40.0;
            s._ridgeWeight = 0.55;
            s._ridgeSharpness = 1.6;
            s._warpOctaves = 3;
            s._warpPersistence = 0.5;
            s._warpType = iVoxelTerrainWarpType::Ridged;
            s._warp2Amplitude = 18.0;
            s._warp2Scale = 2.0;
            s._verticalWarp = 14.0;
            s._verticalWarpScale = 0.012;
            s._overhangStrength = 6.0;
            s._overhangScale = 0.03;
            s._caveStrength = 0.8;
            s._caveScale = 0.022;
            s._caveStyle = iVoxelTerrainCaveStyle::Both;
            s._caveOctaves = 3;
            s._caveThreshold = 0.35;
            s._caveWidth = 0.2;
            s._caveVerticalStretch = 0.8;
            s._caveMinDepth = 3.0;
            s._caveMaxDepth = 70.0;
            s._caveDepthFade = 6.0;
            s._caveMinHeightOffset = -40.0;
            s._caveEntranceStrength = 0.35;
            s._sculptOnlyCells = false;
            return s;

        case iVoxelTerrainPreset::SwissCheeseHighlands:
            s._noiseMode = iVoxelTerrainNoiseMode::Multifractal;
            s._seaLevel = 0.0;
            s._baseElevation = 12.0;
            s._reliefAmplitude = 55.0;
            s._octaves = 5;
            s._frequency = 0.0032;
            s._persistence = 0.48;
            s._lacunarity = 2.05;
            s._domainWarp = 22.0;
            s._ridgeWeight = 0.25;
            s._heightExponent = 1.3;
            s._caveStrength = 0.85;
            s._caveScale = 0.02;
            s._caveStyle = iVoxelTerrainCaveStyle::Spaghetti;
            s._caveOctaves = 2;
            s._caveWidth = 0.22;
            s._caveVerticalStretch = 0.9;
            s._caveMinDepth = -3.0;
            s._caveMaxDepth = 45.0;
            s._caveDepthFade = 5.0;
            s._caveMinHeightOffset = -20.0;
            s._caveEntranceStrength = 1.0;
            s._sculptOnlyCells = false;
            return s;

        case iVoxelTerrainPreset::TwistedCanyons:
            s._noiseMode = iVoxelTerrainNoiseMode::Multifractal;
            s._seaLevel = 0.0;
            s._baseElevation = 6.0;
            s._reliefAmplitude = 80.0;
            s._octaves = 6;
            s._frequency = 0.0026;
            s._persistence = 0.5;
            s._lacunarity = 2.06;
            s._domainWarp = 90.0;
            s._warpScale = 0.45;
            s._warpOctaves = 2;
            s._warpType = iVoxelTerrainWarpType::Turbulent;
            s._warp2Amplitude = 30.0;
            s._warp2Scale = 2.2;
            s._ridgeWeight = 0.35;
            s._ridgeSharpness = 1.7;
            s._heightExponent = 1.35;
            s._gullyStrength = 10.0;
            s._gullyScale = 0.007;
            s._gullyDetail = 0.5;
            s._terraceStrength = 0.65;
            s._terraceStepHeight = 12.0;
            return s;

        case iVoxelTerrainPreset::AlienSpires:
            s._noiseMode = iVoxelTerrainNoiseMode::Multifractal;
            s._seaLevel = 0.0;
            s._baseElevation = 4.0;
            s._reliefAmplitude = 120.0;
            s._octaves = 6;
            s._frequency = 0.0038;
            s._persistence = 0.52;
            s._lacunarity = 2.1;
            s._domainWarp = 55.0;
            s._warpOctaves = 2;
            s._warpType = iVoxelTerrainWarpType::Ridged;
            s._warp2Amplitude = 20.0;
            s._ridgeWeight = 0.8;
            s._ridgeSharpness = 2.4;
            s._heightExponent = 2.1;
            s._verticalWarp = 5.0;
            s._verticalWarpScale = 0.014;
            s._overhangStrength = 7.0;
            s._overhangScale = 0.028;
            s._sculptOnlyCells = false;
            return s;

        case iVoxelTerrainPreset::Fjords:
            s._noiseMode = iVoxelTerrainNoiseMode::Multifractal;
            s._seaLevel = 70.0;
            s._baseElevation = 0.0;
            s._reliefAmplitude = 140.0;
            s._octaves = 6;
            s._frequency = 0.0024;
            s._persistence = 0.5;
            s._lacunarity = 2.06;
            s._domainWarp = 70.0;
            s._warpOctaves = 2;
            s._warpType = iVoxelTerrainWarpType::Ridged;
            s._warp2Amplitude = 22.0;
            s._ridgeWeight = 0.7;
            s._ridgeSharpness = 2.0;
            s._heightExponent = 1.7;
            s._maskStrength = 0.6;
            s._maskScale = 0.0008;
            s._maskCoverage = 0.55;
            s._basinDepth = 60.0;
            s._channelWeight = 0.85;
            s._channelScale = 0.0018;
            s._channelDepth = 28.0;
            s._channelBankHeight = 18.0;
            return s;

        case iVoxelTerrainPreset::DuneSea:
            s._noiseMode = iVoxelTerrainNoiseMode::SimplePerlin;
            s._seaLevel = 0.0;
            s._baseElevation = 4.0;
            s._reliefAmplitude = 12.0;
            s._octaves = 3;
            s._frequency = 0.006;
            s._persistence = 0.42;
            s._domainWarp = 35.0;
            s._warpScale = 0.35;
            s._warpOctaves = 2;
            s._warpType = iVoxelTerrainWarpType::Ridged;
            s._ridgeWeight = 0.85;
            s._ridgeSharpness = 1.3;
            s._heightExponent = 1.1;
            return s;
        }

        return s;
    }

    iaString iVoxelTerrainGenerator::getPresetName(iVoxelTerrainPreset preset)
    {
        switch (preset)
        {
        case iVoxelTerrainPreset::RollingHills:
            return "Rolling Hills (Default)";
        case iVoxelTerrainPreset::Mountains:
            return "Ridged Mountains";
        case iVoxelTerrainPreset::Archipelago:
            return "Archipelago";
        case iVoxelTerrainPreset::KarstIslands:
            return "Karst Islands (Halong Bay)";
        case iVoxelTerrainPreset::VolcanicIslands:
            return "Volcanic Islands";
        case iVoxelTerrainPreset::RingAtolls:
            return "Ring Atolls";
        case iVoxelTerrainPreset::BraidedDelta:
            return "Braided Delta";
        case iVoxelTerrainPreset::CavernousCliffs:
            return "Cavernous Cliffs";
        case iVoxelTerrainPreset::SwissCheeseHighlands:
            return "Swiss Cheese Highlands";
        case iVoxelTerrainPreset::TwistedCanyons:
            return "Twisted Canyons";
        case iVoxelTerrainPreset::AlienSpires:
            return "Alien Spires";
        case iVoxelTerrainPreset::Fjords:
            return "Fjords";
        case iVoxelTerrainPreset::DuneSea:
            return "Dune Sea";
        }
        return "Custom";
    }

    std::vector<iVoxelTerrainPreset> iVoxelTerrainGenerator::getPresets()
    {
        return {
            iVoxelTerrainPreset::RollingHills,
            iVoxelTerrainPreset::Mountains,
            iVoxelTerrainPreset::DuneSea,
            iVoxelTerrainPreset::TwistedCanyons,
            iVoxelTerrainPreset::SwissCheeseHighlands,
            iVoxelTerrainPreset::CavernousCliffs,
            iVoxelTerrainPreset::AlienSpires,
            iVoxelTerrainPreset::Fjords,
            iVoxelTerrainPreset::Archipelago,
            iVoxelTerrainPreset::KarstIslands,
            iVoxelTerrainPreset::VolcanicIslands,
            iVoxelTerrainPreset::RingAtolls,
            iVoxelTerrainPreset::BraidedDelta};
    }

    bool iVoxelTerrainGenerator::settingsEqual(const iVoxelTerrainGeneratorSettings &a, const iVoxelTerrainGeneratorSettings &b)
    {
        return a._seed == b._seed &&
               a._noiseMode == b._noiseMode &&
               a._seaLevel == b._seaLevel &&
               a._baseElevation == b._baseElevation &&
               a._reliefAmplitude == b._reliefAmplitude &&
               a._octaves == b._octaves &&
               a._frequency == b._frequency &&
               a._persistence == b._persistence &&
               a._detailFalloff == b._detailFalloff &&
               a._detailMaxAmplitude == b._detailMaxAmplitude &&
               a._ridgeFeedbackLimit == b._ridgeFeedbackLimit &&
               a._lacunarity == b._lacunarity &&
               a._domainWarp == b._domainWarp &&
               a._ridgeWeight == b._ridgeWeight &&
               a._ridgeSharpness == b._ridgeSharpness &&
               a._slopeWarp == b._slopeWarp &&
               a._warpScale == b._warpScale &&
               a._warpOctaves == b._warpOctaves &&
               a._warpPersistence == b._warpPersistence &&
               a._warpType == b._warpType &&
               a._warp2Amplitude == b._warp2Amplitude &&
               a._warp2Scale == b._warp2Scale &&
               a._verticalWarp == b._verticalWarp &&
               a._verticalWarpScale == b._verticalWarpScale &&
               a._heightExponent == b._heightExponent &&
               a._derivativeDamping == b._derivativeDamping &&
               a._gullyStrength == b._gullyStrength &&
               a._gullyScale == b._gullyScale &&
               a._gullyDetail == b._gullyDetail &&
               a._terraceStrength == b._terraceStrength &&
               a._terraceStepHeight == b._terraceStepHeight &&
               a._maskStrength == b._maskStrength &&
               a._maskScale == b._maskScale &&
               a._maskCoverage == b._maskCoverage &&
               a._basinDepth == b._basinDepth &&
               a._shelfDepth == b._shelfDepth &&
               a._shelfWidth == b._shelfWidth &&
               a._shoreApronWidth == b._shoreApronWidth &&
               a._cellProfile == b._cellProfile &&
               a._cellWeight == b._cellWeight &&
               a._cellSize == b._cellSize &&
               a._cellHeight == b._cellHeight &&
               a._cellCoverage == b._cellCoverage &&
               a._cellWallSteepness == b._cellWallSteepness &&
               a._cellRadialCarve == b._cellRadialCarve &&
               a._cellRimWidth == b._cellRimWidth &&
               a._cellBasinDepth == b._cellBasinDepth &&
               a._channelWeight == b._channelWeight &&
               a._channelScale == b._channelScale &&
               a._channelDepth == b._channelDepth &&
               a._channelBankHeight == b._channelBankHeight &&
               a._overhangStrength == b._overhangStrength &&
               a._overhangScale == b._overhangScale &&
               a._notchDepth == b._notchDepth &&
               a._notchHeight == b._notchHeight &&
               a._caveStrength == b._caveStrength &&
               a._caveScale == b._caveScale &&
               a._caveStyle == b._caveStyle &&
               a._caveOctaves == b._caveOctaves &&
               a._caveThreshold == b._caveThreshold &&
               a._caveWidth == b._caveWidth &&
               a._caveVerticalStretch == b._caveVerticalStretch &&
               a._caveMinDepth == b._caveMinDepth &&
               a._caveMaxDepth == b._caveMaxDepth &&
               a._caveDepthFade == b._caveDepthFade &&
               a._caveMinHeightOffset == b._caveMinHeightOffset &&
               a._caveMaxHeightOffset == b._caveMaxHeightOffset &&
               a._caveEntranceStrength == b._caveEntranceStrength &&
               a._caveSeedOffset == b._caveSeedOffset &&
               a._sculptOnlyCells == b._sculptOnlyCells &&
               a._shapeType == b._shapeType &&
               a._shapeCenter == b._shapeCenter &&
               a._shapeRadius == b._shapeRadius &&
               a._shapeRadii == b._shapeRadii &&
               a._shapeDisplacement == b._shapeDisplacement &&
               a._craterStrength == b._craterStrength &&
               a._islandRadius == b._islandRadius &&
               a._islandThickness == b._islandThickness &&
               a._islandCount == b._islandCount &&
               a._islandSpacing == b._islandSpacing &&
               a._islandBandCenter == b._islandBandCenter &&
               a._islandBandHeight == b._islandBandHeight;
    }

    bool iVoxelTerrainGenerator::findMatchingPreset(const iVoxelTerrainGeneratorSettings &settings, iVoxelTerrainPreset &preset)
    {
        for (const iVoxelTerrainPreset candidate : getPresets())
        {
            iVoxelTerrainGenerator generator;
            generator.setSettings(getPresetSettings(candidate));
            if (settingsEqual(generator.getSettings(), settings))
            {
                preset = candidate;
                return true;
            }
        }
        return false;
    }

    iVoxelTerrainGeneratorSettings iVoxelTerrainGenerator::lerpSettings(const iVoxelTerrainGeneratorSettings &a,
                                                                        const iVoxelTerrainGeneratorSettings &b,
                                                                        float64 t)
    {
        const float64 u = clampd(t, 0.0, 1.0);
        iVoxelTerrainGeneratorSettings r = (u < 0.5) ? a : b;

        r._seaLevel = lerpd(a._seaLevel, b._seaLevel, u);
        r._baseElevation = lerpd(a._baseElevation, b._baseElevation, u);
        r._reliefAmplitude = lerpd(a._reliefAmplitude, b._reliefAmplitude, u);
        r._octaves = static_cast<int64>(std::llround(lerpd(static_cast<float64>(a._octaves), static_cast<float64>(b._octaves), u)));
        r._frequency = lerpd(a._frequency, b._frequency, u);
        r._persistence = lerpd(a._persistence, b._persistence, u);
        r._lacunarity = lerpd(a._lacunarity, b._lacunarity, u);
        r._domainWarp = lerpd(a._domainWarp, b._domainWarp, u);
        r._ridgeWeight = lerpd(a._ridgeWeight, b._ridgeWeight, u);
        r._ridgeSharpness = lerpd(a._ridgeSharpness, b._ridgeSharpness, u);
        r._slopeWarp = lerpd(a._slopeWarp, b._slopeWarp, u);
        r._heightExponent = lerpd(a._heightExponent, b._heightExponent, u);
        r._derivativeDamping = lerpd(a._derivativeDamping, b._derivativeDamping, u);
        r._gullyStrength = lerpd(a._gullyStrength, b._gullyStrength, u);
        r._gullyScale = lerpd(a._gullyScale, b._gullyScale, u);
        r._gullyDetail = lerpd(a._gullyDetail, b._gullyDetail, u);
        r._terraceStrength = lerpd(a._terraceStrength, b._terraceStrength, u);
        r._terraceStepHeight = lerpd(a._terraceStepHeight, b._terraceStepHeight, u);
        r._maskStrength = lerpd(a._maskStrength, b._maskStrength, u);
        r._maskScale = lerpd(a._maskScale, b._maskScale, u);
        r._maskCoverage = lerpd(a._maskCoverage, b._maskCoverage, u);
        r._basinDepth = lerpd(a._basinDepth, b._basinDepth, u);
        r._shelfDepth = lerpd(a._shelfDepth, b._shelfDepth, u);
        r._shelfWidth = lerpd(a._shelfWidth, b._shelfWidth, u);
        r._shoreApronWidth = lerpd(a._shoreApronWidth, b._shoreApronWidth, u);
        r._cellWeight = lerpd(a._cellWeight, b._cellWeight, u);
        r._cellSize = lerpd(a._cellSize, b._cellSize, u);
        r._cellHeight = lerpd(a._cellHeight, b._cellHeight, u);
        r._cellCoverage = lerpd(a._cellCoverage, b._cellCoverage, u);
        r._cellWallSteepness = lerpd(a._cellWallSteepness, b._cellWallSteepness, u);
        r._cellRadialCarve = lerpd(a._cellRadialCarve, b._cellRadialCarve, u);
        r._cellRimWidth = lerpd(a._cellRimWidth, b._cellRimWidth, u);
        r._cellBasinDepth = lerpd(a._cellBasinDepth, b._cellBasinDepth, u);
        r._channelWeight = lerpd(a._channelWeight, b._channelWeight, u);
        r._channelScale = lerpd(a._channelScale, b._channelScale, u);
        r._channelDepth = lerpd(a._channelDepth, b._channelDepth, u);
        r._channelBankHeight = lerpd(a._channelBankHeight, b._channelBankHeight, u);
        r._overhangStrength = lerpd(a._overhangStrength, b._overhangStrength, u);
        r._overhangScale = lerpd(a._overhangScale, b._overhangScale, u);
        r._notchDepth = lerpd(a._notchDepth, b._notchDepth, u);
        r._notchHeight = lerpd(a._notchHeight, b._notchHeight, u);
        r._caveStrength = lerpd(a._caveStrength, b._caveStrength, u);
        r._caveScale = lerpd(a._caveScale, b._caveScale, u);
        r._detailFalloff = lerpd(a._detailFalloff, b._detailFalloff, u);
        r._detailMaxAmplitude = lerpd(a._detailMaxAmplitude, b._detailMaxAmplitude, u);
        r._ridgeFeedbackLimit = lerpd(a._ridgeFeedbackLimit, b._ridgeFeedbackLimit, u);
        r._warpScale = lerpd(a._warpScale, b._warpScale, u);
        r._warpOctaves = static_cast<int64>(std::llround(lerpd(static_cast<float64>(a._warpOctaves), static_cast<float64>(b._warpOctaves), u)));
        r._warpPersistence = lerpd(a._warpPersistence, b._warpPersistence, u);
        r._warp2Amplitude = lerpd(a._warp2Amplitude, b._warp2Amplitude, u);
        r._warp2Scale = lerpd(a._warp2Scale, b._warp2Scale, u);
        r._verticalWarp = lerpd(a._verticalWarp, b._verticalWarp, u);
        r._verticalWarpScale = lerpd(a._verticalWarpScale, b._verticalWarpScale, u);
        r._caveOctaves = static_cast<int64>(std::llround(lerpd(static_cast<float64>(a._caveOctaves), static_cast<float64>(b._caveOctaves), u)));
        r._caveThreshold = lerpd(a._caveThreshold, b._caveThreshold, u);
        r._caveWidth = lerpd(a._caveWidth, b._caveWidth, u);
        r._caveVerticalStretch = lerpd(a._caveVerticalStretch, b._caveVerticalStretch, u);
        r._caveMinDepth = lerpd(a._caveMinDepth, b._caveMinDepth, u);
        r._caveDepthFade = lerpd(a._caveDepthFade, b._caveDepthFade, u);
        r._caveMinHeightOffset = lerpd(a._caveMinHeightOffset, b._caveMinHeightOffset, u);
        r._caveEntranceStrength = lerpd(a._caveEntranceStrength, b._caveEntranceStrength, u);
        // 0 means unlimited, so a limited and an unlimited range cannot be blended linearly
        r._caveMaxDepth = (a._caveMaxDepth <= 0.0 || b._caveMaxDepth <= 0.0) ? ((u < 0.5) ? a._caveMaxDepth : b._caveMaxDepth) : lerpd(a._caveMaxDepth, b._caveMaxDepth, u);
        r._caveMaxHeightOffset = (a._caveMaxHeightOffset == 0.0 || b._caveMaxHeightOffset == 0.0) ? ((u < 0.5) ? a._caveMaxHeightOffset : b._caveMaxHeightOffset) : lerpd(a._caveMaxHeightOffset, b._caveMaxHeightOffset, u);

        r._shapeCenter._x = lerpd(a._shapeCenter._x, b._shapeCenter._x, u);
        r._shapeCenter._y = lerpd(a._shapeCenter._y, b._shapeCenter._y, u);
        r._shapeCenter._z = lerpd(a._shapeCenter._z, b._shapeCenter._z, u);
        r._shapeRadius = lerpd(a._shapeRadius, b._shapeRadius, u);
        r._shapeRadii._x = lerpd(a._shapeRadii._x, b._shapeRadii._x, u);
        r._shapeRadii._y = lerpd(a._shapeRadii._y, b._shapeRadii._y, u);
        r._shapeRadii._z = lerpd(a._shapeRadii._z, b._shapeRadii._z, u);
        r._shapeDisplacement = lerpd(a._shapeDisplacement, b._shapeDisplacement, u);
        r._craterStrength = lerpd(a._craterStrength, b._craterStrength, u);
        r._islandRadius = lerpd(a._islandRadius, b._islandRadius, u);
        r._islandThickness = lerpd(a._islandThickness, b._islandThickness, u);
        r._islandCount = static_cast<int64>(std::llround(lerpd(static_cast<float64>(a._islandCount), static_cast<float64>(b._islandCount), u)));
        r._islandSpacing = lerpd(a._islandSpacing, b._islandSpacing, u);
        r._islandBandCenter = lerpd(a._islandBandCenter, b._islandBandCenter, u);
        r._islandBandHeight = lerpd(a._islandBandHeight, b._islandBandHeight, u);

        return clampSettings(r);
    }

    void iVoxelTerrainGenerator::setSeed(uint32 seed)
    {
        _settings._seed = seed;
        _perlinNoise.generateBase(seed);
    }

    uint32 iVoxelTerrainGenerator::getSeed() const
    {
        return _settings._seed;
    }

    void iVoxelTerrainGenerator::setOctaves(int64 octaves)
    {
        _settings._octaves = std::max<int64>(1, std::min<int64>(16, octaves));
    }

    int64 iVoxelTerrainGenerator::getOctaves() const
    {
        return _settings._octaves;
    }

    void iVoxelTerrainGenerator::setFrequency(float64 frequency)
    {
        _settings._frequency = std::max(1e-6, frequency);
    }

    float64 iVoxelTerrainGenerator::getFrequency() const
    {
        return _settings._frequency;
    }

    void iVoxelTerrainGenerator::setPersistence(float64 persistence)
    {
        _settings._persistence = clampd(persistence, 0.01, 1.0);
    }

    float64 iVoxelTerrainGenerator::getPersistence() const
    {
        return _settings._persistence;
    }

    void iVoxelTerrainGenerator::setHeightRange(float64 minHeight, float64 maxHeight)
    {
        _settings._baseElevation = minHeight;
        _settings._reliefAmplitude = std::max(0.01, maxHeight - minHeight);
    }

    float64 iVoxelTerrainGenerator::getMinHeight() const
    {
        return _settings._baseElevation;
    }

    float64 iVoxelTerrainGenerator::getMaxHeight() const
    {
        return _settings._baseElevation + _settings._reliefAmplitude;
    }

    iVoxelTerrainColumnSample iVoxelTerrainGenerator::sampleColumn(float64 worldX,
                                                                   float64 worldZ,
                                                                   float64 sampleSpacing) const
    {
        return sampleColumnInternal(worldX,
                                    worldZ,
                                    sampleSpacing,
                                    _settings,
                                    _settings._noiseMode == iVoxelTerrainNoiseMode::SimplePerlin ? &_perlinNoise : nullptr);
    }

    float64 iVoxelTerrainGenerator::sampleSignedDensity(float64 worldX,
                                                        float64 worldY,
                                                        float64 worldZ,
                                                        const iVoxelTerrainColumnSample &column) const
    {
        return sampleSignedDensity(worldX, worldY, worldZ, column, _settings);
    }

    iVoxelTerrainColumnSample iVoxelTerrainGenerator::sampleColumn(float64 worldX,
                                                                   float64 worldZ,
                                                                   float64 sampleSpacing,
                                                                   const iVoxelTerrainGeneratorSettings &settings)
    {
        if (settings._noiseMode == iVoxelTerrainNoiseMode::SimplePerlin)
        {
            iPerlinNoise localPerlin;
            localPerlin.generateBase(settings._seed);
            return sampleColumnInternal(worldX, worldZ, sampleSpacing, settings, &localPerlin);
        }
        return sampleColumnInternal(worldX, worldZ, sampleSpacing, settings, nullptr);
    }

    iVoxelTerrainColumnSample iVoxelTerrainGenerator::sampleColumnInternal(float64 worldX,
                                                                           float64 worldZ,
                                                                           float64 sampleSpacing,
                                                                           const iVoxelTerrainGeneratorSettings &s,
                                                                           iPerlinNoise *perlinNoise)
    {
        iVoxelTerrainColumnSample out;
        const uint64 seed = static_cast<uint64>(s._seed);

        float64 relief = 0.0;
        float64 gradX = 0.0;
        float64 gradZ = 0.0;

        if (s._noiseMode == iVoxelTerrainNoiseMode::SimplePerlin)
        {
            const float64 hills = perlinNoise != nullptr
                                      ? perlinNoise->getValue(iaVector2d(worldX * s._frequency, worldZ * s._frequency), s._octaves, s._persistence)
                                      : 0.5 + 0.5 * iNoise::gradient2D(worldX * s._frequency, worldZ * s._frequency, seed)._value;
            relief = s._baseElevation + hills * s._reliefAmplitude;
        }
        else
        {
            const iNoiseSample2 mf = evalMultifractal(worldX, worldZ, sampleSpacing, s, seed);
            const float64 shaped = std::pow(clampd(mf._value, 0.0, 1.0), s._heightExponent);
            const float64 derivScale =
                s._reliefAmplitude * s._heightExponent * std::pow(std::max(mf._value, 1e-6), s._heightExponent - 1.0);
            relief = s._baseElevation + shaped * s._reliefAmplitude;
            gradX = mf._dx * derivScale;
            gradZ = mf._dz * derivScale;
        }

        if (s._gullyStrength > 0.001)
        {
            const float64 gully = evalGullyFilter(worldX, worldZ, gradX, gradZ, s._gullyScale, s._gullyDetail, seed + 3001ULL);
            relief -= gully * s._gullyStrength;
            out._erosionMask = clampd(gully, 0.0, 1.0);
        }

        if (s._terraceStrength > 0.001)
        {
            relief = applyTerracing(relief, s._terraceStrength, s._terraceStepHeight);
        }

        float64 heightAboveSea = relief;
        if (s._maskStrength > 0.001)
        {
            const MaskEval mask = evalLandMask(worldX, worldZ, s, seed);
            const float64 landHeight = relief * mask._land;
            const float64 shelfHeight = -s._shelfDepth * mask._shelf;
            const float64 basinHeight = -s._basinDepth * (1.0 - mask._land) * (1.0 - mask._shelf);
            const float64 shoreBlend = mask._shore * 1.4;
            const float64 maskedHeight = landHeight + shelfHeight + basinHeight + shoreBlend * (1.0 - mask._land);

            heightAboveSea = lerpd(relief, maskedHeight, s._maskStrength);
            out._shoreMask = mask._shore * s._maskStrength;
            out._shelfMask = mask._shelf * s._maskStrength;
        }

        if (s._cellProfile != iVoxelTerrainCellProfile::None && s._cellWeight > 0.001)
        {
            const CellEval cell = evalCellularLayer(worldX, worldZ, s, seed);
            if (cell._overrideBasin)
            {
                float64 blended = (s._cellProfile == iVoxelTerrainCellProfile::RingRim)
                                      ? lerpd(heightAboveSea, cell._height, s._cellWeight)
                                      : std::max(heightAboveSea, lerpd(heightAboveSea, cell._height, s._cellWeight));
                if (s._cellProfile == iVoxelTerrainCellProfile::RadialCones)
                {
                    blended = lerpd(heightAboveSea, blended, cell._blend);
                }
                heightAboveSea = blended;
            }
            else if (cell._height != 0.0)
            {
                heightAboveSea += cell._height * s._cellWeight;
            }

            out._cellWallMask = clampd(cell._wallMask * s._cellWeight, 0.0, 1.0);
            out._shelfMask = std::max(out._shelfMask, cell._shelfMask * s._cellWeight);
            out._shoreMask = std::max(out._shoreMask, cell._shoreMask * s._cellWeight);
        }

        if (s._channelWeight > 0.001)
        {
            const ChannelEval ch = evalBraidedChannels(worldX, worldZ, s, seed);
            heightAboveSea = lerpd(heightAboveSea, ch._heightOffset + relief * 0.25, s._channelWeight);
            out._channelBankMask = ch._bankMask * s._channelWeight;
        }

        out._height = s._seaLevel + heightAboveSea;
        out._gradX = gradX;
        out._gradZ = gradZ;
        out._invSlope = 1.0 / std::sqrt(1.0 + gradX * gradX + gradZ * gradZ);
        return out;
    }

    float64 iVoxelTerrainGenerator::sampleColumnHeight(float64 worldX,
                                                       float64 worldZ,
                                                       const iVoxelTerrainGeneratorSettings &settings)
    {
        return sampleColumn(worldX, worldZ, 1.0, settings)._height;
    }

    float64 iVoxelTerrainGenerator::sampleSignedDensity(float64 worldX,
                                                        float64 worldY,
                                                        float64 worldZ,
                                                        const iVoxelTerrainColumnSample &column,
                                                        const iVoxelTerrainGeneratorSettings &settings)
    {
        float64 sd = column._height - worldY;

        if (!has3DSculpting(settings))
        {
            return sd;
        }

        const float64 sculptMask = settings._sculptOnlyCells ? column._cellWallMask : 1.0;
        const bool sculpt = sculptMask > 0.01;
        const bool verticalWarp = settings._verticalWarp > 0.001;
        if (!sculpt && !verticalWarp && !hasCaves(settings))
        {
            return sd;
        }

        const uint64 seed = static_cast<uint64>(settings._seed);

        // 3D coordinate warp: evaluate the column height at a position displaced by 3D noise
        if (verticalWarp)
        {
            const float64 vs = settings._verticalWarpScale;
            const float64 dx = iNoise::fbm3D(worldX * vs, worldY * vs, worldZ * vs, 2, seed ^ 0x2545F4914F6CDD1DULL);
            const float64 dz = iNoise::fbm3D(worldX * vs + 23.1, worldY * vs - 11.7, worldZ * vs + 7.9, 2, seed ^ 0x9E3779B97F4A7C15ULL);
            const float64 warpedHeight = sampleColumn(worldX + dx * settings._verticalWarp,
                                                      worldZ + dz * settings._verticalWarp,
                                                      1.0,
                                                      settings)._height;
            sd = lerpd(sd, warpedHeight - worldY, 1.0);
        }

        // Undercut notch centered at seaLevel with Gaussian half-height _notchHeight
        if (settings._notchDepth > 0.001)
        {
            const float64 dy = worldY - settings._seaLevel;
            const float64 sigma = std::max(0.25, settings._notchHeight);
            const float64 notch = std::exp(-(dy * dy) / (2.0 * sigma * sigma));
            sd -= settings._notchDepth * notch * (sculpt ? sculptMask : 0.0);
        }

        if (sculpt && settings._overhangStrength > 0.001 && std::abs(sd) < settings._overhangStrength * 2.5 + 8.0)
        {
            const float64 oh = iNoise::fbm3D(worldX * settings._overhangScale,
                                             worldY * settings._overhangScale * 0.7,
                                             worldZ * settings._overhangScale,
                                             3,
                                             seed ^ 0x517CC1B727220A95ULL);
            sd += oh * settings._overhangStrength * sculptMask;
        }

        if (hasCaves(settings))
        {
            const float64 depth = sd;
            float64 caveMask = 1.0;
            if (depth <= settings._caveMinDepth)
            {
                caveMask = 0.0;
            }
            else if (settings._caveDepthFade > 0.0)
            {
                caveMask *= smoothstep(settings._caveMinDepth, settings._caveMinDepth + settings._caveDepthFade, depth);
            }

            if (settings._caveMaxDepth > 0.0)
            {
                if (depth >= settings._caveMaxDepth)
                {
                    caveMask = 0.0;
                }
                else if (settings._caveDepthFade > 0.0)
                {
                    caveMask *= 1.0 - smoothstep(settings._caveMaxDepth - settings._caveDepthFade, settings._caveMaxDepth, depth);
                }
            }

            const float64 relativeHeight = worldY - settings._seaLevel;
            if (worldY <= settings._seaLevel + settings._caveMinHeightOffset)
            {
                caveMask = 0.0;
            }
            if (settings._caveMaxHeightOffset != 0.0 && relativeHeight >= settings._caveMaxHeightOffset)
            {
                caveMask = 0.0;
            }

            if (settings._caveEntranceStrength < 1.0)
            {
                constexpr float64 entranceSkin = 6.0;
                const float64 open = smoothstep(0.0, entranceSkin, depth);
                caveMask *= settings._caveEntranceStrength + (1.0 - settings._caveEntranceStrength) * open;
            }

            if (caveMask > 0.0)
            {
                const float64 cs = settings._caveScale;
                const float64 cy = worldY * cs * settings._caveVerticalStretch;
                const int32 octaves = static_cast<int32>(settings._caveOctaves);
                const uint64 caveSeed = seed + static_cast<uint64>(settings._caveSeedOffset);
                const float64 amount = settings._caveStrength * caveMask;

                if (settings._caveStyle == iVoxelTerrainCaveStyle::Spaghetti || settings._caveStyle == iVoxelTerrainCaveStyle::Both)
                {
                    const float64 c1 = iNoise::fbm3D(worldX * cs, cy, worldZ * cs, octaves, caveSeed ^ 0x94D049BB133111EBULL);
                    const float64 c2 = iNoise::fbm3D(worldX * cs + 31.7, cy - 14.3, worldZ * cs + 19.1, octaves, caveSeed ^ 0xBF58476D1CE4E5B9ULL);
                    const float64 tunnel = 1.0 - smoothstep(0.0, settings._caveWidth, std::sqrt(c1 * c1 + c2 * c2));
                    sd -= tunnel * amount * 10.0;
                }

                if (settings._caveStyle == iVoxelTerrainCaveStyle::Cheese || settings._caveStyle == iVoxelTerrainCaveStyle::Both)
                {
                    const float64 cheese = iNoise::fbm3D(worldX * cs + 57.3, cy + 21.9, worldZ * cs - 43.7, octaves, caveSeed ^ 0xD1B54A32D192ED03ULL);
                    // signed distance-like value, negative inside the cavern, scaled to world units
                    const float64 cheeseSd = (settings._caveThreshold - cheese) / cs;
                    const float64 carved = std::min(sd, cheeseSd);
                    sd = lerpd(sd, carved, std::min(1.0, amount));
                }
            }
        }

        return sd;
    }

    uint8 iVoxelTerrainGenerator::signedDensityToVoxel(float64 signedDensity, float64 voxelStep)
    {
        const float64 halfBand = std::max(1e-6, 2.0 * voxelStep);
        if (signedDensity >= halfBand)
        {
            return 255;
        }
        if (signedDensity <= -halfBand)
        {
            return 0;
        }

        const float64 t = (signedDensity + halfBand) / (2.0 * halfBand);
        const int32 encoded = static_cast<int32>(std::lround(t * 254.0)) + 1;
        return static_cast<uint8>(std::max(1, std::min(255, encoded)));
    }

    void iVoxelTerrainGenerator::generate(iVoxelBlockInfo *voxelBlockInfo)
    {
        generateInternal(voxelBlockInfo, nullptr);
    }

    void iVoxelTerrainGenerator::generateWithRegions(iVoxelBlockInfo *voxelBlockInfo,
                                                     const iVoxelTerrainRegionDelegate &regionDelegate)
    {
        generateInternal(voxelBlockInfo, &regionDelegate);
    }

    void iVoxelTerrainGenerator::generateInternal(iVoxelBlockInfo *voxelBlockInfo,
                                                  const iVoxelTerrainRegionDelegate *regionDelegate) const
    {
        if (_settings._shapeType != iVoxelShapeType::HeightField)
        {
            iVoxelShapeGenerator::generateBlock(voxelBlockInfo, _settings);
            return;
        }

        iVoxelData *voxelData = voxelBlockInfo->_voxelData;
        voxelData->initData(voxelBlockInfo->_size, voxelBlockInfo->_size, voxelBlockInfo->_size);
        voxelData->setClearValue(0);
        voxelData->clear();

        const int64 lodFactor = static_cast<int64>(1) << voxelBlockInfo->_lod;
        const float64 voxelStep = static_cast<float64>(lodFactor);
        const iaVector3I offset = voxelBlockInfo->_positionInLOD * (iVoxelBlock::VOXEL_BLOCK_SIZE * lodFactor);
        const iaVector3f &lodOffset = voxelBlockInfo->_lodOffset;

        const int64 width = voxelData->getWidth();
        const int64 height = voxelData->getHeight();
        const int64 depth = voxelData->getDepth();

        const float64 minBlockY = static_cast<float64>(offset._y + lodOffset._y);
        const float64 halfBand = 2.0 * voxelStep;

        bool hasSolid = false;
        bool hasAir = false;

        for (int64 x = 0; x < width; ++x)
        {
            const float64 worldX = static_cast<float64>(x * lodFactor + offset._x + lodOffset._x);
            for (int64 z = 0; z < depth; ++z)
            {
                const float64 worldZ = static_cast<float64>(z * lodFactor + offset._z + lodOffset._z);

                const iVoxelTerrainGeneratorSettings colSettings =
                    regionDelegate != nullptr ? (*regionDelegate)(worldX, worldZ) : _settings;

                iPerlinNoise *perlinPtr =
                    (regionDelegate == nullptr && colSettings._noiseMode == iVoxelTerrainNoiseMode::SimplePerlin)
                        ? &_perlinNoise
                        : nullptr;

                iVoxelTerrainColumnSample col;
                if (perlinPtr != nullptr)
                {
                    col = sampleColumnInternal(worldX, worldZ, voxelStep, colSettings, perlinPtr);
                }
                else
                {
                    col = sampleColumn(worldX, worldZ, voxelStep, colSettings);
                }

                const bool sculptCol = has3DSculpting(colSettings) &&
                                       (!colSettings._sculptOnlyCells || col._cellWallMask > 0.01 ||
                                        hasCaves(colSettings) || colSettings._verticalWarp > 0.001);

                if (!sculptCol)
                {
                    // Column fast path: fill solid pole in one RLE call, evaluate only the transition band
                    const int64 solidEndY = static_cast<int64>(std::floor((col._height - halfBand - minBlockY) / voxelStep));
                    const int64 transEndY = static_cast<int64>(std::ceil((col._height + halfBand - minBlockY) / voxelStep));

                    if (solidEndY >= height - 1)
                    {
                        voxelData->setVoxelPole(iaVector3I(x, 0, z), height, 255);
                        hasSolid = true;
                        continue;
                    }

                    if (transEndY < 0)
                    {
                        hasAir = true;
                        continue;
                    }

                    if (solidEndY >= 0)
                    {
                        voxelData->setVoxelPole(iaVector3I(x, 0, z), solidEndY + 1, 255);
                        hasSolid = true;
                    }

                    const int64 yStart = std::max<int64>(0, solidEndY + 1);
                    const int64 yEnd = std::min<int64>(height - 1, transEndY);
                    for (int64 y = yStart; y <= yEnd; ++y)
                    {
                        const float64 worldY = minBlockY + static_cast<float64>(y) * voxelStep;
                        const uint8 density = signedDensityToVoxel(col._height - worldY, voxelStep);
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

                    if (yEnd < height - 1)
                    {
                        hasAir = true;
                    }
                }
                else
                {
                    // 3D sculpted column with conservative vertical band skip
                    const float64 maxAdd = colSettings._overhangStrength;
                    const float64 maxCarve = colSettings._overhangStrength + colSettings._notchDepth + colSettings._caveStrength * 10.0;
                    const bool verticalWarp = colSettings._verticalWarp > 0.001;
                    const bool caves = hasCaves(colSettings);

                    int64 topBoundY = static_cast<int64>(std::ceil((col._height + maxAdd + halfBand - minBlockY) / voxelStep));
                    if (verticalWarp)
                    {
                        topBoundY = height - 1;
                    }
                    if (topBoundY < 0)
                    {
                        hasAir = true;
                        continue;
                    }

                    int64 yStart = 0;
                    const bool deepCaves = caves && colSettings._caveMaxDepth <= 0.0;
                    if (!deepCaves && !verticalWarp)
                    {
                        const float64 notchLow = colSettings._notchDepth > 0.001
                                                     ? (colSettings._seaLevel - 4.0 * colSettings._notchHeight)
                                                     : col._height;
                        float64 lowestSculpt = std::min(col._height - maxCarve, notchLow);
                        if (caves)
                        {
                            const float64 caveLow = std::max(col._height - colSettings._caveMaxDepth - colSettings._caveDepthFade,
                                                             colSettings._seaLevel + colSettings._caveMinHeightOffset);
                            lowestSculpt = std::min(lowestSculpt, caveLow);
                        }
                        lowestSculpt -= halfBand;
                        const int64 solidEndY = static_cast<int64>(std::floor((lowestSculpt - minBlockY) / voxelStep));
                        if (solidEndY >= height - 1)
                        {
                            voxelData->setVoxelPole(iaVector3I(x, 0, z), height, 255);
                            hasSolid = true;
                            continue;
                        }
                        if (solidEndY >= 0)
                        {
                            voxelData->setVoxelPole(iaVector3I(x, 0, z), solidEndY + 1, 255);
                            hasSolid = true;
                            yStart = solidEndY + 1;
                        }
                    }

                    const int64 yEnd = std::min<int64>(height - 1, topBoundY);
                    for (int64 y = yStart; y <= yEnd; ++y)
                    {
                        const float64 worldY = minBlockY + static_cast<float64>(y) * voxelStep;
                        const float64 sd = sampleSignedDensity(worldX, worldY, worldZ, col, colSettings);
                        const uint8 density = signedDensityToVoxel(sd, voxelStep);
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

                    if (yEnd < height - 1)
                    {
                        hasAir = true;
                    }
                }
            }
        }

        voxelBlockInfo->_transition = hasSolid && hasAir;
    }

} // namespace igor
