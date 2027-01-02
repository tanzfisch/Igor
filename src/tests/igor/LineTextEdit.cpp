// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <iaux/test/iaTest.h>

#include <igor/events/iEventKeyboard.h>
#include <igor/events/iEventMouse.h>
#include <igor/resources/config/iConfig.h>
#include <igor/resources/iFactory.h>
#include <igor/resources/iResourceManager.h>
#include <igor/resources/texture/iTextureFont.h>
#include <igor/system/iClipboard.h>
#include <igor/system/iMouse.h>
#include <igor/ui/iWidgetManager.h>
#include <igor/ui/theme/iWidgetTheme.h>
#include <igor/ui/widgets/iWidgetLineTextEdit.h>

#include <cmath>
#include <memory>
#include <string>
#include <vector>

using namespace igor;
using namespace iaux;

namespace
{
    template <typename Tag, typename Tag::type Member>
    struct LineEditTestAccess
    {
        friend typename Tag::type getLineEditAccess(Tag)
        {
            return Member;
        }
    };

    struct LineEditFactory
    {
        using type = iFactoryPtr(iResourceManager::*)(const iParameters &);
        friend type getLineEditAccess(LineEditFactory);
    };
    template struct LineEditTestAccess<LineEditFactory, &iResourceManager::getFactory>;

    struct LineEditCreateResource
    {
        using type = iResourcePtr(iResourceManager::*)(iFactoryPtr, const iParameters &);
        friend type getLineEditAccess(LineEditCreateResource);
    };
    template struct LineEditTestAccess<LineEditCreateResource, &iResourceManager::createResource>;

    struct LineEditValid
    {
        using type = void (iResource::*)(bool);
        friend type getLineEditAccess(LineEditValid);
    };
    template struct LineEditTestAccess<LineEditValid, &iResource::setValid>;

    struct LineEditFontValid
    {
        typedef bool iTextureFont::* type;
        friend type getLineEditAccess(LineEditFontValid);
    };
    template struct LineEditTestAccess<LineEditFontValid, &iTextureFont::_valid>;

    struct LineEditFontChars
    {
        typedef std::vector<iCharacterDimensions> iTextureFont::* type;
        friend type getLineEditAccess(LineEditFontChars);
    };
    template struct LineEditTestAccess<LineEditFontChars, &iTextureFont::_characters>;

    struct LineEditAlign
    {
        using type = void (iWidgetManager::*)(iWidgetPtr, int32, int32, int32, int32);
        friend type getLineEditAccess(LineEditAlign);
    };
    template struct LineEditTestAccess<LineEditAlign, &iWidgetManager::traverseAlignment>;


    class LineEditTestTheme : public iWidgetTheme
    {
    public:
        iTextureFontPtr _font;

        void draw(iWidgetPicturePtr widget) override
        {
        }

        void draw(iWidgetSpacerPtr widget) override
        {
        }

        void draw(iWidgetTabsPtr widget) override
        {
        }

        void draw(iWidgetButtonPtr widget) override
        {
        }

        void draw(iWidgetLabelPtr widget) override
        {
        }

        void draw(iWidgetCheckBoxPtr widget) override
        {
        }

        void draw(iWidgetTextEditPtr widget) override
        {
        }

        void draw(iDialogPtr dialog) override
        {
        }

        void draw(iWidgetColorPtr widget) override
        {
        }

        void draw(iWidgetGroupBoxPtr widget) override
        {
        }

        void draw(iWidgetLineTextEditPtr widget) override
        {
        }

        void draw(iWidgetNumberChooserPtr widget) override
        {
        }

        void draw(iWidgetSelectBoxPtr widget) override
        {
        }

        void draw(iWidgetSliderPtr widget) override
        {
        }

        void drawSelection(const iaRectanglef &rect) override
        {
        }

        void drawDrag(const iaVector2f &pos, const iDrag &drag) override
        {
        }

        float32 getDialogTitleHeight() const override
        {
            return 0;
        }

        float32 getDialogFrameWidth() const override
        {
            return 0;
        }

        float32 getFontSize() const override
        {
            return 14.0f * iWidget::getScale();
        }

        iTextureFontPtr getFont() const override
        {
            return _font;
        }

        void drawTooltip(const iaVector2f &pos, const iaString &text) override
        {
        }

        void drawGridCell(const iaRectanglef &rect, iWidgetState state) override
        {
        }

        void drawGridHighlight(const iaRectanglef &rect) override
        {
        }

        void drawGridSelection(const iaRectanglef &rect) override
        {
        }

        void drawGraphFrame(const iaRectanglef &rect, iWidgetState state, bool enabled) override
        {
        }

        void drawGraphGridlines(const iaRectanglef &rect, float32 lineWidth, const std::vector<iaVector2f> &verticalLines, const std::vector<iaVector2f> &horizontalLines, bool enabled) override
        {
        }

        void drawGraphLabels(const iaRectanglef &rect, const std::vector<iaVector2f> &verticalLines, const std::vector<iaVector2f> &horizontalLines, bool enabled) override
        {
        }

