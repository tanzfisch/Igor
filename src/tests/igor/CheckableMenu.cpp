#include <iaux/test/iaTest.h>
#include <iaux/system/iaConsole.h>


#include <igor/entities/iEntitySystemModule.h>
#include <igor/events/iEventKeyboard.h>
#include <igor/events/iEventMouse.h>
#include <igor/resources/config/iConfig.h>
#include <igor/resources/iFactory.h>
#include <igor/resources/iResourceManager.h>
#include <igor/resources/texture/iTextureFont.h>
#include <igor/system/iMouse.h>
#include <igor/system/iTimer.h>
#include <igor/ui/dialogs/iDialogMenu.h>
#include <igor/ui/iWidgetManager.h>
#include <igor/ui/widgets/iWidgetMenu.h>
#include <igor/ui/widgets/iWidgetMenuCheckItem.h>



#include <algorithm>
#include <map>
#include <memory>
#include <vector>

using namespace igor;

namespace
{
    template <typename Tag, typename Tag::type Member>
    struct CheckableMenuTestAccess
    {
        friend typename Tag::type getCheckableMenuTestAccess(Tag)
        {
            return Member;
        }
    };

    struct CheckableMenuTestGetFactory
    {
        typedef iFactoryPtr (iResourceManager::*type)(const iParameters &);
        friend type getCheckableMenuTestAccess(CheckableMenuTestGetFactory);
    };

    struct CheckableMenuTestCreateResource
    {
        typedef iResourcePtr (iResourceManager::*type)(iFactoryPtr, const iParameters &);
        friend type getCheckableMenuTestAccess(CheckableMenuTestCreateResource);
    };

    struct CheckableMenuTestSetValid
    {
        typedef void (iResource::*type)(bool);
        friend type getCheckableMenuTestAccess(CheckableMenuTestSetValid);
    };

    struct CheckableMenuTestRegistry
    {
        typedef std::unordered_map<std::type_index, iEntityComponentTypeInfo> iEntitySystemModule::*type;
        friend type getCheckableMenuTestAccess(CheckableMenuTestRegistry);
    };

    struct CheckableMenuTestConsoleErrors
    {
        typedef uint32 iaux::iaConsole::*type;
        friend type getCheckableMenuTestAccess(CheckableMenuTestConsoleErrors);
    };

    template struct CheckableMenuTestAccess<CheckableMenuTestConsoleErrors, &iaux::iaConsole::_errors>;

    struct CheckableMenuTestModal
    {
        typedef iDialogPtr (iWidgetManager::*type)() const;
        friend type getCheckableMenuTestAccess(CheckableMenuTestModal);
    };

    template struct CheckableMenuTestAccess<CheckableMenuTestModal, &iWidgetManager::getModal>;
    template struct CheckableMenuTestAccess<CheckableMenuTestGetFactory, &iResourceManager::getFactory>;
    template struct CheckableMenuTestAccess<CheckableMenuTestCreateResource, &iResourceManager::createResource>;
    template struct CheckableMenuTestAccess<CheckableMenuTestSetValid, &iResource::setValid>;
    template struct CheckableMenuTestAccess<CheckableMenuTestRegistry, &iEntitySystemModule::_registeredComponentTypes>;

    class CheckableMenuTestTheme : public iWidgetTheme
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
    struct CheckableMenuFixture
    {
        iWidgetThemePtr _previousTheme;
        uint32 _previousWidth;
        uint32 _previousHeight;
        iWidgetMenu *_menu = nullptr;
        int32 _clicks = 0;
        bool _checkedInCallback = false;

        uint32 _previousErrors = 0;

        CheckableMenuFixture()
        {
            _previousErrors = iaux::iaConsole::getInstance().*getCheckableMenuTestAccess(CheckableMenuTestConsoleErrors());
            if (!iTimer::isInstantiated())
            {
                iTimer::createInstance();
            }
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
            _previousWidth = manager.getDesktopWidth();
            _previousHeight = manager.getDesktopHeight();
            manager.setDesktopDimensions(1024, 768);
            _previousTheme = manager.getTheme();

            iParameters parameters({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_TEXTURE}, {IGOR_RESOURCE_PARAM_GENERATE, true}});
            auto factory = (iResourceManager::getInstance().*getCheckableMenuTestAccess(CheckableMenuTestGetFactory()))(parameters);
            auto texture = std::dynamic_pointer_cast<iTexture>((iResourceManager::getInstance().*getCheckableMenuTestAccess(CheckableMenuTestCreateResource()))(factory, parameters));
            (texture.get()->*getCheckableMenuTestAccess(CheckableMenuTestSetValid()))(true);
            auto theme = std::make_shared<CheckableMenuTestTheme>();
            theme->_font = iTextureFont::create(texture);
            manager.setTheme(theme);


            _menu = new iWidgetMenu("View");
            update();
        }

        ~CheckableMenuFixture()
        {
            delete _menu;
            iWidgetManager::getInstance().onUpdate();
            iWidgetManager::getInstance().setTheme(_previousTheme);
            iWidgetManager::getInstance().setDesktopDimensions(_previousWidth, _previousHeight);
            iaux::iaConsole::getInstance().*getCheckableMenuTestAccess(CheckableMenuTestConsoleErrors()) = _previousErrors;
        }

