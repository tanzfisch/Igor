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

#ifndef IGOR_EVENT_KEYBOARD_H
#define IGOR_EVENT_KEYBOARD_H

#include <igor/events/iEvent.h>

namespace igor
{

    class iWindow;

    /*! key down event
    */
    class IGOR_API iEventKeyDown : public iEvent
    {
    public:
        /*! init members

        \param window the window this event came from
        \param key the key code used in this event
        */
        iEventKeyDown(iWindowPtr window, const iKeyCode key);

        /*! \returns event kind mask
        */
        iEventKindMask getEventKindMask() const override;

        /*! \returns information to event
        */
        virtual const iaString getInfo() const override;

        /*! \returns the key code
        */
        iKeyCode getKey() const;

        IGOR_EVENT_CLASS_TYPE(iEventKeyDown)

    private:
        /*! the key code
        */
        iKeyCode _key;
    };

    /*! key up event
    */
    class IGOR_API iEventKeyUp : public iEvent
    {
    public:
        /*! init members

        \param window the window this event came from
        \param key the key code used in this event
        */
        iEventKeyUp(iWindowPtr window, const iKeyCode key);

        /*! \returns event kind mask
        */
        iEventKindMask getEventKindMask() const override;

        /*! \returns information to event
        */
        virtual const iaString getInfo() const override;

        /*! \returns the key code
        */
        iKeyCode getKey() const;

        IGOR_EVENT_CLASS_TYPE(iEventKeyUp)

    private:
        /*! the key code
        */
        iKeyCode _key;
    };

    /*! key ascii event
    */
    class IGOR_API iEventKeyASCII : public iEvent
    {
    public:
        /*! init members

        \param window the window this event came from
        \param character the character
        \param codePoint optional unicode code point for characters outside of ASCII
        */
        iEventKeyASCII(iWindowPtr window, const char character, uint32 codePoint = 0);

        /*! \returns event kind mask
        */
        iEventKindMask getEventKindMask() const override;

        /*! \returns information to event
        */
        virtual const iaString getInfo() const override;

        /*! \returns the key code
        */
        char getChar() const;

        /*! \returns the unicode code point of the character
        */
        uint32 getCodePoint() const;

        IGOR_EVENT_CLASS_TYPE(iEventKeyASCII)

    private:
        /*! the ascii value
        */
        char _character;

        /*! the unicode code point
        */
        uint32 _codePoint = 0;
    };

}; // namespace igor

#endif // IGOR_EVENT_KEYBOARD_H