// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/simulation/iOceanSimulation.h>

#include <igor/resources/mesh/iMeshBuilder.h>

#include <algorithm>
#include <cmath>
#include <random>

namespace igor
{
    static constexpr float64 GRAVITY = 9.81;
    static constexpr float64 TWO_PI = 6.28318530717958647692;

    static uint32 sanitizePowerOfTwo(uint32 n)
    {
        uint32 p = 8;
        while (p < n && p < 512)
        {
            p <<= 1;
        }
        return p;
    }

    iOceanSimulation::iOceanSimulation(const iOceanParameters &parameters)
        : _parameters(parameters)
    {
        _parameters._resolution = sanitizePowerOfTwo(_parameters._resolution);
        rebuildSpectrum();
    }

    void iOceanSimulation::setParameters(const iOceanParameters &parameters)
    {
        _parameters = parameters;
        _parameters._resolution = sanitizePowerOfTwo(_parameters._resolution);
        rebuildSpectrum();
    }

    const iOceanParameters &iOceanSimulation::getParameters() const
    {
        return _parameters;
    }

    float64 iOceanSimulation::jonswapSpectrum(float64 omega, float64 windSpeed, float64 fetch)
    {
        if (omega <= 1e-6 || windSpeed <= 1e-4 || fetch <= 1.0)
        {
            return 0.0;
        }

        // JONSWAP frequency spectrum:
        // alpha = 0.076 * (g * F / U^2)^(-0.22)
        // omega_p = 22 * (g^2 / (U * F))^(1/3)
        // S(w) = (alpha * g^2 / w^5) * exp(-1.25 * (w_p / w)^4) * gamma^r
        const float64 dimensionlessFetch = (GRAVITY * fetch) / (windSpeed * windSpeed);
        const float64 alpha = 0.076 * std::pow(dimensionlessFetch, -0.22);
        const float64 omegaP = 22.0 * std::pow((GRAVITY * GRAVITY) / (windSpeed * fetch), 1.0 / 3.0);
        const float64 sigma = (omega <= omegaP) ? 0.07 : 0.09;
        const float64 diff = (omega - omegaP) / (sigma * omegaP);
        const float64 r = std::exp(-0.5 * diff * diff);
        const float64 gamma = 3.3;

        const float64 ratio = omegaP / omega;
        const float64 ratio4 = ratio * ratio * ratio * ratio;
        const float64 omega5 = omega * omega * omega * omega * omega;

        return (alpha * GRAVITY * GRAVITY / omega5) * std::exp(-1.25 * ratio4) * std::pow(gamma, r);
    }

    float64 iOceanSimulation::tmaDepthFactor(float64 omega, float64 depth)
    {
        if (depth <= 1e-4)
        {
            return 0.0;
        }

        // Kitaigorodskii / TMA finite-depth attenuation factor
        const float64 omegaH = omega * std::sqrt(depth / GRAVITY);
        if (omegaH <= 1.0)
        {
            return 0.5 * omegaH * omegaH;
        }
        if (omegaH < 2.0)
        {
            const float64 d = 2.0 - omegaH;
            return 1.0 - 0.5 * d * d;
        }
        return 1.0;
    }