        void drawGraph(const iaRectanglef &rect, const iaColor4f &lineColor, const iaColor4f &pointColor, float32 lineWidth, float32 pointSize, const std::vector<iaVector2f> &points) override
        {
        }

        void drawButton(const iaRectanglef &rect, const iaString &text, iHorizontalAlignment align, iVerticalAlignment valign, iTexturePtr texture, iTexturePtr icon, iWidgetState state, bool enabled, bool checked) override
        {
        }

        void drawButton(const iaRectanglef &rect, const iaColor4f &color, iWidgetState state, bool enabled, bool checked) override
        {
        }

        void drawGradient(const iaRectanglef &rect, const iaKeyFrameGraphColor4f &gradient) override
        {
        }

        void drawBackgroundFrame(const iaRectanglef &rect, iWidgetState state, bool enabled) override
        {
        }

        void drawPicture(const iaRectanglef &rect, iTexturePtr texture, iWidgetState state, bool active) override
        {
        }

        void drawText(const iaRectanglef &rect, const iaString &text, int32 textwidth) override
        {
        }

        void drawShadowRect(const iaRectanglef &rect) override
        {
        }
    };

    class LineEditTestWidget : public iWidgetLineTextEdit
    {
    public:
        using iWidget::setKeyboardFocus;
        using iWidget::resetKeyboardFocus;
        using iWidget::onASCII;
        using iWidget::onKeyDown;
        using iWidget::onKeyUp;
        using iWidget::onMouseKeyDown;
        using iWidget::onMouseKeyUp;
        using iWidget::onMouseDoubleClick;
        using iWidget::onMouseMove;
        using iWidget::updateAlignment;
        using iWidget::_isMouseOver;
    };

    struct LineEditListener
    {
        int32 _changes = 0;

        void onChange(const iWidgetPtr source)
        {
            ++_changes;
        }
    };

    struct LineEditFixture
    {
        iWidgetThemePtr _previousTheme;
        LineEditTestWidget *_edit = nullptr;

        LineEditFixture(const iaString &text = "", int32 width = 300)
        {
            if (!iConfig::isInstantiated())
            {
                iConfig::createInstance();
            }
            if (!iResourceManager::isInstantiated())
            {
                iResourceManager::createInstance();
            }
            if (!iWidgetManager::isInstantiated())
            {
                iWidgetManager::createInstance();
            }
            if (!iMouse::isInstantiated())
            {
                iMouse::createInstance();
            }

            auto &manager = iWidgetManager::getInstance();
            _previousTheme = manager.getTheme();
            static auto *sharedTheme = new std::shared_ptr<LineEditTestTheme>();
            if (!*sharedTheme)
            {
                    iParameters parameters({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_TEXTURE}, {IGOR_RESOURCE_PARAM_GENERATE, true}});
                    auto &resources = iResourceManager::getInstance();
                    auto factory = (resources.*getLineEditAccess(LineEditFactory()))(parameters);
                    auto texture = std::dynamic_pointer_cast<iTexture>((resources.*getLineEditAccess(LineEditCreateResource()))(factory, parameters));
                    (texture.get()->*getLineEditAccess(LineEditValid()))(true);

                    auto theme = std::make_shared<LineEditTestTheme>();
                    theme->_font = iTextureFont::create(texture);
                    iCharacterDimensions character;
                    character._characterOffset = 0.5f;
                    theme->_font.get()->*getLineEditAccess(LineEditFontChars()) = std::vector<iCharacterDimensions>(128, character);
                    theme->_font.get()->*getLineEditAccess(LineEditFontValid()) = true;
                *sharedTheme = theme;
            }
            auto theme = *sharedTheme;
            manager.setTheme(theme);

            if (!iClipboard::isInstantiated())
            {
                iClipboard::createInstance();
            }

            _edit = new LineEditTestWidget();
            resize(width);
            _edit->setText(text);
            _edit->setKeyboardFocus();
        }

        ~LineEditFixture()
        {
            if (_edit != nullptr)
            {
                if (_edit->hasKeyboardFocus())
                {
                    _edit->resetKeyboardFocus();
                }
                delete _edit;
            }
            iWidgetManager::getInstance().setTheme(_previousTheme);
        }

        void resize(int32 width)
        {
            _edit->setHorizontalAlignment(iHorizontalAlignment::Stretch);
            _edit->setVerticalAlignment(iVerticalAlignment::Stretch);
            (iWidgetManager::getInstance().*getLineEditAccess(LineEditAlign()))(_edit, 10, 10, width, 24);
        }

        bool key(iKeyCode key, bool shift = false, bool ctrl = false, bool right = false)
        {
            const iKeyCode shiftKey = right ? iKeyCode::RShift : iKeyCode::LShift;
            const iKeyCode ctrlKey = right ? iKeyCode::RControl : iKeyCode::LControl;
            if (shift)
            {
                _edit->onKeyDown(iEventKeyDown(nullptr, shiftKey));
            }
            if (ctrl)
            {
                _edit->onKeyDown(iEventKeyDown(nullptr, ctrlKey));
            }
            const bool result = _edit->onKeyDown(iEventKeyDown(nullptr, key));
            _edit->onKeyUp(iEventKeyUp(nullptr, key));
            if (ctrl)
            {
                _edit->onKeyUp(iEventKeyUp(nullptr, ctrlKey));
            }
            if (shift)
            {
                _edit->onKeyUp(iEventKeyUp(nullptr, shiftKey));
            }
            return result;
        }

