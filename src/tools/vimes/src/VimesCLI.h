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

#ifndef IGOR_VIMES_CLI_H
#define IGOR_VIMES_CLI_H

#include <vimes/iVimes.h>

#include <iaux/data/iaString.h>
using namespace iaux;

namespace igor
{
    /*! command-line frontend for Vimes model inspection
     */
    class VimesCLI
    {
    public:
        /*! executes the vimes CLI with the given command-line arguments

        param argc argument count
        param argv argument values
        eturns 0 if clean, 1 if findings failed, 2 on usage or load error
        */
        int run(int argc, char *argv[]);

    private:
        /*! prints command-line usage to stdout
         */
        static void printUsage();

        /*! parses command-line arguments

        param argc argument count
        param argv argument values
        param[out] outExitCode exit code to return when parsing stops early
        eturns true to continue execution, false to exit with outExitCode
        */
        bool parseArgs(int argc, char *argv[], int &outExitCode);

        /*! path to model file to inspect
         */
        iaString _modelPath;

        /*! optional path to JSON config file
         */
        iaString _configPath;

        /*! optional explicit path to sidecar exceptions JSON file
         */
        iaString _sidecarPath;

        /*! if true skip auto-detecting model.vimes.json
         */
        bool _noSidecar = false;

        /*! if true output report as JSON
         */
        bool _jsonOutput = false;

        /*! if true override floating-parts threshold from CLI
         */
        bool _hasGapThresholdOverride = false;

        /*! CLI override for floating-parts gap threshold in millimetres
         */
        float64 _gapThresholdMm = 5.0;

        /*! if true override failOnWarnings to true
         */
        bool _failOnWarningsOverride = false;
    };
}

#endif // IGOR_VIMES_CLI_H