    void iOceanSimulation::fft1D(std::vector<std::complex<float64>> &data, bool inverse)
    {
        // Iterative in-place radix-2 Cooley-Tukey FFT with bit-reversal permutation
        const uint32 n = static_cast<uint32>(data.size());
        if (n <= 1)
        {
            return;
        }

        for (uint32 i = 1, j = 0; i < n; ++i)
        {
            uint32 bit = n >> 1;
            for (; j & bit; bit >>= 1)
            {
                j ^= bit;
            }
            j ^= bit;
            if (i < j)
            {
                std::swap(data[i], data[j]);
            }
        }

        const float64 sign = inverse ? 1.0 : -1.0;
        for (uint32 len = 2; len <= n; len <<= 1)
        {
            const float64 angle = sign * TWO_PI / static_cast<float64>(len);
            const std::complex<float64> wLen(std::cos(angle), std::sin(angle));

            for (uint32 i = 0; i < n; i += len)
            {
                std::complex<float64> w(1.0, 0.0);
                const uint32 halfLen = len >> 1;
                for (uint32 j = 0; j < halfLen; ++j)
                {
                    const std::complex<float64> u = data[i + j];
                    const std::complex<float64> v = data[i + j + halfLen] * w;
                    data[i + j] = u + v;
                    data[i + j + halfLen] = u - v;
                    w *= wLen;
                }
            }
        }

        if (inverse)
        {
            const float64 invN = 1.0 / static_cast<float64>(n);
            for (auto &c : data)
            {
                c *= invN;
            }
        }
    }

    void iOceanSimulation::fft2D(std::vector<std::complex<float64>> &data, uint32 n, bool inverse)
    {
        std::vector<std::complex<float64>> line(n);

        for (uint32 row = 0; row < n; ++row)
        {
            const uint32 offset = row * n;
            for (uint32 col = 0; col < n; ++col)
            {
                line[col] = data[offset + col];
            }
            fft1D(line, inverse);
            for (uint32 col = 0; col < n; ++col)
            {
                data[offset + col] = line[col];
            }
        }

        for (uint32 col = 0; col < n; ++col)
        {
            for (uint32 row = 0; row < n; ++row)
            {
                line[row] = data[row * n + col];
            }
            fft1D(line, inverse);
            for (uint32 row = 0; row < n; ++row)
            {
                data[row * n + col] = line[row];
            }
        }
    }

    void iOceanSimulation::rebuildSpectrum()
    {
        const uint32 n = _parameters._resolution;
        const uint32 count = n * n;

        _h0.assign(count, std::complex<float64>(0.0, 0.0));
        _h0Conj.assign(count, std::complex<float64>(0.0, 0.0));
        _omega.assign(count, 0.0);
        _fftHeight.assign(count, std::complex<float64>(0.0, 0.0));
        _fftDispX.assign(count, std::complex<float64>(0.0, 0.0));
        _fftDispZ.assign(count, std::complex<float64>(0.0, 0.0));
        _fftSlopeX.assign(count, std::complex<float64>(0.0, 0.0));
        _fftSlopeZ.assign(count, std::complex<float64>(0.0, 0.0));
        _displacements.assign(count, iaVector3d());
        _normals.assign(count, iaVector3d(0.0, 1.0, 0.0));
        _foam.assign(count, 0.0);

        const float64 L = std::max(_parameters._patchSize, 1.0);
        const float64 dk = TWO_PI / L;
        const float64 dkxdkz = dk * dk;
        const float64 depth = std::max(_parameters._depth, 0.1);
        const float64 windCos = std::cos(_parameters._windDirection);
        const float64 windSin = std::sin(_parameters._windDirection);

        std::mt19937 rng(_parameters._seed);
        std::normal_distribution<float64> normalDist(0.0, 1.0);

        const int32 halfN = static_cast<int32>(n / 2);
        for (uint32 m = 0; m < n; ++m)
        {
            const int32 mz = static_cast<int32>(m) - halfN;
            const float64 kz = mz * dk;

            for (uint32 l = 0; l < n; ++l)
            {
                const int32 lx = static_cast<int32>(l) - halfN;
                const float64 kx = lx * dk;
                const float64 k = std::sqrt(kx * kx + kz * kz);
                const uint32 idx = m * n + l;

                if (k < 1e-6)
                {
                    _omega[idx] = 0.0;
                    _h0[idx] = std::complex<float64>(0.0, 0.0);
                    continue;
                }

                // Finite-depth dispersion relation omega^2 = g * k * tanh(k * h)
                const float64 kh = std::min(k * depth, 50.0);
                const float64 tanhKH = std::tanh(kh);
                const float64 omega = std::sqrt(GRAVITY * k * tanhKH);
                _omega[idx] = omega;

                const float64 coshKH = std::cosh(kh);
                const float64 sech2KH = 1.0 / (coshKH * coshKH);
                const float64 dOmegaDk = (GRAVITY / (2.0 * omega)) * (tanhKH + kh * sech2KH);

                const float64 sJonswap = jonswapSpectrum(omega, _parameters._windSpeed, _parameters._fetch);
                const float64 phiTma = tmaDepthFactor(omega, depth);

                const float64 kDotW = (kx * windCos + kz * windSin) / k;
                const float64 dirFactor = (kDotW > 0.0) ? (0.1 + 0.9 * kDotW * kDotW) : 0.05;

                const float64 spectrum = sJonswap * phiTma * (dOmegaDk / k) * dirFactor * dkxdkz;
                const float64 amp = _parameters._amplitudeScale * std::sqrt(std::max(spectrum, 0.0) * 0.5);

                const float64 xiR = normalDist(rng);
                const float64 xiI = normalDist(rng);
                _h0[idx] = std::complex<float64>(xiR * amp, xiI * amp);
            }
        }

        for (uint32 m = 0; m < n; ++m)
        {
            const uint32 mNeg = (n - m) % n;
            for (uint32 l = 0; l < n; ++l)
            {
                const uint32 lNeg = (n - l) % n;
                _h0Conj[m * n + l] = std::conj(_h0[mNeg * n + lNeg]);
            }
        }
    }