        void ctrl(iKeyCode k)
        {
            key(k, false, true);
        }

        void type(const std::string &text)
        {
            iaString decoded(text.c_str());
            for (int64 i = 0; i < decoded.getLength(); ++i)
            {
                const uint32 codePoint = static_cast<uint32>(decoded[i]);
                if (codePoint < 128)
                {
                    _edit->onASCII(iEventKeyASCII(nullptr, static_cast<char>(codePoint)));
                }
                else
                {
                    _edit->onASCII(iEventKeyASCII(nullptr, 0, codePoint));
                }
            }
        }

        void paste(const iaString &text)
        {
            iClipboard::getInstance().copyText(text);
            ctrl(iKeyCode::V);
        }

        iaVector2f at(float32 x)
        {
            return iaVector2f(_edit->getActualPosX() + x, _edit->getActualPosY() + 12.0f);
        }

        iaVector2f caret(float32 index)
        {
            return at(2.0f + index * 7.0f);
        }

        void move(const iaVector2f &position)
        {
            _edit->onMouseMove(iEventMouseMove(nullptr, position, position));
        }

        void down(const iaVector2f &position)
        {
            move(position);
            _edit->onMouseKeyDown(iEventMouseKeyDown(nullptr, iKeyCode::MouseLeft, position));
        }

        void up(const iaVector2f &position)
        {
            _edit->onMouseKeyUp(iEventMouseKeyUp(nullptr, iKeyCode::MouseLeft, position));
        }

        void resetClicks()
        {
            _edit->onKeyDown(iEventKeyDown(nullptr, iKeyCode::Undefined));
        }
    };

    struct LineEditClipboardGuard
    {
        bool _hadText = false;
        iaString _text;

        LineEditClipboardGuard()
        {
            if (!iClipboard::isInstantiated())
            {
                iClipboard::createInstance();
            }
            auto &clipboard = iClipboard::getInstance();
            _hadText = clipboard.has(iClipboardDataFormat::Text);
            if (_hadText)
            {
                _text = clipboard.pasteText();
            }
        }

        ~LineEditClipboardGuard()
        {
            if (_hadText)
            {
                iClipboard::getInstance().copyText(_text);
            }
        }
    };
}

IAUX_TEST(LineTextEditTests, LegacyBehaviorAndDefaults)
{
    LineEditFixture f("hello");
    auto e = f._edit;
    IAUX_EXPECT_EQUAL(e->getMaxTextLength(), 20);
    IAUX_EXPECT_EQUAL(e->getMaxLength(), 20);
    IAUX_EXPECT_TRUE(e->getInputMode() == iLineTextEditInputMode::Text);
    IAUX_EXPECT_FALSE(e->isPasswordMode());
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(5));
    f.type(" -1.2/ab");
    IAUX_EXPECT_EQUAL(e->getText(), "hello -1.2/ab");

    LineEditListener listener;
    e->getChangeEvent().add(iChangeDelegate(&listener, &LineEditListener::onChange));
    f.key(iKeyCode::Return);
    IAUX_EXPECT_FALSE(e->hasKeyboardFocus());
    IAUX_EXPECT_EQUAL(listener._changes, 1);

    e->setKeyboardFocus();
    f.type("xyz");
    IAUX_EXPECT_EQUAL(e->getText(), "hello -1.2/abxyz");
    f.key(iKeyCode::ESC);
    IAUX_EXPECT_EQUAL(e->getText(), "hello -1.2/ab");
    IAUX_EXPECT_FALSE(e->hasKeyboardFocus());
    e->getChangeEvent().remove(iChangeDelegate(&listener, &LineEditListener::onChange));
}

IAUX_TEST(LineTextEditTests, KeyboardNavigationAndWordJumps)
{
    LineEditFixture f("alpha beta, gamma");
    auto e = f._edit;
    f.key(iKeyCode::Home);
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(0));
    f.key(iKeyCode::Left);
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(0));
    f.key(iKeyCode::Right);
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(1));
    f.ctrl(iKeyCode::Right);
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(5));
    f.ctrl(iKeyCode::Right);
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(10));
    f.ctrl(iKeyCode::Right);
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(11));
    f.ctrl(iKeyCode::Right);
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(17));
    f.ctrl(iKeyCode::Right);
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(17));
    f.ctrl(iKeyCode::Left);
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(12));
    f.ctrl(iKeyCode::Left);
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(10));
    f.ctrl(iKeyCode::Left);
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(6));
    f.ctrl(iKeyCode::Left);
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(0));
    f.ctrl(iKeyCode::Left);
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(0));
    f.key(iKeyCode::End);
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(17));
    f.key(iKeyCode::Right);
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(17));
    IAUX_EXPECT_FALSE(e->hasSelection());
}

