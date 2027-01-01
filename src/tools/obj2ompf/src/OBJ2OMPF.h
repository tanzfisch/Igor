//
//   ______                                |\___/|  /\___/\
//  /\__  _\                               )     (  )     (
//  \/_/\ \/       __      ___    _ __    =\     /==\     /=
//     \ \ \     /'_ `\   / __`\ /\`'__\    )   (    )   (
//      \_\ \__ /\ \L\ \ /\ \L\ \\ \ \/    /     \   /   \
//      /\_____\\ \____ \\ \____/ \ \_\   |       | /     \
//  ____\/_____/_\/___L\ \\/___/___\/_/____\__  _/__\__ __/________________
//                 /\____/                   ( (       ))
//                 \_/__/                     ) )     ((
//                                           (_(       \)
//    (c) Copyright 2012-2026 by Martin A. Loga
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

#ifndef __OBJ2OMPF__
#define __OBJ2OMPF__

#include <igor/igor.h>
using namespace igor;

/*! obj to ompf converter
 */
class OBJ2OMPF
{
public:
    /*! converts obj (wavefront) file into an ompf file

    \param argc argument count
    \param argv argument values
    */
    void convert(int argc, char *argv[]);

private:
    /*! parses command line arguments

    \param argc argument count
    \param argv argument values
    \returns true if arguments are valid
    */
    bool analyzeParam(int argc, char *argv[]);

    /*! if true vertices will be joined
     */
    bool _joinVertexes = true;

    /*! source file name
     */
    iaString _src;

    /*! output/destination file name
     */
    iaString _dst;
};

#endif