    void iOceanSimulation::update(float64 timeSeconds)
    {
        const uint32 n = _parameters._resolution;
        const float64 L = std::max(_parameters._patchSize, 1.0);
        const float64 dk = TWO_PI / L;
        const int32 halfN = static_cast<int32>(n / 2);

        for (uint32 m = 0; m < n; ++m)
        {
            const float64 kz = (static_cast<int32>(m) - halfN) * dk;
            for (uint32 l = 0; l < n; ++l)
            {
                const float64 kx = (static_cast<int32>(l) - halfN) * dk;
                const uint32 idx = m * n + l;
                const float64 w = _omega[idx] * timeSeconds;
                const std::complex<float64> expPos(std::cos(w), std::sin(w));
                const std::complex<float64> expNeg(expPos.real(), -expPos.imag());

                const std::complex<float64> hTilde = _h0[idx] * expPos + _h0Conj[idx] * expNeg;
                _fftHeight[idx] = hTilde;

                const float64 k = std::sqrt(kx * kx + kz * kz);
                if (k > 1e-6)
                {
                    _fftDispX[idx] = std::complex<float64>(0.0, -kx / k) * hTilde;
                    _fftDispZ[idx] = std::complex<float64>(0.0, -kz / k) * hTilde;
                    _fftSlopeX[idx] = std::complex<float64>(0.0, kx) * hTilde;
                    _fftSlopeZ[idx] = std::complex<float64>(0.0, kz) * hTilde;
                }
                else
                {
                    _fftDispX[idx] = std::complex<float64>(0.0, 0.0);
                    _fftDispZ[idx] = std::complex<float64>(0.0, 0.0);
                    _fftSlopeX[idx] = std::complex<float64>(0.0, 0.0);
                    _fftSlopeZ[idx] = std::complex<float64>(0.0, 0.0);
                }
            }
        }

        fft2D(_fftHeight, n, true);
        fft2D(_fftDispX, n, true);
        fft2D(_fftDispZ, n, true);
        fft2D(_fftSlopeX, n, true);
        fft2D(_fftSlopeZ, n, true);

        const float64 scaleN2 = static_cast<float64>(n * n);
        float64 maxAbsDisp = 1.0;

        for (uint32 m = 0; m < n; ++m)
        {
            for (uint32 l = 0; l < n; ++l)
            {
                const uint32 idx = m * n + l;
                const float64 sign = ((l + m) & 1) ? -1.0 : 1.0;
                const float64 factor = sign * scaleN2;

                const float64 dy = _fftHeight[idx].real() * factor;
                const float64 dx = _fftDispX[idx].real() * factor * _parameters._choppiness;
                const float64 dz = _fftDispZ[idx].real() * factor * _parameters._choppiness;
                _displacements[idx].set(dx, dy, dz);

                maxAbsDisp = std::max({maxAbsDisp, std::abs(dx), std::abs(dy), std::abs(dz)});

                const float64 sx = _fftSlopeX[idx].real() * factor;
                const float64 sz = _fftSlopeZ[idx].real() * factor;
                iaVector3d normal(-sx, 1.0, -sz);
                normal.normalize();
                _normals[idx] = normal;

                const float64 steepness = std::sqrt(sx * sx + sz * sz);
                _foam[idx] = std::clamp((steepness - 0.35) * 1.5, 0.0, 1.0);
            }
        }

        _displacementRange = std::max(maxAbsDisp * 1.1, 1.0);
    }