        void update()
        {
            for (int32 i = 0; i < 3; ++i)
            {
                iWidgetManager::getInstance().onUpdate();
            }
        }

        void onClicked(const iWidgetPtr source)
        {
            ++_clicks;
            auto button = static_cast<iWidgetButtonPtr>(source);
            _checkedInCallback = button->isChecked();
        }

        void open()
        {
            _menu->getDialogMenu()->setPos(iaVector2f(100, 100));
            _menu->getDialogMenu()->open();
            update();
        }

        void click(iWidgetPtr widget)
        {
            iaVector2f position(widget->getActualPosX() + widget->getActualWidth() * 0.5f,
                                widget->getActualPosY() + widget->getActualHeight() * 0.5f);
            iEventMouseMove move(nullptr, iaVector2f(0, 0), position);
            iWidgetManager::getInstance().onEvent(move);
            iEventMouseKeyDown down(nullptr, iKeyCode::MouseLeft, position);
            iWidgetManager::getInstance().onEvent(down);
            iEventMouseKeyUp up(nullptr, iKeyCode::MouseLeft, position);
            iWidgetManager::getInstance().onEvent(up);
            update();
        }
    };
}

IAUX_TEST(CheckableMenuTests, CheckableItemsKeepTheirInitialState)
{
    CheckableMenuFixture fixture;
    auto delegate = iClickDelegate(&fixture, &CheckableMenuFixture::onClicked);

    auto unchecked = fixture._menu->addCheckableCallback(delegate, "Unchecked", false);
    auto checked = fixture._menu->getDialogMenu()->addCheckableCallback(delegate, "Checked", true);
    fixture._menu->addCallback(delegate, "Normal");

    const auto &children = fixture._menu->getDialogMenu()->getChildren().front()->getChildren();
    IAUX_EXPECT_EQUAL(children.size(), (size_t)3);
    IAUX_EXPECT_TRUE(fixture._menu->getDialogMenu()->hasEntries());

    IAUX_EXPECT_TRUE(unchecked->isCheckable() && !unchecked->isChecked());
    IAUX_EXPECT_TRUE(checked->isCheckable() && checked->isChecked());
    IAUX_EXPECT_TRUE(unchecked->getText() == iaString("Unchecked"));

    if (children.size() == 3)
    {
        auto normal = dynamic_cast<iWidgetButtonPtr>(children[2]);
        IAUX_EXPECT_TRUE(normal != nullptr && !normal->isCheckable());
    }

    unchecked->setChecked(true);
    IAUX_EXPECT_TRUE(unchecked->isChecked());
    IAUX_EXPECT_EQUAL(fixture._clicks, 0);

    fixture._menu->clear();
    IAUX_EXPECT_FALSE(fixture._menu->getDialogMenu()->hasEntries());
}

IAUX_TEST(CheckableMenuTests, ClickingTogglesCheckableItemAndCallsCallback)
{
    CheckableMenuFixture fixture;
    auto item = fixture._menu->addCheckableCallback(iClickDelegate(&fixture, &CheckableMenuFixture::onClicked), "Materials", false);

    fixture.open();
    fixture.click(item);
    IAUX_EXPECT_EQUAL(fixture._clicks, 1);
    IAUX_EXPECT_TRUE(item->isChecked());
    IAUX_EXPECT_TRUE(fixture._checkedInCallback);
    IAUX_EXPECT_FALSE(fixture._menu->getDialogMenu()->isOpen());
    IAUX_EXPECT_TRUE(item->getText() == iaString("Materials"));

    fixture.open();
    fixture.click(item);
    IAUX_EXPECT_EQUAL(fixture._clicks, 2);
    IAUX_EXPECT_FALSE(item->isChecked());
    IAUX_EXPECT_FALSE(fixture._checkedInCallback);
}

IAUX_TEST(CheckableMenuTests, DisabledCheckableItemDoesNotToggle)
{
    CheckableMenuFixture fixture;
    auto item = fixture._menu->addCheckableCallback(iClickDelegate(&fixture, &CheckableMenuFixture::onClicked), "Materials", true, "", "", false);

    fixture.open();
    fixture.click(item);
    IAUX_EXPECT_EQUAL(fixture._clicks, 0);
    IAUX_EXPECT_TRUE(item->isChecked());
}

IAUX_TEST(CheckableMenuTests, CheckableItemReservesSpaceForCheckBox)
{
    CheckableMenuFixture fixture;
    auto delegate = iClickDelegate(&fixture, &CheckableMenuFixture::onClicked);
    auto item = fixture._menu->addCheckableCallback(delegate, "A long menu entry for the materials panel", false);
    fixture._menu->addCallback(delegate, "A long menu entry for the materials panel");
    fixture.open();

    const auto &children = fixture._menu->getDialogMenu()->getChildren().front()->getChildren();
    IAUX_EXPECT_EQUAL(children.size(), (size_t)2);
    IAUX_EXPECT_TRUE(item->hasCheckBox());
    if (children.size() == 2)
    {
        auto normal = dynamic_cast<iWidgetButtonPtr>(children[1]);
        IAUX_EXPECT_TRUE(normal != nullptr && !normal->hasCheckBox());
        if (normal != nullptr)
        {
            IAUX_EXPECT_TRUE(item->getMinWidth() > normal->getMinWidth());
        }
    }
}
