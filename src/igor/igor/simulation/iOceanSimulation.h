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

#ifndef IGOR_OCEAN_SIMULATION_H
#define IGOR_OCEAN_SIMULATION_H

#include <igor/resources/mesh/iMesh.h>
#include <igor/resources/texture/iPixmap.h>

#include <iaux/math/iaVector3.h>
using namespace iaux;

#include <complex>
#include <vector>

namespace igor
{
    /*! physical and numerical parameters for the Tessendorf FFT ocean simulation
     */
    struct iOceanParameters
    {
        /*! FFT grid resolution per axis (must be a power of two, e.g. 64, 128, 256)
         */
        uint32 _resolution = 64;

        /*! physical tiling length of one ocean patch in meters
         */
        float64 _patchSize = 200.0;

        /*! wind speed at 10 m height in m/s
         */
        float64 _windSpeed = 12.0;

        /*! wind propagation direction in radians in the XZ plane
         */
        float64 _windDirection = 0.0;

        /*! wind fetch distance in meters for the JONSWAP spectrum
         */
        float64 _fetch = 100000.0;

        /*! water depth in meters for TMA depth attenuation and dispersion
         */
        float64 _depth = 50.0;

        /*! horizontal displacement choppiness multiplier
         */
        float64 _choppiness = 1.2;

        /*! overall wave amplitude scale multiplier
         */
        float64 _amplitudeScale = 1.0;

        /*! random seed for initial Gaussian spectrum realization
         */
        uint32 _seed = 1337;
    };

    /*! Tessendorf FFT ocean surface simulation with a JONSWAP/TMA wave spectrum
     */
    class IGOR_API iOceanSimulation
    {
    public:
        /*! ctor with ocean parameters

        \param parameters simulation configuration
        */
        iOceanSimulation(const iOceanParameters &parameters = iOceanParameters());

        /*! updates ocean parameters and rebuilds initial wave spectrum

        \param parameters new simulation configuration
        */
        void setParameters(const iOceanParameters &parameters);

        /*! \returns current simulation parameters
         */
        const iOceanParameters &getParameters() const;

        /*! advances simulation to given absolute time in seconds

        \param timeSeconds simulation time in seconds
        */
        void update(float64 timeSeconds);

        /*! \returns grid of 3D vertex displacements (size resolution * resolution)
         */
        const std::vector<iaVector3d> &getDisplacements() const;

        /*! \returns grid of unit surface normals (size resolution * resolution)
         */
        const std::vector<iaVector3d> &getNormals() const;

        /*! \returns grid of crest foam intensities in [0, 1]
         */
        const std::vector<float64> &getFoam() const;

        /*! \returns maximum absolute displacement component used for 8-bit texture encoding
         */
        float64 getDisplacementEncodingRange() const;

        /*! packs current displacements into an RGBA8 pixmap (RGB = xyz mapped from [-range, +range] to [0, 255])

        \returns displacement pixmap
        */
        iPixmapPtr createDisplacementPixmap() const;

        /*! packs current normals and foam into an RGBA8 pixmap (RGB = normal * 0.5 + 0.5, A = foam)

        \returns normal and foam pixmap
        */
        iPixmapPtr createNormalFoamPixmap() const;

        /*! bilinearly samples wave elevation at given world XZ coordinates

        samples the displacement field directly at the undisplaced coordinates;
        use sampleSurfaceDisplacement to account for horizontal chop

        \param worldX world X coordinate
        \param worldZ world Z coordinate
        \returns wave height offset in meters
        */
        float64 sampleHeight(float64 worldX, float64 worldZ) const;

        /*! samples the displacement of the visible ocean surface at given world XZ coordinates

        inverts the horizontal chop displacement with a fixed number of Newton iterations
        to find the undisplaced point whose displaced position matches the given coordinates.
        With zero choppiness the height is sampled directly and the horizontal components are zero

        \param worldX world X coordinate of the visible surface
        \param worldZ world Z coordinate of the visible surface
        \returns displacement offset in meters
        */
        iaVector3d sampleSurfaceDisplacement(float64 worldX, float64 worldZ) const;

        /*! evaluates the JONSWAP frequency spectrum S(omega)

        \param omega angular frequency in rad/s
        \param windSpeed wind speed in m/s
        \param fetch fetch distance in meters
        \returns spectral energy density
        */
        static float64 jonswapSpectrum(float64 omega, float64 windSpeed, float64 fetch);

        /*! evaluates the TMA finite-depth attenuation factor Phi(omega, depth)

        \param omega angular frequency in rad/s
        \param depth water depth in meters
        \returns attenuation factor in [0, 1]
        */
        static float64 tmaDepthFactor(float64 omega, float64 depth);

        /*! in-place 1D radix-2 Cooley-Tukey FFT

        \param data complex vector whose length must be a power of two
        \param inverse if true computes the inverse FFT (divided by N)
        */
        static void fft1D(std::vector<std::complex<float64>> &data, bool inverse);

        /*! in-place 2D radix-2 Cooley-Tukey FFT on an N x N complex grid

        \param data row-major complex grid of size N * N
        \param n grid dimension per axis (must be a power of two)
        \param inverse if true computes the inverse 2D FFT (divided by N * N)
        */
        static void fft2D(std::vector<std::complex<float64>> &data, uint32 n, bool inverse);

        /*! builds a concentric radial LOD disc mesh centered at origin in the XZ plane

        \param radius outer disc radius in meters
        \param rings number of concentric rings
        \param segments number of angular segments per ring
        \param radialExponent exponent of ring distribution r_i = radius * (i / rings)^radialExponent;
        values below 1 are clamped to 1, non-finite values use the default 2.5
        \returns generated disc mesh
        */
        static iMeshPtr buildRadialDiscMesh(float64 radius = 1000.0, uint32 rings = 48, uint32 segments = 64, float64 radialExponent = 2.5);

    private:
        /*! active ocean parameters
         */
        iOceanParameters _parameters;

        /*! initial complex spectrum h0(k)
         */
        std::vector<std::complex<float64>> _h0;

        /*! conjugate initial spectrum h0*(-k)
         */
        std::vector<std::complex<float64>> _h0Conj;

        /*! angular frequencies omega(k)
         */
        std::vector<float64> _omega;

        /*! reusable complex FFT buffers
         */
        std::vector<std::complex<float64>> _fftHeight;
        std::vector<std::complex<float64>> _fftDispX;
        std::vector<std::complex<float64>> _fftDispZ;
        std::vector<std::complex<float64>> _fftSlopeX;
        std::vector<std::complex<float64>> _fftSlopeZ;

        /*! output displacement field
         */
        std::vector<iaVector3d> _displacements;

        /*! output normal field
         */
        std::vector<iaVector3d> _normals;

        /*! output foam field
         */
        std::vector<float64> _foam;

        /*! encoding range for displacement texture packing
         */
        float64 _displacementRange = 10.0;

        /*! rebuilds initial Fourier spectrum h0(k) and dispersion table
         */
        void rebuildSpectrum();
    };
}

#endif // IGOR_OCEAN_SIMULATION_H
