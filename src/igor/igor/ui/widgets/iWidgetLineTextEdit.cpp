// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/ui/widgets/iWidgetLineTextEdit.h>

#include <igor/ui/iWidgetManager.h>
#include <igor/ui/theme/iWidgetTheme.h>
#include <igor/system/iKeyboard.h>
#include <igor/system/iClipboard.h>
#include <igor/resources/texture/iTextureFont.h>

#include <algorithm>
#include <cmath>
#include <string>

namespace igor
{

	namespace
	{
		std::wstring toWide(const iaString &text)
		{
			if (text.isEmpty())
			{
				return std::wstring();
			}
			return std::wstring(text.getData(), static_cast<size_t>(text.getLength()));
		}

		iaString toString(const std::wstring &text)
		{
			if (text.empty())
			{
				return iaString();
			}
			return iaString(text.c_str(), static_cast<int64>(text.size()));
		}

		bool isHighSurrogate(uint32 c)
		{
			return c >= 0xD800 && c <= 0xDBFF;
		}

		bool isLowSurrogate(uint32 c)
		{
			return c >= 0xDC00 && c <= 0xDFFF;
		}

		bool isCombining(uint32 c)
		{
			return (c >= 0x0300 && c <= 0x036F) ||
				   (c >= 0x1AB0 && c <= 0x1AFF) ||
				   (c >= 0x1DC0 && c <= 0x1DFF) ||
				   (c >= 0x20D0 && c <= 0x20FF) ||
				   (c >= 0xFE00 && c <= 0xFE0F) ||
				   (c >= 0xFE20 && c <= 0xFE2F) ||
				   (c >= 0xE0100 && c <= 0xE01EF);
		}

		uint64 nextCodePoint(const iaString &text, uint64 pos)
		{
			const uint64 length = static_cast<uint64>(text.getLength());
			if (pos >= length)
			{
				return length;
			}
			if (pos + 1 < length &&
				isHighSurrogate(static_cast<uint32>(text[pos])) &&
				isLowSurrogate(static_cast<uint32>(text[pos + 1])))
			{
				return pos + 2;
			}
			return pos + 1;
		}

		uint64 nextBoundary(const iaString &text, uint64 pos)
		{
			const uint64 length = static_cast<uint64>(text.getLength());
			pos = nextCodePoint(text, pos);
			while (pos < length)
			{
				const uint32 c = static_cast<uint32>(text[pos]);
				if (isCombining(c))
				{
					++pos;
				}
				else if (c == 0x200D)
				{
					pos = nextCodePoint(text, pos + 1);
				}
				else
				{
					break;
				}
			}
			return pos;
		}

		uint64 previousBoundary(const iaString &text, uint64 pos)
		{
			uint64 previous = 0;
			while (previous < pos)
			{
				const uint64 next = nextBoundary(text, previous);
				if (next >= pos)
				{
					return previous;
				}
				previous = next;
			}
			return previous;
		}

		uint64 alignBoundary(const iaString &text, uint64 pos)
		{
			pos = std::min(pos, static_cast<uint64>(text.getLength()));
			uint64 current = 0;
			while (current < pos)
			{
				const uint64 next = nextBoundary(text, current);
				if (next > pos)
				{
					return current;
				}
				current = next;
			}
			return current;
		}

		int32 countCharacters(const iaString &text, uint64 start, uint64 end)
		{
			int32 count = 0;
			for (uint64 pos = start; pos < end; pos = nextCodePoint(text, pos))
			{
				++count;
			}
			return count;
		}

		enum class CharClass
		{
			Space,
			Word,
			Punctuation
		};

		CharClass charClass(const iaString &text, uint64 pos)
		{
			const uint32 c = static_cast<uint32>(text[pos]);
			if (c == ' ' || (c >= 0x09 && c <= 0x0D) || c == 0xA0 || c == 0x3000 ||
				(c >= 0x2000 && c <= 0x200A))
			{
				return CharClass::Space;
			}
			if (c < 128)
			{
				if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
					(c >= '0' && c <= '9') || c == '_')
				{
					return CharClass::Word;
				}
				return CharClass::Punctuation;
			}
			if ((c >= 0xA1 && c <= 0xBF && c != 0xAA && c != 0xB5 && c != 0xBA) ||
				c == 0xD7 || c == 0xF7 ||
				(c >= 0x2000 && c <= 0x2BFF) ||
				(c >= 0x3000 && c <= 0x303F) ||
				c >= 0x1F000)
			{
				return CharClass::Punctuation;
			}
			return CharClass::Word;
		}

