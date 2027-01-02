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

#ifndef IGOR_WIDGET_LINE_TEXT_EDIT_H
#define IGOR_WIDGET_LINE_TEXT_EDIT_H

#include <igor/ui/widgets/iWidget.h>

#include <iaux/system/iaTime.h>

#include <functional>
#include <string>
#include <vector>

namespace igor
{

    /*! input rules for a line text edit
	*/
    enum class iLineTextEditInputMode
    {
        /*! any printable text
		*/
        Text,

        /*! signed integer with an optional leading minus
		*/
        Integer,

        /*! unsigned integer consisting of digits only
		*/
        UnsignedInteger,

        /*! signed decimal number with an optional leading minus and one decimal point
		*/
        Decimal
    };

    /*! single line text edit widget
	*/
    class IGOR_API iWidgetLineTextEdit : public iWidget
    {

    public:
        /*! initializes member variables

		\param parent optional parent
		*/
        iWidgetLineTextEdit(const iWidgetPtr parent = nullptr);

        /*! deinitializes member variables
		*/
        virtual ~iWidgetLineTextEdit() = default;

        /*! sets horrizotnal text aligment

		\param align the horizontal allignment of the text
		*/
        void setHorizontalTextAlignment(iHorizontalAlignment align);

        /*! \returns horizontal text alignment
		*/
        iHorizontalAlignment getHorizontalTextAlignment() const;

        /*! sets vertical text aligment

		\param valign the vertical allignment of the text
		*/
        void setVerticalTextAlignment(iVerticalAlignment valign);

        /*! \returns vertical text alignment
		*/
        iVerticalAlignment getVerticalTextAlignment() const;

        /*! sets the text max length in characters

		\param chars number of characters
		*/
        void setMaxTextLength(int32 chars);

        /*! \returns the max length of text in characters
		*/
        int32 getMaxTextLength();

        /*! sets text edit write protected

		\param writeProtected true: text edit will be write protected
		*/
        void setWriteProtected(bool writeProtected);

        /*! \retruns if text edit is write protected
		*/
        bool isWriteProtected();

        /*! set up that the change event will only triggered if you press enter
		*/
        void setChangeEventAtOnce();

        /*! set up that the change event will be triggered for every change in the text field
		*/
        void setChangeEventOnEnterAndLostFocus();

        /*! sets the text

		\param text the text to be set
		*/
        void setText(const iaString &text);

        /*! \returns the text
		*/
        const iaString &getText() const;

        /*! sets cursor pos

		cursor pos will be clamped by current text size

		\param cursorPos the new cursor pos
		*/
        void setCursorPos(uint64 cursorPos);

        /* \returns current cursor pos
		*/
        uint64 getCursorPos() const;

        /* \returns current cursor pos in pixel
		*/
        uint64 getCursorPosPix() const;

        /*! increase cursor pos by one
		*/
        void incCursorPos();

        /*! decrease cursor pos by one
		*/
        void decCursorPos();

        /*! sets the maximum number of characters the user can enter

		existing text is kept unchanged
		\param chars number of characters, 0 for unlimited
		*/
        void setMaxLength(int32 chars);

        /*! \returns the maximum number of characters, 0 if unlimited
		*/
        int32 getMaxLength() const;

        /*! enables or disables password masking

		\param passwordMode true: displayed characters are replaced by the mask character
		*/
        void setPasswordMode(bool passwordMode);

        /*! \returns true if password masking is enabled
		*/
        bool isPasswordMode() const;

        /*! sets the character used to mask password text

		\param maskChar the mask character
		*/
        void setMaskChar(wchar_t maskChar);

        /*! \returns the mask character
		*/
        wchar_t getMaskChar() const;

        /*! \returns the text as displayed, masked in password mode
		*/
        iaString getDisplayText() const;

        /*! sets the input rules for typed and pasted text

		\param mode the input mode
		*/
        void setInputMode(iLineTextEditInputMode mode);

        /*! \returns the current input mode
		*/
        iLineTextEditInputMode getInputMode() const;

        /*! sets a custom filter for typed and pasted characters

		\param filter returns true to accept a character, or empty to accept every character
		*/
        void setInputFilter(const std::function<bool(wchar_t)> &filter);

        /*! sets a validator for the whole text after an insertion

		\param validator returns true to accept the resulting text, or empty to disable validation
		*/
        void setInputValidator(const std::function<bool(const iaString &)> &validator);