IAUX_TEST(LineTextEditTests, KeyboardSelection)
{
    LineEditFixture f("one two three");
    auto e = f._edit;
    e->setCursorPos(4);
    f.key(iKeyCode::Right, true);
    f.key(iKeyCode::Right, true);
    IAUX_EXPECT_EQUAL(e->getSelectedText(), "tw");
    f.key(iKeyCode::Left, true);
    IAUX_EXPECT_EQUAL(e->getSelectedText(), "t");
    f.key(iKeyCode::Left, true);
    IAUX_EXPECT_FALSE(e->hasSelection());
    f.key(iKeyCode::Left, true);
    IAUX_EXPECT_EQUAL(e->getSelectedText(), " ");
    f.key(iKeyCode::Home, true);
    IAUX_EXPECT_EQUAL(e->getSelectedText(), "one ");
    IAUX_EXPECT_EQUAL(e->getSelectionStart(), static_cast<uint64>(0));
    IAUX_EXPECT_EQUAL(e->getSelectionEnd(), static_cast<uint64>(4));
    f.key(iKeyCode::End, true);
    IAUX_EXPECT_EQUAL(e->getSelectedText(), "two three");

    f.key(iKeyCode::Home);
    IAUX_EXPECT_FALSE(e->hasSelection());
    f.key(iKeyCode::Right, true, true);
    IAUX_EXPECT_EQUAL(e->getSelectedText(), "one");
    f.key(iKeyCode::Right, true, true);
    IAUX_EXPECT_EQUAL(e->getSelectedText(), "one two");
    f.key(iKeyCode::Left, true, true);
    IAUX_EXPECT_EQUAL(e->getSelectedText(), "one ");

    f.key(iKeyCode::Right);
    IAUX_EXPECT_FALSE(e->hasSelection());
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(4));
    f.key(iKeyCode::A, false, true, true);
    IAUX_EXPECT_EQUAL(e->getSelectedText(), "one two three");
    f.key(iKeyCode::Left);
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(0));
    IAUX_EXPECT_FALSE(e->hasSelection());
}

IAUX_TEST(LineTextEditTests, TypingAndDeletingReplaceSelection)
{
    LineEditFixture f("hello world");
    auto e = f._edit;
    e->setSelection(0, 5);
    f.type("H");
    IAUX_EXPECT_EQUAL(e->getText(), "H world");
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(1));
    IAUX_EXPECT_FALSE(e->hasSelection());

    e->setSelection(7, 1);
    f.key(iKeyCode::Backspace);
    IAUX_EXPECT_EQUAL(e->getText(), "H");
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(1));

    f.type("abc");
    e->selectAll();
    f.key(iKeyCode::Delete);
    IAUX_EXPECT_EQUAL(e->getText(), "");

    f.key(iKeyCode::Backspace);
    f.key(iKeyCode::Delete);
    IAUX_EXPECT_EQUAL(e->getText(), "");

    e->setText("abcdef");
    e->setCursorPos(0);
    f.key(iKeyCode::Backspace);
    IAUX_EXPECT_EQUAL(e->getText(), "abcdef");
    e->setCursorPos(6);
    f.key(iKeyCode::Delete);
    IAUX_EXPECT_EQUAL(e->getText(), "abcdef");
}

IAUX_TEST(LineTextEditTests, MouseClickAndDragSelection)
{
    LineEditFixture f("hello world");
    auto e = f._edit;
    e->resetKeyboardFocus();

    f.down(f.caret(2));
    f.move(f.caret(5));
    f.move(f.caret(7));
    f.up(f.caret(7));
    IAUX_EXPECT_TRUE(e->hasKeyboardFocus());
    IAUX_EXPECT_EQUAL(e->getSelectedText(), "llo w");

    f.move(f.caret(9));
    IAUX_EXPECT_EQUAL(e->getSelectedText(), "llo w");

    f.resetClicks();
    f.down(f.caret(8));
    f.move(f.at(-30));
    f.up(f.at(-30));
    IAUX_EXPECT_EQUAL(e->getSelectedText(), "hello wo");
    IAUX_EXPECT_TRUE(e->hasKeyboardFocus());

    f.resetClicks();
    f.down(f.at(2.0f + 3.0f * 7.0f + 4.0f));
    f.up(f.at(2.0f + 3.0f * 7.0f + 4.0f));
    IAUX_EXPECT_FALSE(e->hasSelection());
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(4));

    f.resetClicks();
    e->onKeyDown(iEventKeyDown(nullptr, iKeyCode::LShift));
    f.down(f.at(280));
    f.up(f.at(280));
    e->onKeyUp(iEventKeyUp(nullptr, iKeyCode::LShift));
    IAUX_EXPECT_EQUAL(e->getSelectedText(), "o world");
}