		bool isControl(uint32 c)
		{
			return c < 32 || (c >= 127 && c <= 159);
		}
	}

	iWidgetLineTextEdit::iWidgetLineTextEdit(const iWidgetPtr parent)
		: iWidget(iWidgetType::iWidgetLineTextEdit, iWidgetKind::Widget, parent)
	{
		_reactOnMouseWheel = false;
		_configuredMinWidth = 20;
		_configuredMinHeight = 20;
	}

	void iWidgetLineTextEdit::calcMinSize()
	{
		updateMinSize(0, iWidgetManager::getInstance().getTheme()->getFontSize() * 1.2f);
	}

	void iWidgetLineTextEdit::setWriteProtected(bool writeProtected)
	{
		_writeProtected = writeProtected;
	}

	bool iWidgetLineTextEdit::isWriteProtected()
	{
		return _writeProtected;
	}

	void iWidgetLineTextEdit::clampPositions()
	{
		if (_cursorPos > static_cast<uint64>(_text.getLength()))
		{
			_cursorPos = static_cast<uint64>(_text.getLength());
		}
		if (_selectionAnchor > static_cast<uint64>(_text.getLength()))
		{
			_selectionAnchor = static_cast<uint64>(_text.getLength());
		}
	}

	bool iWidgetLineTextEdit::updateModifier(iKeyCode key, bool pressed)
	{
		uint32 bit = 0;
		switch (key)
		{
		case iKeyCode::LShift:
			bit = 1;
			break;
		case iKeyCode::RShift:
			bit = 2;
			break;
		case iKeyCode::LControl:
			bit = 4;
			break;
		case iKeyCode::RControl:
			bit = 8;
			break;
		case iKeyCode::Alt:
			bit = 16;
			break;
		case iKeyCode::AltGr:
			bit = 32;
			break;
		default:
			return false;
		}

		if (pressed)
		{
			_modifiers |= bit;
		}
		else
		{
			_modifiers &= ~bit;
		}
		return true;
	}

	bool iWidgetLineTextEdit::isShiftPressed() const
	{
		if ((_modifiers & 3) != 0)
		{
			return true;
		}
		return iKeyboard::isInstantiated() &&
			   (iKeyboard::getInstance().keyPressed(iKeyCode::LShift) ||
				iKeyboard::getInstance().keyPressed(iKeyCode::RShift));
	}

	bool iWidgetLineTextEdit::isControlPressed() const
	{
		if ((_modifiers & 12) != 0)
		{
			return true;
		}
		return iKeyboard::isInstantiated() &&
			   (iKeyboard::getInstance().keyPressed(iKeyCode::LControl) ||
				iKeyboard::getInstance().keyPressed(iKeyCode::RControl));
	}

	bool iWidgetLineTextEdit::onASCII(const iEventKeyASCII &event)
	{
		if (!isEnabled() ||
			isWriteProtected() ||
			!hasKeyboardFocus())
		{
			return false;
		}

		const uint32 codePoint = event.getCodePoint();
		const bool altGr = (_modifiers & 32) != 0 ||
						   (iKeyboard::isInstantiated() && iKeyboard::getInstance().keyPressed(iKeyCode::AltGr));

		if (isControl(codePoint) ||
			(codePoint >= 0xD800 && codePoint <= 0xDFFF) ||
			codePoint > 0x10FFFF ||
			(isControlPressed() && !altGr))
		{
			return true;
		}

		_clickCount = 0;
		insertInput(iaString(static_cast<wchar_t>(codePoint)), EditKind::Typing);

		if (_triggerChangeAtOnce)
		{
			handleChanges();
		}

		return true;
	}

	bool iWidgetLineTextEdit::onKeyUp(const iEventKeyUp &event)
	{
		if (!isEnabled() ||
			!hasKeyboardFocus())
		{
			return false;
		}

		updateModifier(event.getKey(), false);

		if (isWriteProtected())
		{
			return false;
		}

		return true;
	}

	bool iWidgetLineTextEdit::onKeyDown(const iEventKeyDown &event)
	{
		if (!isEnabled() ||
			!hasKeyboardFocus())
		{
			return false;
		}

		const iKeyCode key = event.getKey();
		if (updateModifier(key, true))
		{
			if (isWriteProtected())
			{
				return false;
			}
			return true;
		}

		const bool shift = isShiftPressed();
		const bool control = isControlPressed();

		if (isWriteProtected())
		{
			const bool navigation = key == iKeyCode::Left || key == iKeyCode::Right ||
									key == iKeyCode::Home || key == iKeyCode::End;
			const bool readShortcut = control && (key == iKeyCode::A || key == iKeyCode::C);
			if (!navigation && !readShortcut)
			{
				return false;
			}
		}

		clampPositions();
		_clickCount = 0;

		switch (key)
		{
		case iKeyCode::Delete:
			deleteInput(false, control);
			break;

		case iKeyCode::Home:
			moveCursor(0, shift);
			break;

		case iKeyCode::End:
			moveCursor(static_cast<uint64>(_text.getLength()), shift);
			break;

		case iKeyCode::ESC:
			_text = _textBackup;
			_undoStack.clear();
			_redoStack.clear();
			_lastEdit = EditKind::None;
			_cursorPos = static_cast<uint64>(_text.getLength());
			_selectionAnchor = _cursorPos;
			updateMetrics();
			resetKeyboardFocus();
			return true;

		case iKeyCode::Enter:
		case iKeyCode::Return:
			resetKeyboardFocus();
			return true;

		case iKeyCode::Backspace:
			deleteInput(true, control);
			break;

		case iKeyCode::Left:
			if (!shift && hasSelection())
			{
				moveCursor(getSelectionStart(), false);
			}
			else if (control)
			{
				moveCursor(previousWord(_cursorPos), shift);
			}
			else
			{
				moveCursor(previousBoundary(_text, _cursorPos), shift);
			}
			break;

		case iKeyCode::Right:
			if (!shift && hasSelection())
			{
				moveCursor(getSelectionEnd(), false);
			}
			else if (control)
			{
				moveCursor(nextWord(_cursorPos), shift);
			}
			else
			{
				moveCursor(nextBoundary(_text, _cursorPos), shift);
			}
			break;

		case iKeyCode::A:
			if (control)
			{
				selectAll();
			}
			break;

		case iKeyCode::C:
			if (control)
			{
				copy();
			}
			break;

		case iKeyCode::X:
			if (control)
			{
				cut();
			}
			break;

		case iKeyCode::V:
			if (control)
			{
				paste();
			}
			break;

		case iKeyCode::Z:
			if (control)
			{
				if (shift)
				{
					redo();
				}
				else
				{
					undo();
				}
			}
			break;

		case iKeyCode::Y:
			if (control)
			{
				redo();
			}
			break;

		default:
			break;
		}

		if (_triggerChangeAtOnce)
		{
			handleChanges();
		}

		return true;
	}

	void iWidgetLineTextEdit::updateMetrics()
	{
		clampPositions();
		float32 fontSize = iWidgetManager::getInstance().getTheme()->getFontSize();
		if (fontSize <= 0.0f)
		{
			return;
		}
		_cursorPosPix = static_cast<int64>(getDisplayPosition(_cursorPos));
	}

	iaString iWidgetLineTextEdit::getDisplayText() const
	{
		if (!_passwordMode || _text.isEmpty())
		{
			return _text;
		}

		int32 count = 0;
		for (uint64 pos = 0; pos < static_cast<uint64>(_text.getLength()); pos = nextBoundary(_text, pos))
		{
			++count;
		}
		return iaString(_maskChar, count);
	}

	float32 iWidgetLineTextEdit::getDisplayPosition(uint64 pos) const
	{
		const auto theme = iWidgetManager::getInstance().getTheme();
		pos = std::min(pos, static_cast<uint64>(_text.getLength()));
		if (pos == 0)
		{
			return 0.0f;
		}

		if (_passwordMode)
		{
			int32 count = 0;
			for (uint64 current = 0; current < pos; current = nextBoundary(_text, current))
			{
				++count;
			}
			return theme->getFont()->measureWidth(iaString(_maskChar, count), theme->getFontSize());
		}

		return theme->getFont()->measureWidth(_text.getSubString(0, static_cast<int64>(pos)), theme->getFontSize());
	}

	int64 iWidgetLineTextEdit::getScrollOffset() const
	{
		return _scrollOffset;
	}

	int32 iWidgetLineTextEdit::getTextOffset()
	{
		const auto theme = iWidgetManager::getInstance().getTheme();
		const int32 width = getActualWidth();
		const float32 textWidth = theme->getFont()->measureWidth(getDisplayText(), theme->getFontSize());
		const float32 available = static_cast<float32>(std::max(0, width - 6));

		if (textWidth <= available || width <= 0)
		{
			_scrollOffset = 0;
		}
		else if (hasKeyboardFocus())
		{
			const float32 caret = getDisplayPosition(_cursorPos);
			const int64 maxScroll = static_cast<int64>(std::ceil(textWidth - available));
			if (caret < static_cast<float32>(_scrollOffset))
			{
				_scrollOffset = static_cast<int64>(std::floor(caret));
			}
			else if (caret > static_cast<float32>(_scrollOffset) + available)
			{
				_scrollOffset = static_cast<int64>(std::ceil(caret - available));
			}
			_scrollOffset = std::clamp(_scrollOffset, static_cast<int64>(0), maxScroll);
		}

		if (_scrollOffset > 0 && hasKeyboardFocus())
		{
			return 2 - static_cast<int32>(_scrollOffset);
		}

		if (textWidth > available && width > 0 && hasKeyboardFocus() &&
			_horizontalTextAlignment != iHorizontalAlignment::Left)
		{
			return 2;
		}

		switch (_horizontalTextAlignment)
		{
		case iHorizontalAlignment::Left:
			return 2;

		case iHorizontalAlignment::Right:
			return width - 2 - static_cast<int32>(textWidth);

		case iHorizontalAlignment::Center:
			return static_cast<int32>((static_cast<float32>(width) - textWidth) * 0.5f);

		default:
			return 0;
		}
	}

	void iWidgetLineTextEdit::moveCursor(uint64 pos, bool select)
	{
		clampPositions();
		_cursorPos = alignBoundary(_text, pos);
		if (!select)
		{
			_selectionAnchor = _cursorPos;
		}
		_lastEdit = EditKind::None;
		updateMetrics();
		getTextOffset();
	}

	void iWidgetLineTextEdit::incCursorPos()
	{
		clampPositions();
		if (_cursorPos < static_cast<uint64>(_text.getLength()))
		{
			moveCursor(nextBoundary(_text, _cursorPos), false);
		}
		else
		{
			clearSelection();
		}
	}

	void iWidgetLineTextEdit::decCursorPos()
	{
		clampPositions();
		if (_cursorPos > 0)
		{
			moveCursor(previousBoundary(_text, _cursorPos), false);
		}
		else
		{
			clearSelection();
		}
	}

	void iWidgetLineTextEdit::setCursorPos(uint64 cursorPos)
	{
		moveCursor(cursorPos, false);
	}

	uint64 iWidgetLineTextEdit::getCursorPos() const
	{
		return _cursorPos;
	}

	uint64 iWidgetLineTextEdit::getCursorPosPix() const
	{
		return _cursorPosPix;
	}

	uint64 iWidgetLineTextEdit::previousWord(uint64 pos) const
	{
		while (pos > 0)
		{
			const uint64 previous = previousBoundary(_text, pos);
			if (charClass(_text, previous) != CharClass::Space)
			{
				break;
			}
			pos = previous;
		}

		if (pos > 0)
		{
			const CharClass target = charClass(_text, previousBoundary(_text, pos));
			while (pos > 0)
			{
				const uint64 previous = previousBoundary(_text, pos);
				if (charClass(_text, previous) != target)
				{
					break;
				}
				pos = previous;
			}
		}
		return pos;
	}

	uint64 iWidgetLineTextEdit::nextWord(uint64 pos) const
	{
		const uint64 length = static_cast<uint64>(_text.getLength());
		while (pos < length && charClass(_text, pos) == CharClass::Space)
		{
			pos = nextBoundary(_text, pos);
		}

		if (pos < length)
		{
			const CharClass target = charClass(_text, pos);
			while (pos < length && charClass(_text, pos) == target)
			{
				pos = nextBoundary(_text, pos);
			}
		}
		return pos;
	}

	void iWidgetLineTextEdit::selectAll()
	{
		setSelection(0, static_cast<uint64>(_text.getLength()));
	}

	void iWidgetLineTextEdit::setSelection(uint64 anchor, uint64 cursor)
	{
		_selectionAnchor = alignBoundary(_text, anchor);
		_cursorPos = alignBoundary(_text, cursor);
		_lastEdit = EditKind::None;
		updateMetrics();
		getTextOffset();
	}

	void iWidgetLineTextEdit::clearSelection()
	{
		_selectionAnchor = _cursorPos;
		_lastEdit = EditKind::None;
	}

	bool iWidgetLineTextEdit::hasSelection() const
	{
		return getSelectionStart() != getSelectionEnd();
	}

	uint64 iWidgetLineTextEdit::getSelectionStart() const
	{
		return std::min(std::min(_cursorPos, _selectionAnchor), static_cast<uint64>(_text.getLength()));
	}

	uint64 iWidgetLineTextEdit::getSelectionEnd() const
	{
		return std::min(std::max(_cursorPos, _selectionAnchor), static_cast<uint64>(_text.getLength()));
	}

	iaString iWidgetLineTextEdit::getSelectedText() const
	{
		const uint64 start = getSelectionStart();
		const uint64 end = getSelectionEnd();
		if (start == end)
		{
			return iaString();
		}
		return _text.getSubString(static_cast<int64>(start), static_cast<int64>(end - start));
	}

	iWidgetLineTextEdit::EditState iWidgetLineTextEdit::getEditState() const
	{
		EditState state;
		state._text = _text;
		state._cursorPos = _cursorPos;
		state._anchor = _selectionAnchor;
		return state;
	}

	void iWidgetLineTextEdit::applyEdit(uint64 start, uint64 end, const iaString &replacement, EditKind kind)
	{
		std::wstring text = toWide(_text);
		const std::wstring insert = toWide(replacement);
		if (start == end && insert.empty())
		{
			return;
		}

		const bool coalesce = kind != EditKind::Other &&
							  kind != EditKind::None &&
							  kind == _lastEdit &&
							  !_undoStack.empty();
		if (!coalesce)
		{
			_undoStack.push_back(getEditState());
			if (_undoStack.size() > 200)
			{
				_undoStack.erase(_undoStack.begin());
			}
		}

		_redoStack.clear();
		text.replace(static_cast<size_t>(start), static_cast<size_t>(end - start), insert);
		_text = toString(text);
		_cursorPos = start + static_cast<uint64>(insert.size());

		if (_cursorPos > 0 && _cursorPos < static_cast<uint64>(_text.getLength()))
		{
			const uint64 previous = previousBoundary(_text, _cursorPos);
			_cursorPos = nextBoundary(_text, previous);
		}

		_selectionAnchor = _cursorPos;
		_lastEdit = kind;
		updateMetrics();
		getTextOffset();
	}

	void iWidgetLineTextEdit::restoreState(const EditState &state)
	{
		_text = state._text;
		_cursorPos = state._cursorPos;
		_selectionAnchor = state._anchor;
		_lastEdit = EditKind::None;
		updateMetrics();
		getTextOffset();
	}

	bool iWidgetLineTextEdit::matchesInputMode(const std::wstring &text) const
	{
		if (_inputMode == iLineTextEditInputMode::Text)
		{
			return true;
		}

		bool decimalPoint = false;
		for (size_t i = 0; i < text.size(); ++i)
		{
			const wchar_t c = text[i];
			if (c >= L'0' && c <= L'9')
			{
				continue;
			}
			if (c == L'-' && i == 0 &&
				(_inputMode == iLineTextEditInputMode::Integer ||
				 _inputMode == iLineTextEditInputMode::Decimal))
			{
				continue;
			}
			if (c == L'.' && !decimalPoint &&
				_inputMode == iLineTextEditInputMode::Decimal)
			{
				decimalPoint = true;
				continue;
			}
			return false;
		}
		return true;
	}

	void iWidgetLineTextEdit::insertInput(const iaString &input, EditKind kind)
	{
		if (_writeProtected)
		{
			return;
		}

		clampPositions();
		const uint64 start = getSelectionStart();
		const uint64 end = hasSelection() ? getSelectionEnd() : _cursorPos;
		const uint64 rangeStart = hasSelection() ? start : _cursorPos;
		const std::wstring original = toWide(_text);
		const std::wstring prefix = original.substr(0, static_cast<size_t>(rangeStart));
		const std::wstring suffix = original.substr(static_cast<size_t>(end));

		int32 remaining = countCharacters(_text, 0, rangeStart) +
						  countCharacters(_text, end, static_cast<uint64>(_text.getLength()));
		std::wstring accepted;

		for (uint64 pos = 0; pos < static_cast<uint64>(input.getLength()); pos = nextCodePoint(input, pos))
		{
			const uint64 next = nextCodePoint(input, pos);
			const wchar_t c = input[pos];

			if (isControl(static_cast<uint32>(c)))
			{
				continue;
			}

			const std::wstring character = toWide(input.getSubString(static_cast<int64>(pos), static_cast<int64>(next - pos)));
			bool allowed = true;
			for (int64 i = 0; i < _disallowedCharacters.getLength(); ++i)
			{
				if (_disallowedCharacters[i] == c)
				{
					allowed = false;
				}
			}

			if (!allowed || (_inputFilter && !_inputFilter(c)))
			{
				continue;
			}

			if (!matchesInputMode(prefix + accepted + character + suffix))
			{
				continue;
			}

			if (!_unlimited && remaining >= _maxTextLenght)
			{
				break;
			}

			accepted += character;
			++remaining;
		}

		if (accepted.empty())
		{
			return;
		}

		const std::wstring result = prefix + accepted + suffix;
		if (_inputValidator && !_inputValidator(toString(result)))
		{
			return;
		}

		applyEdit(rangeStart, end, toString(accepted), rangeStart != end ? EditKind::Other : kind);
	}

	void iWidgetLineTextEdit::deleteInput(bool backward, bool word)
	{
		if (_writeProtected)
		{
			return;
		}

		clampPositions();
		if (hasSelection())
		{
			applyEdit(getSelectionStart(), getSelectionEnd(), iaString(), EditKind::Other);
			return;
		}

		uint64 start = _cursorPos;
		uint64 end = _cursorPos;
		if (backward)
		{
			start = word ? previousWord(_cursorPos) : previousBoundary(_text, _cursorPos);
		}
		else
		{
			end = word ? nextWord(_cursorPos) : nextBoundary(_text, _cursorPos);
		}

		applyEdit(start, end, iaString(), word ? EditKind::Other : (backward ? EditKind::Backspace : EditKind::Delete));
	}

	void iWidgetLineTextEdit::copy()
	{
		_lastEdit = EditKind::None;
		if (!hasSelection() || _passwordMode || !iClipboard::isInstantiated())
		{
			return;
		}
		iClipboard::getInstance().copyText(getSelectedText());
	}

	void iWidgetLineTextEdit::cut()
	{
		if (_writeProtected || !hasSelection() || _passwordMode || !iClipboard::isInstantiated())
		{
			return;
		}

		iClipboard::getInstance().copyText(getSelectedText());
		applyEdit(getSelectionStart(), getSelectionEnd(), iaString(), EditKind::Other);
	}

	void iWidgetLineTextEdit::paste()
	{
		if (_writeProtected || !iClipboard::isInstantiated())
		{
			return;
		}

		auto &clipboard = iClipboard::getInstance();
		if (clipboard.has(iClipboardDataFormat::Text))
		{
			insertInput(clipboard.pasteText(), EditKind::Other);
		}
	}

	void iWidgetLineTextEdit::undo()
	{
		if (_writeProtected || _undoStack.empty())
		{
			return;
		}

		_redoStack.push_back(getEditState());
		const EditState state = _undoStack.back();
		_undoStack.pop_back();
		restoreState(state);
	}

	void iWidgetLineTextEdit::redo()
	{
		if (_writeProtected || _redoStack.empty())
		{
			return;
		}

		_undoStack.push_back(getEditState());
		const EditState state = _redoStack.back();
		_redoStack.pop_back();
		restoreState(state);
	}

	uint64 iWidgetLineTextEdit::positionFromX(float32 x)
	{
		const float32 local = x - static_cast<float32>(getActualPosX() + getTextOffset());
		if (local <= 0.0f)
		{
			return 0;
		}

		uint64 pos = 0;
		float32 previousWidth = 0.0f;
		const uint64 length = static_cast<uint64>(_text.getLength());
		while (pos < length)
		{
			const uint64 next = nextBoundary(_text, pos);
			const float32 width = getDisplayPosition(next);
			if (local < (previousWidth + width) * 0.5f)
			{
				return pos;
			}
			pos = next;
			previousWidth = width;
		}
		return length;
	}

	void iWidgetLineTextEdit::selectByClick(const iaVector2f &position, bool doubleClick)
	{
		setKeyboardFocus();
		_widgetState = iWidgetState::Pressed;
		_lastMousePressPos.set(position._x, position._y);

		const iaTime now = iaTime::getNow();
		const bool consecutive = _clickCount > 0 &&
								 now - _lastClickTime <= iaTime::fromMilliseconds(500) &&
								 std::abs(position._x - _lastClickPos._x) <= 6.0f &&
								 std::abs(position._y - _lastClickPos._y) <= 6.0f;
		const bool shift = isShiftPressed();

		if (shift)
		{
			_clickCount = 1;
		}
		else if (consecutive)
		{
			_clickCount = _clickCount >= 3 ? 1 : _clickCount + 1;
		}
		else
		{
			_clickCount = doubleClick ? 2 : 1;
		}

		_lastClickTime = now;
		_lastClickPos = position;

		const uint64 pos = positionFromX(position._x);
		const uint64 length = static_cast<uint64>(_text.getLength());

		if (shift)
		{
			moveCursor(pos, true);
		}
		else if (_clickCount == 1 || length == 0)
		{
			moveCursor(pos, false);
		}
		else if (_clickCount == 2 && !_passwordMode)
		{
			const float32 local = position._x - static_cast<float32>(getActualPosX() + getTextOffset());
			uint64 index = pos;
			if (index == length || (index == pos && local < getDisplayPosition(index)))
			{
				if (index > 0)
				{
					index = previousBoundary(_text, index);
				}
			}

			const CharClass target = charClass(_text, index);
			uint64 start = index;
			uint64 end = nextBoundary(_text, index);
			while (start > 0)
			{
				const uint64 previous = previousBoundary(_text, start);
				if (charClass(_text, previous) != target)
				{
					break;
				}
				start = previous;
			}
			while (end < length && charClass(_text, end) == target)
			{
				end = nextBoundary(_text, end);
			}
			setSelection(start, end);
		}
		else
		{
			selectAll();
		}

		_dragging = _clickCount == 1;
	}

	bool iWidgetLineTextEdit::onMouseKeyDown(const iEventMouseKeyDown &event)
	{
		const bool result = iWidget::onMouseKeyDown(event);
		if (result && event.getKey() == iKeyCode::MouseLeft)
		{
			selectByClick(event.getPosition(), false);
		}
		return result;
	}

	bool iWidgetLineTextEdit::onMouseDoubleClick(const iEventMouseKeyDoubleClick &event)
	{
		const bool result = iWidget::onMouseDoubleClick(event);
		if (result && event.getKey() == iKeyCode::MouseLeft)
		{
			selectByClick(event.getPosition(), true);
			_widgetState = iWidgetState::DoubleClicked;
		}
		return result;
	}

	bool iWidgetLineTextEdit::onMouseKeyUp(const iEventMouseKeyUp &event)
	{
		if (event.getKey() == iKeyCode::MouseLeft)
		{
			_dragging = false;
			if (isEnabled() && hasKeyboardFocus() && !isMouseOver() &&
				_widgetState == iWidgetState::Pressed)
			{
				_widgetState = iWidgetState::Standby;
				return true;
			}
		}
		return iWidget::onMouseKeyUp(event);
	}

	void iWidgetLineTextEdit::onMouseMove(const iEventMouseMove &event)
	{
		iWidget::onMouseMove(event);

		if (!_dragging || !isEnabled())
		{
			return;
		}

		const float32 local = event.getPosition()._x - static_cast<float32>(getActualPosX());
		const int32 width = getActualWidth();
		const auto theme = iWidgetManager::getInstance().getTheme();
		const float32 total = theme->getFont()->measureWidth(getDisplayText(), theme->getFontSize());
		const int32 available = std::max(0, width - 6);
		uint64 pos = _cursorPos;

		if (total > static_cast<float32>(available) && width > 0 &&
			(local < 2.0f || local > static_cast<float32>(width - 2)))
		{
			getTextOffset();
			const int64 maxScroll = static_cast<int64>(std::ceil(total - static_cast<float32>(available)));
			const int64 step = std::max<int64>(1, static_cast<int64>(theme->getFontSize()));

			if (local < 2.0f)
			{
				const float32 target = static_cast<float32>(std::max<int64>(0, _scrollOffset - step));
				while (pos > 0 && getDisplayPosition(pos) > target)
				{
					pos = previousBoundary(_text, pos);
				}
			}
			else
			{
				const float32 target = static_cast<float32>(std::min(maxScroll, _scrollOffset + step) + available);
				while (pos < static_cast<uint64>(_text.getLength()))
				{
					const uint64 next = nextBoundary(_text, pos);
					if (getDisplayPosition(next) > target)
					{
						break;
					}
					pos = next;
				}
			}
		}
		else
		{
			const float32 clamped = std::clamp(local, 2.0f, static_cast<float32>(std::max(2, width - 3)));
			pos = positionFromX(static_cast<float32>(getActualPosX()) + clamped);
		}

		if (pos != _cursorPos)
		{
			moveCursor(pos, true);
		}
	}

	iHorizontalAlignment iWidgetLineTextEdit::getHorizontalTextAlignment() const
	{
		return _horizontalTextAlignment;
	}

	iVerticalAlignment iWidgetLineTextEdit::getVerticalTextAlignment() const
	{
		return _verticalTextAlignment;
	}

	void iWidgetLineTextEdit::setHorizontalTextAlignment(iHorizontalAlignment align)
	{
		_horizontalTextAlignment = align;
	}

	void iWidgetLineTextEdit::setVerticalTextAlignment(iVerticalAlignment valign)
	{
		_verticalTextAlignment = valign;
	}

	void iWidgetLineTextEdit::draw()
	{
		if (!isVisible())
		{
			return;
		}

		iWidgetManager::getInstance().getTheme()->draw(this);
	}

	const iaString &iWidgetLineTextEdit::getText() const
	{
		return _text;
	}

	void iWidgetLineTextEdit::setMaxTextLength(int32 chars)
	{
		_maxTextLenght = chars;
		_unlimited = false;
	}

	int32 iWidgetLineTextEdit::getMaxTextLength()
	{
		return getMaxLength();
	}

	void iWidgetLineTextEdit::setMaxLength(int32 chars)
	{
		if (chars < 0)
		{
			return;
		}
		_maxTextLenght = chars;
		_unlimited = chars == 0;
	}

	int32 iWidgetLineTextEdit::getMaxLength() const
	{
		return _unlimited ? 0 : _maxTextLenght;
	}

	void iWidgetLineTextEdit::setPasswordMode(bool passwordMode)
	{
		_passwordMode = passwordMode;
		updateMetrics();
		getTextOffset();
	}

	bool iWidgetLineTextEdit::isPasswordMode() const
	{
		return _passwordMode;
	}

	void iWidgetLineTextEdit::setMaskChar(wchar_t maskChar)
	{
		if (isControl(static_cast<uint32>(maskChar)))
		{
			return;
		}
		_maskChar = maskChar;
		updateMetrics();
		getTextOffset();
	}

	wchar_t iWidgetLineTextEdit::getMaskChar() const
	{
		return _maskChar;
	}

	void iWidgetLineTextEdit::setInputMode(iLineTextEditInputMode mode)
	{
		_inputMode = mode;
	}

	iLineTextEditInputMode iWidgetLineTextEdit::getInputMode() const
	{
		return _inputMode;
	}

	void iWidgetLineTextEdit::setInputFilter(const std::function<bool(wchar_t)> &filter)
	{
		_inputFilter = filter;
	}

	void iWidgetLineTextEdit::setInputValidator(const std::function<bool(const iaString &)> &validator)
	{
		_inputValidator = validator;
	}

	void iWidgetLineTextEdit::setDisallowedCharacters(const iaString &characters)
	{
		_disallowedCharacters = characters;
	}

	const iaString &iWidgetLineTextEdit::getDisallowedCharacters() const
	{
		return _disallowedCharacters;
	}

	void iWidgetLineTextEdit::setChangeEventAtOnce()
	{
		_triggerChangeAtOnce = true;
	}

	void iWidgetLineTextEdit::setChangeEventOnEnterAndLostFocus()
	{
		_triggerChangeAtOnce = false;
	}

	void iWidgetLineTextEdit::onGainedKeyboardFocus()
	{
		_modifiers = 0;
		_textBackup = _text;
		setCursorPos(static_cast<uint64>(_text.getLength()));
	}

	void iWidgetLineTextEdit::handleChanges()
	{
		if (_textBackup != _text)
		{
			_change(this);
		}
	}

	void iWidgetLineTextEdit::onLostKeyboardFocus()
	{
		_dragging = false;
		_clickCount = 0;
		_modifiers = 0;
		_selectionAnchor = _cursorPos;
		_lastEdit = EditKind::None;
		handleChanges();
	}

	void iWidgetLineTextEdit::setText(const iaString &text)
	{
		if (_text != text)
		{
			_text = text;
			_undoStack.clear();
			_redoStack.clear();
			_lastEdit = EditKind::None;
			_selectionAnchor = _cursorPos;
		}

		_cursorPos = alignBoundary(_text, _cursorPos);
		clampPositions();
		if (_selectionAnchor > static_cast<uint64>(_text.getLength()))
		{
			_selectionAnchor = _cursorPos;
		}
		if (iWidgetManager::getInstance().getTheme() != nullptr &&
			iWidgetManager::getInstance().getTheme()->getFont() != nullptr)
		{
			updateMetrics();
		}
	}

} // namespace igor