        /*! sets characters that cannot be typed or pasted

		\param characters the disallowed characters
		*/
        void setDisallowedCharacters(const iaString &characters);

        /*! \returns the disallowed characters
		*/
        const iaString &getDisallowedCharacters() const;

        /*! selects the whole text
		*/
        void selectAll();

        /*! sets the selection

		positions are clamped to the text and aligned to character boundaries
		\param anchor the fixed end of the selection
		\param cursor the moving end of the selection, which becomes the cursor
		*/
        void setSelection(uint64 anchor, uint64 cursor);

        /*! clears the selection and keeps the cursor position
		*/
        void clearSelection();

        /*! \returns true if any text is selected
		*/
        bool hasSelection() const;

        /*! \returns start of the selected range
		*/
        uint64 getSelectionStart() const;

        /*! \returns end of the selected range
		*/
        uint64 getSelectionEnd() const;

        /*! \returns the selected text
		*/
        iaString getSelectedText() const;

        /*! copies the selected text to the clipboard

		password fields do not copy their content
		*/
        void copy();

        /*! cuts the selected text to the clipboard
		*/
        void cut();

        /*! pastes clipboard text at the cursor or replaces the selection
		*/
        void paste();

        /*! undoes the last edit
		*/
        void undo();

        /*! redoes the last undone edit
		*/
        void redo();

        /*! \returns horizontal scroll offset in pixels
		*/
        int64 getScrollOffset() const;

        /*! \returns horizontal position of the displayed text relative to the widget
		*/
        int32 getTextOffset();

        /*! measures the displayed text up to a cursor position

		\param pos cursor position
		\returns width in pixels
		*/
        float32 getDisplayPosition(uint64 pos) const;


    protected:
        /*! the horizontal alignment
		*/
        iHorizontalAlignment _horizontalTextAlignment = iHorizontalAlignment::Left;

        /*! the vertical alignment
		*/
        iVerticalAlignment _verticalTextAlignment = iVerticalAlignment::Center;

        /*! flat to handle change event trigger script
		*/
        bool _triggerChangeAtOnce = false;

        /*! the text
		*/
        iaString _text;

        /*! backup text
		*/
        iaString _textBackup;

        /*! handles incoming acsii codes from keyboard

        \param event the key ascii event
        */
        bool onASCII(const iEventKeyASCII &event) override;

        /*! handles incoming released key events

		\param event the key down event
		*/
        virtual bool onKeyDown(const iEventKeyDown &event) override;

        /*! handles incoming released key events

		\param event the key up event
		*/
        virtual bool onKeyUp(const iEventKeyUp &event) override;

        /*! handles gained kayboard focus
		*/
        virtual void onGainedKeyboardFocus() override;

        /*! handles lost keyboard focus
		*/
        virtual void onLostKeyboardFocus() override;

        /*! triggers a change event if the content has changed
		*/
        void handleChanges();

    private:
        /*! kind of edit used to coalesce undo steps
		*/
        enum class EditKind
        {
            /*! no edit
			*/
            None,

            /*! typed character
			*/
            Typing,

            /*! deletion before the cursor
			*/
            Backspace,

            /*! deletion after the cursor
			*/
            Delete,

            /*! edit that is never coalesced
			*/
            Other
        };

        /*! state of the text edit for undo and redo
		*/
        struct EditState
        {
            /*! text
			*/
            iaString _text;

            /*! cursor position
			*/
            uint64 _cursorPos = 0;

            /*! selection anchor
			*/
            uint64 _anchor = 0;
        };

        /*! position of cursor within the text in characters
		*/
        uint64 _cursorPos = 0;

        /*! selection anchor within the text
		*/
        uint64 _selectionAnchor = 0;

        /*! cursor position in pixel
		*/
        int64 _cursorPosPix = 0;

        /*! scroll offset of text display in pixel
		*/
        int64 _scrollOffset = 0;

        /*! max text length in characters
		*/
        int32 _maxTextLenght = 20;

        /*! if true text length is unlimited
		*/
        bool _unlimited = false;

        /*! if true text field is write protected
		*/
        bool _writeProtected = false;

        /*! if true the text is displayed masked
		*/
        bool _passwordMode = false;

        /*! character used for password masking
		*/
        wchar_t _maskChar = L'*';

