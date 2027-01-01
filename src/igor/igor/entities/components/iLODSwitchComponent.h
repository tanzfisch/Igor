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

#ifndef IGOR_LOD_SWITCH_COMPONENT_H
#define IGOR_LOD_SWITCH_COMPONENT_H

#include <igor/entities/iEntity.h>

#include <unordered_map>
#include <vector>

namespace igor
{
    /*! distance threshold range for a single LOD child entity
     */
    struct iLODThreshold
    {
        /*! minimum active distance (inclusive)
         */
        float64 _min = 0.0;

        /*! maximum active distance (exclusive)
         */
        float64 _max = 0.0;
    };

    /*! switches child entities active based on distance to nearest LOD trigger
     */
    class IGOR_API iLODSwitchComponent : public iEntityComponent
    {
    public:
        /*! default ctor
         */
        iLODSwitchComponent() = default;

        /*! creates instance of this component type
         */
        static iEntityComponentPtr createInstance();

        /*! \returns type name of component
         */
        static const iaString &getTypeName();

        /*! \returns display name of component
         */
        static const iaString &getDisplayName();

        /*! \returns category of component for use in UI
         */
        static const iaString &getCategory();

        /*! sets the active distance threshold for a child entity by ID

        \param childID ID of child entity
        \param minDistance minimum distance (inclusive)
        \param maxDistance maximum distance (exclusive)
        */
        void setThresholds(const iEntityID &childID, float64 minDistance, float64 maxDistance);

        /*! sets the active distance threshold for a child entity

        \param child child entity pointer
        \param minDistance minimum distance (inclusive)
        \param maxDistance maximum distance (exclusive)
        */
        void setThresholds(iEntityPtr child, float64 minDistance, float64 maxDistance);

        /*! removes threshold entry for given child entity ID

        \param childID ID of child entity
        */
        void removeThresholds(const iEntityID &childID);

        /*! \returns map of child entity IDs to distance thresholds
         */
        const std::unordered_map<iEntityID, iLODThreshold> &getThresholds() const;

        /*! adds a trigger entity ID that affects this switch

        \param triggerID trigger entity ID
        */
        void addTrigger(const iEntityID &triggerID);

        /*! removes a trigger entity ID from this switch

        \param triggerID trigger entity ID
        */
        void removeTrigger(const iEntityID &triggerID);

        /*! \returns list of registered trigger entity IDs
         */
        const std::vector<iEntityID> &getTriggers() const;

        /*! updates active state of child entities for the given distance

        \param distance distance to nearest trigger
        */
        void update(float64 distance);

        /*! \returns a set of info strings
         */
        std::vector<iaString> getInfo() const override;

    private:
        /*! child entity ID to threshold range map
         */
        std::unordered_map<iEntityID, iLODThreshold> _thresholds;

        /*! optional list of trigger entity IDs; if empty, all active triggers in the scene apply
         */
        std::vector<iEntityID> _triggers;

        /*! \returns a copy of this component
         */
        iEntityComponentPtr getCopy() override;
    };

    /*! LOD switch component pointer definition
     */
    typedef iLODSwitchComponent *iLODSwitchComponentPtr;
}

#endif // IGOR_LOD_SWITCH_COMPONENT_H