IAUX_TEST(LineTextEditTests, DoubleAndTripleClickSelection)
{
    LineEditFixture f("hello wörld, again");
    auto e = f._edit;
    const auto p = f.caret(8);

    f.down(p);
    f.up(p);
    e->onMouseDoubleClick(iEventMouseKeyDoubleClick(nullptr, iKeyCode::MouseLeft, p));
    f.up(p);
    IAUX_EXPECT_EQUAL(e->getSelectedText(), "wörld");

    e->onMouseDoubleClick(iEventMouseKeyDoubleClick(nullptr, iKeyCode::MouseLeft, p));
    f.up(p);
    IAUX_EXPECT_EQUAL(e->getSelectedText(), "hello wörld, again");

    f.resetClicks();
    const auto end = f.at(280);
    f.down(end);
    f.up(end);
    e->onMouseDoubleClick(iEventMouseKeyDoubleClick(nullptr, iKeyCode::MouseLeft, end));
    f.up(end);
    IAUX_EXPECT_EQUAL(e->getSelectedText(), "again");
    f.down(end);
    f.up(end);
    IAUX_EXPECT_EQUAL(e->getSelectedText(), "hello wörld, again");

    f.resetClicks();
    e->setText("");
    f.down(f.caret(0));
    f.up(f.caret(0));
    e->onMouseDoubleClick(iEventMouseKeyDoubleClick(nullptr, iKeyCode::MouseLeft, f.caret(0)));
    f.up(f.caret(0));
    IAUX_EXPECT_FALSE(e->hasSelection());
}

IAUX_TEST(LineTextEditTests, HorizontalScrollingKeepsCaretVisible)
{
    LineEditFixture f("abcdefghijklmnopqrstuvwxyz0123456789", 100);
    auto e = f._edit;
    f.key(iKeyCode::End);

    const auto caretVisible = [&]()
    {
        const float32 x = static_cast<float32>(e->getTextOffset()) + e->getDisplayPosition(e->getCursorPos());
        return x >= 0.0f && x + 2.0f <= 100.0f;
    };

    IAUX_EXPECT_TRUE(e->getScrollOffset() > 0);
    IAUX_EXPECT_TRUE(caretVisible());

    f.key(iKeyCode::Left);
    f.key(iKeyCode::Left);
    IAUX_EXPECT_TRUE(caretVisible());
    IAUX_EXPECT_TRUE(e->getScrollOffset() > 0);

    const int64 before = e->getScrollOffset();
    f.down(f.at(2 + 14));
    f.up(f.at(2 + 14));
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(std::lround((before + 14) / 7.0)));

    f.key(iKeyCode::Home);
    IAUX_EXPECT_EQUAL(e->getScrollOffset(), static_cast<int64>(0));
    IAUX_EXPECT_TRUE(caretVisible());

    f.resetClicks();
    f.down(f.caret(2));
    f.move(f.at(150));
    IAUX_EXPECT_TRUE(e->getScrollOffset() > 0);
    f.up(f.at(150));

    for (auto alignment : {iHorizontalAlignment::Center, iHorizontalAlignment::Right, iHorizontalAlignment::Left})
    {
        e->setHorizontalTextAlignment(alignment);
        f.key(iKeyCode::End);
        IAUX_EXPECT_TRUE(caretVisible());
        f.key(iKeyCode::Home);
        IAUX_EXPECT_TRUE(caretVisible());
    }

    f.key(iKeyCode::End);
    f.resize(500);
    f.key(iKeyCode::End);
    IAUX_EXPECT_EQUAL(e->getScrollOffset(), static_cast<int64>(0));
}

IAUX_TEST(LineTextEditTests, ClipboardCopyCutAndPaste)
{
    LineEditClipboardGuard guard;
    LineEditFixture f("hello world");
    auto e = f._edit;
    auto &clipboard = iClipboard::getInstance();

    clipboard.copyText("unchanged");
    f.ctrl(iKeyCode::C);
    f.ctrl(iKeyCode::X);
    IAUX_EXPECT_EQUAL(clipboard.pasteText(), "unchanged");
    IAUX_EXPECT_EQUAL(e->getText(), "hello world");

    e->setSelection(11, 6);
    f.ctrl(iKeyCode::C);
    IAUX_EXPECT_EQUAL(clipboard.pasteText(), "world");
    IAUX_EXPECT_EQUAL(e->getText(), "hello world");

    e->setSelection(0, 5);
    f.ctrl(iKeyCode::X);
    IAUX_EXPECT_EQUAL(clipboard.pasteText(), "hello");
    IAUX_EXPECT_EQUAL(e->getText(), " world");
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(0));

    f.key(iKeyCode::End);
    f.paste("!");
    IAUX_EXPECT_EQUAL(e->getText(), " world!");

    e->setSelection(1, 6);
    f.paste("Grüße 😀");
    IAUX_EXPECT_EQUAL(e->getText(), " Grüße 😀!");

    e->setSelection(1, e->getText().getLength());
    f.ctrl(iKeyCode::C);
    IAUX_EXPECT_EQUAL(clipboard.pasteText(), "Grüße 😀!");

    e->selectAll();
    f.paste("a\r\nb\tc\n");
    IAUX_EXPECT_EQUAL(e->getText(), "abc");

    e->selectAll();
    f.paste("\n\r");
    IAUX_EXPECT_EQUAL(e->getText(), "abc");
    IAUX_EXPECT_TRUE(e->hasSelection());

    e->selectAll();
    f.paste("");
    IAUX_EXPECT_EQUAL(e->getText(), "abc");
}