        /*! input rules
		*/
        iLineTextEditInputMode _inputMode = iLineTextEditInputMode::Text;

        /*! custom character filter
		*/
        std::function<bool(wchar_t)> _inputFilter;

        /*! custom validator for the whole text
		*/
        std::function<bool(const iaString &)> _inputValidator;

        /*! characters that cannot be entered
		*/
        iaString _disallowedCharacters;

        /*! undo history
		*/
        std::vector<EditState> _undoStack;

        /*! redo history
		*/
        std::vector<EditState> _redoStack;

        /*! kind of the last edit
		*/
        EditKind _lastEdit = EditKind::None;

        /*! pressed modifier keys received by this widget
		*/
        uint32 _modifiers = 0;

        /*! if true the left mouse button is selecting text
		*/
        bool _dragging = false;

        /*! number of consecutive clicks
		*/
        int32 _clickCount = 0;

        /*! time of the last click
		*/
        iaTime _lastClickTime = iaTime(0);

        /*! position of the last click
		*/
        iaVector2f _lastClickPos;

        /*! updates size based on it's content
		*/
        void calcMinSize() override;

        /*! draws the widget
         */
        void draw() override;

        /*! updates the cursor position and scroll offset
		*/
        void updateMetrics();

        /*! handles mouse button press

		\param event mouse button event
		\returns true if the event was consumed
		*/
        bool onMouseKeyDown(const iEventMouseKeyDown &event) override;

        /*! handles mouse button release

		\param event mouse button event
		\returns true if the event was consumed
		*/
        bool onMouseKeyUp(const iEventMouseKeyUp &event) override;

        /*! handles mouse double click

		\param event double click event
		\returns true if the event was consumed
		*/
        bool onMouseDoubleClick(const iEventMouseKeyDoubleClick &event) override;

        /*! handles mouse movement

		\param event mouse movement event
		*/
        void onMouseMove(const iEventMouseMove &event) override;

        /*! clamps cursor and selection to the current text
		*/
        void clampPositions();

        /*! updates a modifier key state

		\param key the key
		\param pressed true if pressed
		\returns true if the key is a modifier
		*/
        bool updateModifier(iKeyCode key, bool pressed);

        /*! \returns true if a shift key is held
		*/
        bool isShiftPressed() const;

        /*! \returns true if a control key is held
		*/
        bool isControlPressed() const;

        /*! moves the cursor

		\param pos new cursor position
		\param select true to extend the selection
		*/
        void moveCursor(uint64 pos, bool select);

        /*! finds the previous word boundary

		\param pos start position
		\returns previous word boundary
		*/
        uint64 previousWord(uint64 pos) const;

        /*! finds the next word boundary

		\param pos start position
		\returns next word boundary
		*/
        uint64 nextWord(uint64 pos) const;

        /*! \returns the current edit state
		*/
        EditState getEditState() const;

        /*! applies a text change and records it for undo

		\param start start of the replaced range
		\param end end of the replaced range
		\param replacement replacement text
		\param kind kind of edit
		*/
        void applyEdit(uint64 start, uint64 end, const iaString &replacement, EditKind kind);

        /*! restores an edit state

		\param state the state to restore
		*/
        void restoreState(const EditState &state);

        /*! inserts user input at the cursor, replacing any selection

		\param input typed or pasted text
		\param kind kind of edit
		*/
        void insertInput(const iaString &input, EditKind kind);

        /*! deletes the selection or characters next to the cursor

		\param backward true to delete before the cursor
		\param word true to delete a whole word
		*/
        void deleteInput(bool backward, bool word);

        /*! checks the resulting text against the numeric input rules

		\param text text to check
		\returns true if the text is allowed
		*/
        bool matchesInputMode(const std::wstring &text) const;

        /*! handles a left mouse click

		\param position mouse position
		\param doubleClick true if the system reported a double click
		*/
        void selectByClick(const iaVector2f &position, bool doubleClick);

        /*! finds the cursor position at a mouse coordinate

		\param x absolute horizontal mouse coordinate
		\returns nearest cursor position
		*/
        uint64 positionFromX(float32 x);
    };

    /*! widget line text edit pointer definition
    */
    typedef iWidgetLineTextEdit* iWidgetLineTextEditPtr;

} // namespace igor

#endif // IGOR_WIDGET_LINE_TEXT_EDIT_H