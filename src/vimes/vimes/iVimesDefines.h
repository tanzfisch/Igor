//
//   ______                                |\___/|  /\___/\
//  /\__  _\                               )     (  )     (
//  \/_/\ \/       __      ___    _ __    =\     /==\     /=
//     \ \ \     /'_ `\   / __`\ /\`'__\    )   (    )   (
//      \_\ \__ /\ \L\ \ /\ \L\ \\ \ \/    /     \   /   \
//      /\_____\\ \____ \\ \____/ \ \_\   |       | /     \
//  ____\/_____/_\/___L\ \\/___/___\/_/____\__  _/__\__ __/________________
//                 /\____/                   ( (       ))
//                 \/__/                      ) )     ((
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

#ifndef IGOR_VIMES_DEFINES_H
#define IGOR_VIMES_DEFINES_H

#include <iaux/data/iaString.h>
#include <string>
using namespace iaux;

#define VIMES_API

namespace igor
{
    /*! severity level of a Vimes inspection finding
     */
    enum class iVimesSeverity
    {
        Info,
        Warning,
        Error
    };

    /*! identifier of each Vimes mesh inspection check
     */
    enum class iVimesCheckID
    {
        InwardFaces,
        NormalWindingMismatch,
        OpenEdges,
        NonManifoldEdges,
        DegenerateTriangles,
        FloatingParts,
        MirroredUVs
    };

    /*! convention used when checking UV-space triangle winding against 3D winding

    Igor flips OBJ V coordinates on import (top-down V=0 at top, V=1 at bottom),
    which gives front-facing CCW triangles a negative 2D UV cross product.
    ExpectedNegative flags positive UV cross products as mirrored.
    ExpectedPositive flags negative UV cross products as mirrored.
    MixedOnly flags mirrored triangles only when a part contains both signs,
    reporting the minority sign.
    */
    enum class iVimesUVMirrorMode
    {
        ExpectedNegative,
        ExpectedPositive,
        MixedOnly
    };

    /*! converts a check ID to its canonical snake_case string identifier

    param checkID the check ID to convert
    eturns string identifier for the check
    */
    VIMES_API const char *vimesCheckIDToString(iVimesCheckID checkID);

    /*! parses a check ID from its string identifier

    param name the string identifier to parse
    param[out] outCheckID parsed check ID on success
    eturns true if name matched a known check ID
    */
    VIMES_API bool vimesCheckIDFromString(const iaString &name, iVimesCheckID &outCheckID);

    /*! converts a severity to its lowercase string representation

    param severity the severity to convert
    eturns string name ("info", "warning", or "error")
    */
    VIMES_API const char *vimesSeverityToString(iVimesSeverity severity);

    /*! parses a severity from its string representation

    param name the string name to parse
    param[out] outSeverity parsed severity on success
    eturns true if name matched a known severity
    */
    VIMES_API bool vimesSeverityFromString(const iaString &name, iVimesSeverity &outSeverity);

    /*! converts a UV mirror mode to its string representation

    param mode the mode to convert
    eturns string name
    */
    VIMES_API const char *vimesUVMirrorModeToString(iVimesUVMirrorMode mode);

    /*! parses a UV mirror mode from its string representation

    param name the string name to parse
    param[out] outMode parsed mode on success
    eturns true if name matched a known mode
    */
    VIMES_API bool vimesUVMirrorModeFromString(const iaString &name, iVimesUVMirrorMode &outMode);

    /*! converts an iaString to a UTF-8 std::string

    param text string to convert
    eturns UTF-8 encoded std::string
    */
    VIMES_API std::string vimesToUtf8(const iaString &text);
}

#endif // IGOR_VIMES_DEFINES_H