IAUX_TEST(LineTextEditTests, WriteProtectedAndDisabled)
{
    LineEditClipboardGuard guard;
    LineEditFixture f("locked");
    auto e = f._edit;
    e->setWriteProtected(true);
    e->selectAll();
    f.type("x");
    f.paste("pasted");
    f.ctrl(iKeyCode::X);
    f.ctrl(iKeyCode::Z);
    IAUX_EXPECT_EQUAL(e->getText(), "locked");
    f.ctrl(iKeyCode::C);
    IAUX_EXPECT_EQUAL(iClipboard::getInstance().pasteText(), "locked");

    e->setWriteProtected(false);
    e->setEnabled(false);
    f.type("y");
    f.key(iKeyCode::Backspace);
    IAUX_EXPECT_EQUAL(e->getText(), "locked");
}

IAUX_TEST(LineTextEditTests, UndoRedoCoalescesConsecutiveEdits)
{
    LineEditFixture f;
    auto e = f._edit;
    f.type("abc");
    f.type("def");
    IAUX_EXPECT_EQUAL(e->getText(), "abcdef");

    f.key(iKeyCode::Backspace);
    f.key(iKeyCode::Backspace);
    IAUX_EXPECT_EQUAL(e->getText(), "abcd");

    f.key(iKeyCode::Home);
    f.key(iKeyCode::Delete);
    f.key(iKeyCode::Delete);
    IAUX_EXPECT_EQUAL(e->getText(), "cd");

    f.ctrl(iKeyCode::Z);
    IAUX_EXPECT_EQUAL(e->getText(), "abcd");
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(0));
    f.ctrl(iKeyCode::Z);
    IAUX_EXPECT_EQUAL(e->getText(), "abcdef");
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(6));
    f.ctrl(iKeyCode::Z);
    IAUX_EXPECT_EQUAL(e->getText(), "");
    f.ctrl(iKeyCode::Z);
    IAUX_EXPECT_EQUAL(e->getText(), "");

    f.ctrl(iKeyCode::Y);
    IAUX_EXPECT_EQUAL(e->getText(), "abcdef");
    f.key(iKeyCode::Z, true, true);
    IAUX_EXPECT_EQUAL(e->getText(), "abcd");

    f.type("X");
    IAUX_EXPECT_EQUAL(e->getText(), "Xabcd");
    f.ctrl(iKeyCode::Y);
    IAUX_EXPECT_EQUAL(e->getText(), "Xabcd");
    f.ctrl(iKeyCode::Z);
    IAUX_EXPECT_EQUAL(e->getText(), "abcd");
}

IAUX_TEST(LineTextEditTests, UndoSeparatesMovementPasteAndReplacement)
{
    LineEditClipboardGuard guard;
    LineEditFixture f;
    auto e = f._edit;
    f.type("ab");
    f.key(iKeyCode::Left);
    f.key(iKeyCode::Right);
    f.type("c");
    f.paste("12");
    f.paste("34");
    IAUX_EXPECT_EQUAL(e->getText(), "abc1234");

    e->setSelection(0, 3);
    f.type("Z");
    IAUX_EXPECT_EQUAL(e->getText(), "Z1234");
    e->setSelection(1, 3);
    f.ctrl(iKeyCode::X);
    IAUX_EXPECT_EQUAL(e->getText(), "Z34");

    f.ctrl(iKeyCode::Z);
    IAUX_EXPECT_EQUAL(e->getText(), "Z1234");
    IAUX_EXPECT_EQUAL(e->getSelectedText(), "12");
    f.ctrl(iKeyCode::Z);
    IAUX_EXPECT_EQUAL(e->getText(), "abc1234");
    IAUX_EXPECT_EQUAL(e->getSelectedText(), "abc");
    f.ctrl(iKeyCode::Z);
    IAUX_EXPECT_EQUAL(e->getText(), "abc12");
    f.ctrl(iKeyCode::Z);
    IAUX_EXPECT_EQUAL(e->getText(), "abc");
    f.ctrl(iKeyCode::Z);
    IAUX_EXPECT_EQUAL(e->getText(), "ab");
    f.ctrl(iKeyCode::Z);
    IAUX_EXPECT_EQUAL(e->getText(), "");

    e->setText("external");
    f.ctrl(iKeyCode::Y);
    f.ctrl(iKeyCode::Z);
    IAUX_EXPECT_EQUAL(e->getText(), "external");

    e->setText("a");
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(0));
}

IAUX_TEST(LineTextEditTests, MaximumLength)
{
    LineEditClipboardGuard guard;
    LineEditFixture f;
    auto e = f._edit;
    f.type("123456789012345678901234");
    IAUX_EXPECT_EQUAL(e->getText(), "12345678901234567890");

    e->selectAll();
    f.type("z");
    IAUX_EXPECT_EQUAL(e->getText(), "z");

    e->setMaxLength(0);
    IAUX_EXPECT_EQUAL(e->getMaxLength(), 0);
    f.type("123456789012345678901234567890");
    IAUX_EXPECT_EQUAL(e->getText().getLength(), static_cast<int64>(31));

    e->setText("");
    e->setMaxLength(4);
    f.paste("ä😀ö€xyz");
    IAUX_EXPECT_EQUAL(e->getText(), "ä😀ö€");
    f.type("q");
    IAUX_EXPECT_EQUAL(e->getText(), "ä😀ö€");

    e->setSelection(1, 3);
    f.paste("ABCD");
    IAUX_EXPECT_EQUAL(e->getText(), "äAB€");

    e->setMaxTextLength(5);
    IAUX_EXPECT_EQUAL(e->getMaxLength(), 5);
    f.type("123");
    IAUX_EXPECT_EQUAL(e->getText().getLength(), static_cast<int64>(5));

    e->setText("programmatic text longer than limit");
    IAUX_EXPECT_EQUAL(e->getText(), "programmatic text longer than limit");
}

