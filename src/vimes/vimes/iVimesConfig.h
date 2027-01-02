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

#ifndef IGOR_VIMES_CONFIG_H
#define IGOR_VIMES_CONFIG_H

#include <vimes/iVimesDefines.h>

#include <map>
#include <vector>

namespace igor
{
    /*! configuration and thresholds for Vimes mesh inspection
     */
    struct VIMES_API iVimesConfig
    {
        /*! initializes default thresholds and check settings
         */
        iVimesConfig();

        /*! returns whether a specific check is enabled

        param checkID the check to query
        eturns true if enabled
        */
        bool isCheckEnabled(iVimesCheckID checkID) const;

        /*! enables or disables a specific check

        param checkID the check to configure
        param enabled true to enable, false to disable
        */
        void setCheckEnabled(iVimesCheckID checkID, bool enabled);

        /*! returns the configured severity for a check

        param checkID the check to query
        eturns severity assigned to this check
        */
        iVimesSeverity getSeverity(iVimesCheckID checkID) const;

        /*! sets the severity for a check

        param checkID the check to configure
        param severity severity level to report
        */
        void setSeverity(iVimesCheckID checkID, iVimesSeverity severity);

        /*! loads configuration overrides from a JSON file

        param filename path to the JSON config file
        param[out] errorMessage optional error details on failure
        eturns true on success
        */
        bool loadFromFile(const iaString &filename, iaString *errorMessage = nullptr);

        /*! parses configuration overrides from a JSON string

        param jsonText JSON text to parse
        param[out] errorMessage optional error details on failure
        eturns true on success
        */
        bool loadFromJsonString(const iaString &jsonText, iaString *errorMessage = nullptr);

        /*! if true warnings also count as failures
         */
        bool _failOnWarnings = false;

        /*! maximum allowed gap between disconnected parts in millimetres
         */
        float64 _floatingPartGapThresholdMm = 5.0;

        /*! position tolerance in model units (metres) for welding coincident vertices
         */
        float64 _positionWeldEpsilon = 1e-5;

        /*! minimum triangle area below which a triangle is considered degenerate
         */
        float64 _degenerateAreaEpsilon = 1e-10;

        /*! minimum dot product between vertex normal and geometric face normal
         */
        float64 _normalWindingMinDot = -0.01;

        /*! minimum absolute 2D UV triangle area considered non-degenerate
         */
        float64 _uvAreaEpsilon = 1e-10;

        /*! UV handedness mode for mirrored UV detection
         */
        iVimesUVMirrorMode _uvMirrorMode = iVimesUVMirrorMode::ExpectedNegative;

        /*! enabled flags per check
         */
        std::map<iVimesCheckID, bool> _enabledChecks;

        /*! severity per check
         */
        std::map<iVimesCheckID, iVimesSeverity> _severities;
    };

    /*! a single allowed exception entry from a per-asset sidecar file
     */
    struct VIMES_API iVimesException
    {
        /*! check identifier string (e.g. "open_edges" or "*" for all checks)
         */
        iaString _check;

        /*! optional part or mesh name (empty or "*" matches all parts)
         */
        iaString _part;

        /*! optional human-readable reason for the exception
         */
        iaString _reason;

        /*! tests whether this exception applies to a given check and part

        param checkID the finding's check ID
        param partName the finding's part name
        eturns true if this exception suppresses the finding
        */
        bool matches(iVimesCheckID checkID, const iaString &partName) const;
    };

    /*! per-asset exception list loaded from a sidecar file (e.g. model.vimes.json)
     */
    struct VIMES_API iVimesSidecar
    {
        /*! allowed exceptions for this asset
         */
        std::vector<iVimesException> _exceptions;

        /*! path from which this sidecar was loaded, if any
         */
        iaString _sourcePath;

        /*! finds an exception matching the given check and part

        param checkID the check ID to test
        param partName the part name to test
        eturns pointer to the matching exception or nullptr
        */
        const iVimesException *findMatch(iVimesCheckID checkID, const iaString &partName) const;

        /*! loads sidecar exceptions from a JSON file

        param filename path to the sidecar JSON file
        param[out] errorMessage optional error details on failure
        eturns true on success
        */
        bool loadFromFile(const iaString &filename, iaString *errorMessage = nullptr);

        /*! parses sidecar exceptions from a JSON string

        param jsonText JSON text to parse
        param[out] errorMessage optional error details on failure
        eturns true on success
        */
        bool loadFromJsonString(const iaString &jsonText, iaString *errorMessage = nullptr);

        /*! discovers a sidecar file next to a model file

        Checks <dir>/<stem>.vimes.json first, then <modelPath>.vimes.json.

        param modelPath path to the model file
        eturns discovered sidecar path or empty string if none exists
        */
        static iaString findSidecarPath(const iaString &modelPath);
    };
}

#endif // IGOR_VIMES_CONFIG_H