    const std::vector<iaVector3d> &iOceanSimulation::getDisplacements() const
    {
        return _displacements;
    }

    const std::vector<iaVector3d> &iOceanSimulation::getNormals() const
    {
        return _normals;
    }

    const std::vector<float64> &iOceanSimulation::getFoam() const
    {
        return _foam;
    }

    float64 iOceanSimulation::getDisplacementEncodingRange() const
    {
        return _displacementRange;
    }

    iPixmapPtr iOceanSimulation::createDisplacementPixmap() const
    {
        const uint32 n = _parameters._resolution;
        iPixmapPtr pixmap = iPixmap::createPixmap(n, n, iColorFormat::RGBA);
        const float64 invRange = 0.5 / _displacementRange;

        for (uint32 y = 0; y < n; ++y)
        {
            for (uint32 x = 0; x < n; ++x)
            {
                const iaVector3d &d = _displacements[y * n + x];
                const uint8 r = static_cast<uint8>(std::clamp((d._x * invRange + 0.5) * 255.0, 0.0, 255.0));
                const uint8 g = static_cast<uint8>(std::clamp((d._y * invRange + 0.5) * 255.0, 0.0, 255.0));
                const uint8 b = static_cast<uint8>(std::clamp((d._z * invRange + 0.5) * 255.0, 0.0, 255.0));
                pixmap->setPixel(x, y, iaColor4c(r, g, b, 255));
            }
        }

        return pixmap;
    }

    iPixmapPtr iOceanSimulation::createNormalFoamPixmap() const
    {
        const uint32 n = _parameters._resolution;
        iPixmapPtr pixmap = iPixmap::createPixmap(n, n, iColorFormat::RGBA);

        for (uint32 y = 0; y < n; ++y)
        {
            for (uint32 x = 0; x < n; ++x)
            {
                const iaVector3d &norm = _normals[y * n + x];
                const uint8 r = static_cast<uint8>(std::clamp((norm._x * 0.5 + 0.5) * 255.0, 0.0, 255.0));
                const uint8 g = static_cast<uint8>(std::clamp((norm._y * 0.5 + 0.5) * 255.0, 0.0, 255.0));
                const uint8 b = static_cast<uint8>(std::clamp((norm._z * 0.5 + 0.5) * 255.0, 0.0, 255.0));
                const uint8 a = static_cast<uint8>(std::clamp(_foam[y * n + x] * 255.0, 0.0, 255.0));
                pixmap->setPixel(x, y, iaColor4c(r, g, b, a));
            }
        }

        return pixmap;
    }