IAUX_TEST(LineTextEditTests, PasswordMasking)
{
    LineEditClipboardGuard guard;
    LineEditFixture f("secret");
    auto e = f._edit;
    IAUX_EXPECT_EQUAL(e->getDisplayText(), "secret");

    e->setPasswordMode(true);
    IAUX_EXPECT_TRUE(e->isPasswordMode());
    IAUX_EXPECT_EQUAL(e->getDisplayText(), "******");
    IAUX_EXPECT_EQUAL(e->getText(), "secret");

    e->setMaskChar(L'#');
    f.type("ä");
    IAUX_EXPECT_EQUAL(e->getDisplayText(), "#######");

    e->selectAll();
    iClipboard::getInstance().copyText("sentinel");
    f.ctrl(iKeyCode::C);
    f.ctrl(iKeyCode::X);
    IAUX_EXPECT_EQUAL(iClipboard::getInstance().pasteText(), "sentinel");
    IAUX_EXPECT_EQUAL(e->getText(), "secretä");

    f.paste("new");
    IAUX_EXPECT_EQUAL(e->getText(), "new");
    IAUX_EXPECT_EQUAL(e->getDisplayText(), "###");

    e->setPasswordMode(false);
    IAUX_EXPECT_EQUAL(e->getDisplayText(), "new");
}

IAUX_TEST(LineTextEditTests, IntegerInputMode)
{
    LineEditClipboardGuard guard;
    LineEditFixture f;
    auto e = f._edit;
    e->setMaxLength(0);
    e->setInputMode(iLineTextEditInputMode::Integer);

    f.type("a-1.2-3");
    IAUX_EXPECT_EQUAL(e->getText(), "-123");
    f.key(iKeyCode::Home);
    f.key(iKeyCode::Right);
    f.type("-");
    IAUX_EXPECT_EQUAL(e->getText(), "-123");

    e->selectAll();
    f.paste("+9x8.7-6");
    IAUX_EXPECT_EQUAL(e->getText(), "9876");

    e->selectAll();
    f.paste("-4-5");
    IAUX_EXPECT_EQUAL(e->getText(), "-45");

    e->selectAll();
    f.paste("invalid");
    IAUX_EXPECT_EQUAL(e->getText(), "-45");
    IAUX_EXPECT_TRUE(e->hasSelection());

    e->setText("123");
    e->setCursorPos(0);
    f.type("-");
    IAUX_EXPECT_EQUAL(e->getText(), "-123");
}

IAUX_TEST(LineTextEditTests, UnsignedIntegerInputMode)
{
    LineEditClipboardGuard guard;
    LineEditFixture f;
    auto e = f._edit;
    e->setInputMode(iLineTextEditInputMode::UnsignedInteger);
    f.type("-12.3+ä4");
    IAUX_EXPECT_EQUAL(e->getText(), "1234");
    f.paste(" -5,6.7 ");
    IAUX_EXPECT_EQUAL(e->getText(), "1234567");
    f.key(iKeyCode::Home);
    f.type("-");
    IAUX_EXPECT_EQUAL(e->getText(), "1234567");
}

IAUX_TEST(LineTextEditTests, DecimalInputMode)
{
    LineEditClipboardGuard guard;
    LineEditFixture f;
    auto e = f._edit;
    e->setInputMode(iLineTextEditInputMode::Decimal);
    f.type("-12.3.4-a");
    IAUX_EXPECT_EQUAL(e->getText(), "-12.34");

    e->selectAll();
    f.paste("5.6.7");
    IAUX_EXPECT_EQUAL(e->getText(), "5.67");

    e->setSelection(1, 2);
    f.paste(".");
    IAUX_EXPECT_EQUAL(e->getText(), "5.67");

    e->setSelection(0, 2);
    f.paste("-8.");
    IAUX_EXPECT_EQUAL(e->getText(), "-8.67");

    e->setText("");
    e->setCursorPos(0);
    f.type(".5");
    IAUX_EXPECT_EQUAL(e->getText(), ".5");
}

