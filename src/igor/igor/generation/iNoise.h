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

#ifndef IGOR_NOISE_H
#define IGOR_NOISE_H

#include <igor/iDefines.h>

namespace igor
{

    /*! 2D noise sample with analytic partial derivatives
     */
    struct IGOR_API iNoiseSample2
    {
        /*! noise value, roughly in [-1, 1]
         */
        float64 _value = 0.0;

        /*! partial derivative with respect to x
         */
        float64 _dx = 0.0;

        /*! partial derivative with respect to z
         */
        float64 _dz = 0.0;
    };

    /*! 2D Worley (cellular) noise sample
     */
    struct IGOR_API iWorleySample2
    {
        /*! distance to nearest feature point
         */
        float64 _f1 = 0.0;

        /*! distance to second nearest feature point
         */
        float64 _f2 = 0.0;

        /*! first deterministic hash of the nearest cell in [0, 1)
         */
        float64 _cellHash = 0.0;

        /*! second deterministic hash of the nearest cell in [0, 1)
         */
        float64 _cellHash2 = 0.0;

        /*! third deterministic hash of the nearest cell in [0, 1)
         */
        float64 _cellHash3 = 0.0;

        /*! sample x minus nearest feature point x
         */
        float64 _dx = 0.0;

        /*! sample z minus nearest feature point z
         */
        float64 _dz = 0.0;
    };

    /*! stateless, seeded noise functions

    Thread-safe double-precision gradient and cellular noise with no permutation table
    and no repeat period.
    */
    class IGOR_API iNoise
    {
    public:
        /*! hashes 2D integer lattice coordinates with a seed

        param x integer x coordinate
        param z integer z coordinate
        param seed noise seed
        eturns 64-bit hash value
        */
        static uint64 hash2D(int64 x, int64 z, uint64 seed);

        /*! hashes 3D integer lattice coordinates with a seed

        param x integer x coordinate
        param y integer y coordinate
        param z integer z coordinate
        param seed noise seed
        eturns 64-bit hash value
        */
        static uint64 hash3D(int64 x, int64 y, int64 z, uint64 seed);

        /*! maps a 64-bit hash value uniformly to [0, 1)

        param hash the hash value
        eturns value in [0, 1)
        */
        static float64 hashToUnit(uint64 hash);

        /*! evaluates 2D gradient noise with exact analytic derivatives

        param x x coordinate
        param z z coordinate
        param seed noise seed
        eturns noise value and partial derivatives
        */
        static iNoiseSample2 gradient2D(float64 x, float64 z, uint64 seed);

        /*! evaluates 3D gradient noise

        param x x coordinate
        param y y coordinate
        param z z coordinate
        param seed noise seed
        eturns noise value, roughly in [-1, 1]
        */
        static float64 gradient3D(float64 x, float64 y, float64 z, uint64 seed);

        /*! evaluates 3D fractional Brownian motion using gradient3D

        param x x coordinate
        param y y coordinate
        param z z coordinate
        param octaves number of octaves
        param seed noise seed
        eturns normalized fBm value
        */
        static float64 fbm3D(float64 x, float64 y, float64 z, int32 octaves, uint64 seed);

        /*! evaluates 2D Worley (cellular) noise

        param x x coordinate in cell space
        param z z coordinate in cell space
        param jitter feature point jitter within each cell in [0, 1]
        param seed noise seed
        eturns nearest and second-nearest feature distances and cell hashes
        */
        static iWorleySample2 worley2D(float64 x, float64 z, float64 jitter, uint64 seed);
    };

} // namespace igor

#endif // IGOR_NOISE_H