    float64 iOceanSimulation::sampleHeight(float64 worldX, float64 worldZ) const
    {
        const uint32 n = _parameters._resolution;
        const float64 L = std::max(_parameters._patchSize, 1.0);

        float64 u = std::fmod(worldX / L, 1.0);
        if (u < 0.0)
        {
            u += 1.0;
        }
        float64 v = std::fmod(worldZ / L, 1.0);
        if (v < 0.0)
        {
            v += 1.0;
        }

        const float64 fx = u * n;
        const float64 fz = v * n;
        const uint32 x0 = static_cast<uint32>(fx) % n;
        const uint32 z0 = static_cast<uint32>(fz) % n;
        const uint32 x1 = (x0 + 1) % n;
        const uint32 z1 = (z0 + 1) % n;
        const float64 tx = fx - std::floor(fx);
        const float64 tz = fz - std::floor(fz);

        const float64 h00 = _displacements[z0 * n + x0]._y;
        const float64 h10 = _displacements[z0 * n + x1]._y;
        const float64 h01 = _displacements[z1 * n + x0]._y;
        const float64 h11 = _displacements[z1 * n + x1]._y;

        const float64 h0 = h00 + (h10 - h00) * tx;
        const float64 h1 = h01 + (h11 - h01) * tx;
        return h0 + (h1 - h0) * tz;
    }

    iMeshPtr iOceanSimulation::buildRadialDiscMesh(float64 radius, uint32 rings, uint32 segments, float64 radialExponent)
    {
        /*
            Concentric radial LOD disc topology (XZ plane):

                 ring r+1:   v(r+1,s) ---- v(r+1,s+1)
                               |  \          |
                               |    \        |
                 ring r:     v(r,s)   ---- v(r,s+1)

            Center vertex 0 fans into ring 1; subsequent rings use quad strips
            with exponential radius spacing r_i = R * (i / rings)^radialExponent so mesh
            density is highest near the camera and smoothly coarser at distance.
        */
        const uint32 safeRings = std::max(rings, 2u);
        const uint32 safeSegments = std::max(segments, 8u);
        const float64 safeExponent = std::isfinite(radialExponent) ? std::max(1.0, radialExponent) : 2.5;

        iMeshBuilder builder;
        builder.setJoinVertices(false);

        const uint32 centerIdx = builder.addVertex(iaVector3f(0.0f, 0.0f, 0.0f));
        builder.setNormal(centerIdx, iaVector3f(0.0f, 1.0f, 0.0f));
        builder.setTexCoord(centerIdx, iaVector2f(0.0f, 0.0f), 0);

        for (uint32 r = 1; r <= safeRings; ++r)
        {
            const float64 t = static_cast<float64>(r) / static_cast<float64>(safeRings);
            const float64 ringRadius = radius * std::pow(t, safeExponent);

            for (uint32 s = 0; s < safeSegments; ++s)
            {
                const float64 angle = TWO_PI * static_cast<float64>(s) / static_cast<float64>(safeSegments);
                const float32 x = static_cast<float32>(ringRadius * std::cos(angle));
                const float32 z = static_cast<float32>(ringRadius * std::sin(angle));

                const uint32 vIdx = builder.addVertex(iaVector3f(x, 0.0f, z));
                builder.setNormal(vIdx, iaVector3f(0.0f, 1.0f, 0.0f));
                builder.setTexCoord(vIdx, iaVector2f(x, z), 0);
            }
        }

        for (uint32 s = 0; s < safeSegments; ++s)
        {
            const uint32 nextS = (s + 1) % safeSegments;
            builder.addTriangle(centerIdx, 1 + nextS, 1 + s);
        }

        for (uint32 r = 1; r < safeRings; ++r)
        {
            const uint32 innerStart = 1 + (r - 1) * safeSegments;
            const uint32 outerStart = 1 + r * safeSegments;

            for (uint32 s = 0; s < safeSegments; ++s)
            {
                const uint32 nextS = (s + 1) % safeSegments;
                const uint32 i0 = innerStart + s;
                const uint32 i1 = innerStart + nextS;
                const uint32 o0 = outerStart + s;
                const uint32 o1 = outerStart + nextS;

                builder.addTriangle(i0, o1, o0);
                builder.addTriangle(i0, i1, o1);
            }
        }

        return builder.createMesh();
    }
}