IAUX_TEST(LineTextEditTests, CustomFilters)
{
    LineEditClipboardGuard guard;
    LineEditFixture f;
    auto e = f._edit;
    e->setDisallowedCharacters("/\\:ä");
    f.type("a/b\\c:äö");
    IAUX_EXPECT_EQUAL(e->getText(), "abcö");
    f.paste("/d:e");
    IAUX_EXPECT_EQUAL(e->getText(), "abcöde");

    e->setText("");
    e->setCursorPos(0);
    e->setDisallowedCharacters("");
    e->setInputFilter([](wchar_t character)
                      {
                          return (character >= L'0' && character <= L'9') ||
                                 (character >= L'A' && character <= L'F') ||
                                 character == L'ü';
                      });
    f.type("0AZü!");
    f.paste("fF9");
    IAUX_EXPECT_EQUAL(e->getText(), "0AüF9");

    e->setInputFilter(nullptr);
    e->setInputMode(iLineTextEditInputMode::UnsignedInteger);
    e->setDisallowedCharacters("0");
    e->setText("");
    e->setCursorPos(0);
    f.paste("10203");
    IAUX_EXPECT_EQUAL(e->getText(), "123");

    e->setInputMode(iLineTextEditInputMode::Text);
    e->setDisallowedCharacters("");
    e->setText("");
    e->setInputValidator([](const iaString &text)
                         {
                             return text.getLength() == 0 || text[0] != L'_';
                         });
    e->setCursorPos(0);
    f.type("_");
    IAUX_EXPECT_EQUAL(e->getText(), "");
    f.type("a_");
    IAUX_EXPECT_EQUAL(e->getText(), "a_");
    e->setSelection(0, 1);
    f.paste("_x");
    IAUX_EXPECT_EQUAL(e->getText(), "a_");
    IAUX_EXPECT_TRUE(e->hasSelection());

    e->setInputValidator(nullptr);
    f.type("€");
    IAUX_EXPECT_EQUAL(e->getText(), "€_");
}

IAUX_TEST(LineTextEditTests, UnicodeCursorMovementAndDeletion)
{
    LineEditClipboardGuard guard;
    const iaString text("aä€😀éz");
    LineEditFixture f(text);
    auto e = f._edit;

    const std::vector<uint64> positions = {0, 1, 2, 3, 4, 6, 7};
    IAUX_EXPECT_EQUAL(static_cast<uint64>(text.getLength()), positions.back());

    f.key(iKeyCode::Home);
    for (size_t i = 1; i < positions.size(); ++i)
    {
        f.key(iKeyCode::Right);
        IAUX_EXPECT_EQUAL(e->getCursorPos(), positions[i]);
    }
    for (size_t i = positions.size() - 1; i > 0; --i)
    {
        f.key(iKeyCode::Left);
        IAUX_EXPECT_EQUAL(e->getCursorPos(), positions[i - 1]);
    }

    e->setCursorPos(5);
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(4));

    e->setCursorPos(3);
    f.key(iKeyCode::Right, true);
    IAUX_EXPECT_EQUAL(e->getSelectedText(), "😀");
    f.key(iKeyCode::Right, true);
    IAUX_EXPECT_EQUAL(e->getSelectedText(), "😀é");

    f.key(iKeyCode::End);
    f.key(iKeyCode::Backspace);
    IAUX_EXPECT_EQUAL(e->getText(), "aä€😀é");
    f.key(iKeyCode::Backspace);
    IAUX_EXPECT_EQUAL(e->getText(), "aä€😀");
    f.key(iKeyCode::Backspace);
    IAUX_EXPECT_EQUAL(e->getText(), "aä€");

    f.key(iKeyCode::Home);
    f.key(iKeyCode::Right);
    f.key(iKeyCode::Delete);
    IAUX_EXPECT_EQUAL(e->getText(), "a€");

    f.ctrl(iKeyCode::Z);
    IAUX_EXPECT_EQUAL(e->getText(), "aä€");
    f.ctrl(iKeyCode::Z);
    IAUX_EXPECT_EQUAL(e->getText(), text);

    e->setText("Grüße миру 日本語");
    e->setCursorPos(0);
    f.ctrl(iKeyCode::Right);
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(5));
    f.key(iKeyCode::Right, true, true);
    IAUX_EXPECT_EQUAL(e->getSelectedText(), " миру");

    e->setText("");
    e->setCursorPos(0);
    f.type("äöü😀");
    IAUX_EXPECT_EQUAL(e->getText(), "äöü😀");
    IAUX_EXPECT_EQUAL(e->getCursorPos(), static_cast<uint64>(4));
    f.ctrl(iKeyCode::Z);
    IAUX_EXPECT_EQUAL(e->getText(), "");
}

IAUX_TEST(LineTextEditTests, ImmediateChangeEvents)
{
    LineEditClipboardGuard guard;
    LineEditFixture f;
    auto e = f._edit;
    e->setChangeEventAtOnce();
    LineEditListener listener;
    e->getChangeEvent().add(iChangeDelegate(&listener, &LineEditListener::onChange));

    f.type("a");
    IAUX_EXPECT_EQUAL(listener._changes, 1);
    f.paste("b");
    IAUX_EXPECT_EQUAL(listener._changes, 2);
    f.ctrl(iKeyCode::Z);
    IAUX_EXPECT_EQUAL(listener._changes, 3);
    IAUX_EXPECT_EQUAL(e->getText(), "a");

    e->getChangeEvent().remove(iChangeDelegate(&listener, &LineEditListener::onChange));
}
