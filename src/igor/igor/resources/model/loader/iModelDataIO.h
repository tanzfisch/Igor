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

#ifndef IGOR_MODEL_DATA_IO_H
#define IGOR_MODEL_DATA_IO_H

#include <igor/entities/iEntityScene.h>
#include <igor/data/iParameters.h>

#include <iaux/data/iaString.h>
using namespace iaux;

namespace igor
{
    /*! pure abstract interface for entity-based model loaders and exporters
     */
    class IGOR_API iModelDataIO
    {
    public:
        /*! \returns name of loader
         */
        const iaString &getName();

        /*! \returns identifier or file extension
         */
        const iaString &getIdentifier();

        /*! loads or generates entity model data based on given parameters

        \param parameters key value pairs determining what to load or generate
        \returns entity scene id containing the imported hierarchy or invalid id on failure
        */
        virtual iEntitySceneID importData(const iParameters &parameters);

        /*! saves entity and underlying hierarchy to filesystem

        \param parameters export parameters
        */
        virtual void exportData(const iParameters &parameters);

        /*! specialized version of importData

        \param filename the filename to load
        \returns entity scene id containing the imported hierarchy
        */
        iEntitySceneID importData(const iaString &filename);

        /*! specialized version of exportData

        \param filename the output file name
        \param entity the source entity to export
        \param saveMode how to handle external references during export
        */
        void exportData(const iaString &filename, iEntityPtr entity, iSaveMode saveMode = iSaveMode::KeepExternals);

        /*! does nothing
         */
        iModelDataIO() = default;

        /*! does nothing
         */
        virtual ~iModelDataIO() = default;

    protected:
        /*! name of loader
         */
        iaString _name;

        /*! data identifier or file extension
         */
        iaString _identifier;
    };

} // namespace igor

#endif // IGOR_MODEL_DATA_IO_H
