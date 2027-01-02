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

#ifndef IGOR_VIMES_REPORT_H
#define IGOR_VIMES_REPORT_H

#include <vimes/iVimesDefines.h>

#include <iaux/math/iaVector3.h>
using namespace iaux;

#include <string>
#include <vector>

namespace igor
{
    /*! a single issue reported by a Vimes check on a mesh part
     */
    struct VIMES_API iVimesFinding
    {
        /*! check that produced this finding
         */
        iVimesCheckID _checkID = iVimesCheckID::InwardFaces;

        /*! severity of this finding
         */
        iVimesSeverity _severity = iVimesSeverity::Error;

        /*! human-readable description of the issue
         */
        iaString _message;

        /*! indices of affected elements (e.g. triangle indices)
         */
        std::vector<uint32> _elementIndices;

        /*! representative 3D positions of affected elements (e.g. centroids or edge midpoints)
         */
        std::vector<iaVector3d> _positions;

        /*! true if suppressed by a per-asset sidecar exception
         */
        bool _suppressed = false;

        /*! reason from the matching sidecar exception if suppressed
         */
        iaString _suppressionReason;
    };

    /*! inspection report for one mesh or model part
     */
    struct VIMES_API iVimesPartReport
    {
        /*! name of the mesh or entity part
         */
        iaString _partName;

        /*! total vertex count in this part
         */
        uint32 _vertexCount = 0;

        /*! total triangle count in this part
         */
        uint32 _triangleCount = 0;

        /*! connected component count in this part
         */
        uint32 _componentCount = 0;

        /*! findings recorded for this part
         */
        std::vector<iVimesFinding> _findings;

        /*! eturns count of active (non-suppressed) findings with Error severity
         */
        uint32 getErrorCount() const;

        /*! eturns count of active (non-suppressed) findings with Warning severity
         */
        uint32 getWarningCount() const;

        /*! eturns count of suppressed findings
         */
        uint32 getSuppressedCount() const;

        /*! eturns true if any active finding has the given check ID
         */
        bool hasFinding(iVimesCheckID checkID) const;
    };

    /*! complete Vimes inspection report for a model or mesh
     */
    struct VIMES_API iVimesReport
    {
        /*! asset name or file path that was inspected
         */
        iaString _assetName;

        /*! path to sidecar file applied, if any
         */
        iaString _sidecarPath;

        /*! per-part inspection reports
         */
        std::vector<iVimesPartReport> _parts;

        /*! eturns total count of active Error findings across all parts
         */
        uint32 getErrorCount() const;

        /*! eturns total count of active Warning findings across all parts
         */
        uint32 getWarningCount() const;

        /*! eturns total count of suppressed findings across all parts
         */
        uint32 getSuppressedCount() const;

        /*! eturns true if the report passes with no failures

        param failOnWarnings if true warnings also cause failure
        */
        bool isClean(bool failOnWarnings = false) const;

        /*! eturns true if any part has an active finding with the given check ID

        param checkID the check ID to query
        */
        bool hasFinding(iVimesCheckID checkID) const;

        /*! formats the report as human-readable plain text

        eturns formatted multi-line text report
        */
        std::string formatText() const;

        /*! serializes the report as formatted JSON

        param failOnWarnings whether warnings mark the report as failed
        eturns JSON string
        */
        std::string toJson(bool failOnWarnings = false) const;
    };
}

#endif // IGOR_VIMES_REPORT_H
