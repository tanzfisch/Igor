#include <iaux/test/iaTest.h>

#include <igor/events/iEventMouse.h>
#include <igor/resources/config/iConfig.h>
#include <igor/resources/iFactory.h>
#include <igor/resources/iResourceManager.h>
#include <igor/resources/texture/iTextureFont.h>
#include <igor/system/iMouse.h>
#include <igor/ui/dialogs/iDialogDecisionBox.h>
#include <igor/ui/dialogs/iDialogMessageBox.h>
#include <igor/ui/dialogs/iDialogDropDownMenu.h>
#include <igor/ui/iWidgetManager.h>
#include <igor/ui/layouts/iWidgetGridLayout.h>
#include <igor/ui/widgets/iWidgetSelectBox.h>

#include <memory>
#include <vector>

using namespace igor;

namespace
{
    struct SelectBoxTestModalStack
    {
        typedef std::vector<iDialogPtr> iWidgetManager::*type;
        friend type getSelectBoxTestAccess(SelectBoxTestModalStack);
    };

    struct SelectBoxTestFlush
    {
        typedef void (iWidgetManager::*type)();
        friend type getSelectBoxTestAccess(SelectBoxTestFlush);
    };

    struct SelectBoxTestActive
    {
        typedef void (iWidgetManager::*type)(std::vector<iDialogPtr> &, bool);
        friend type getSelectBoxTestAccess(SelectBoxTestActive);
    };

    struct SelectBoxTestGetFactory
    {
        typedef iFactoryPtr (iResourceManager::*type)(const iParameters &);
        friend type getSelectBoxTestAccess(SelectBoxTestGetFactory);
    };

    struct SelectBoxTestCreateResource
    {
        typedef iResourcePtr (iResourceManager::*type)(iFactoryPtr, const iParameters &);
        friend type getSelectBoxTestAccess(SelectBoxTestCreateResource);
    };

    struct SelectBoxTestSetValid
    {
        typedef void (iResource::*type)(bool);
        friend type getSelectBoxTestAccess(SelectBoxTestSetValid);
    };

    template <typename Tag, typename Tag::type Member>
    struct SelectBoxTestAccess
    {
        friend typename Tag::type getSelectBoxTestAccess(Tag)
        {
            return Member;
        }
    };

    template struct SelectBoxTestAccess<SelectBoxTestModalStack, &iWidgetManager::_modalStack>;
    template struct SelectBoxTestAccess<SelectBoxTestFlush, &iWidgetManager::flushDeleteQueue>;
    template struct SelectBoxTestAccess<SelectBoxTestActive, &iWidgetManager::getActiveDialogs>;
    template struct SelectBoxTestAccess<SelectBoxTestGetFactory, &iResourceManager::getFactory>;
    template struct SelectBoxTestAccess<SelectBoxTestCreateResource, &iResourceManager::createResource>;
    template struct SelectBoxTestAccess<SelectBoxTestSetValid, &iResource::setValid>;

    class SelectBoxTestTheme : public iWidgetTheme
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

    void createSelectBoxTestModules()
    {
        if (!iWidgetManager::isInstantiated())
        {
            iWidgetManager::createInstance();
        }

        if (!iMouse::isInstantiated())
        {
            iMouse::createInstance();
        }

        iWidgetManager::getInstance().setDesktopDimensions(1024, 768);
    }

    void findSelectBoxes(iWidgetPtr widget, std::vector<iWidgetSelectBoxPtr> &result)
    {
        if (widget->getWidgetType() == iWidgetType::iWidgetSelectBox)
        {
            result.push_back(static_cast<iWidgetSelectBoxPtr>(widget));
        }

        for (auto child : widget->getChildren())
        {
            findSelectBoxes(child, result);
        }
    }

    iDialogDropDownMenuPtr findDropDown()
    {
        std::vector<iDialogPtr> dialogs;
        (iWidgetManager::getInstance().*getSelectBoxTestAccess(SelectBoxTestActive()))(dialogs, true);
        for (auto dialog : dialogs)
        {
            if (dialog->getWidgetType() == iWidgetType::iDialogDropDownMenu &&
                dialog->isOpen())
            {
                return static_cast<iDialogDropDownMenuPtr>(dialog);
            }
        }
        return nullptr;
    }

    std::vector<iDialogPtr> &modalStack()
    {
        return iWidgetManager::getInstance().*getSelectBoxTestAccess(SelectBoxTestModalStack());
    }

    struct SelectBoxTestScope
    {
        iWidgetThemePtr _previousTheme;

        SelectBoxTestScope()
        {
            auto &manager = iWidgetManager::getInstance();
            _previousTheme = manager.getTheme();
            if (!iConfig::isInstantiated())
            {
                iConfig::createInstance();
            }

            if (!iResourceManager::isInstantiated())
            {
                iResourceManager::createInstance();
            }
            iParameters parameters({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_TEXTURE}, {IGOR_RESOURCE_PARAM_GENERATE, true}});
            auto factory = (iResourceManager::getInstance().*getSelectBoxTestAccess(SelectBoxTestGetFactory()))(parameters);
            auto texture = std::dynamic_pointer_cast<iTexture>((iResourceManager::getInstance().*getSelectBoxTestAccess(SelectBoxTestCreateResource()))(factory, parameters));
            (texture.get()->*getSelectBoxTestAccess(SelectBoxTestSetValid()))(true);
            auto theme = std::make_shared<SelectBoxTestTheme>();
            theme->_font = iTextureFont::create(texture);
            manager.setTheme(theme);
        }

        ~SelectBoxTestScope()
        {
            iWidgetManager::getInstance().setTheme(_previousTheme);
        }
    };

    void clickAt(iaVector2f position)
    {
        auto &manager = iWidgetManager::getInstance();
        iEventMouseMove move(nullptr, iaVector2f(0, 0), position);
        manager.onEvent(move);
        iEventMouseKeyDown down(nullptr, iKeyCode::MouseLeft, position);
        manager.onEvent(down);
        iEventMouseKeyUp up(nullptr, iKeyCode::MouseLeft, position);
        manager.onEvent(up);
    }

    iaVector2f centerOf(iWidgetPtr widget)
    {
        return iaVector2f(widget->getActualPosX() + widget->getActualWidth() * 0.5f,
                          widget->getActualPosY() + widget->getActualHeight() * 0.5f);
    }

    struct SelectBoxTestListener
    {
        int32 _changes = 0;

        void onChange(const iWidgetPtr source)
        {
            ++_changes;
        }
    };

    void pickEntry(bool &_ok, iWidgetSelectBoxPtr selectBox, int32 index, iDialogPtr parent)
    {
        auto &manager = iWidgetManager::getInstance();
        manager.onUpdate();
        clickAt(centerOf(selectBox));

        iDialogDropDownMenuPtr dropDown = findDropDown();
        IAUX_EXPECT_TRUE(dropDown != nullptr);
        if (dropDown == nullptr)
        {
            return;
        }

        IAUX_EXPECT_TRUE(!modalStack().empty() && modalStack().back() == dropDown);
        IAUX_EXPECT_EQUAL(dropDown->getChildren().size(), 1);

        for (auto child : dropDown->getChildren())
        {
            for (auto entry : child->getChildren())
            {
                entry->setGrowingByContent(false);
                entry->setMinWidth(100);
                entry->setMinHeight(20);
            }
        }
        dropDown->setMinWidth(150);

        manager.onUpdate();
        iWidgetGridLayoutPtr grid = static_cast<iWidgetGridLayoutPtr>(dropDown->getChildren().front());
        clickAt(centerOf(grid->getChildren()[index]));
        IAUX_EXPECT_FALSE(dropDown->isOpen());

        manager.onUpdate();

        IAUX_EXPECT_TRUE(findDropDown() == nullptr);
        IAUX_EXPECT_EQUAL(selectBox->getSelectedIndex(), static_cast<uint32>(index));
        if (parent != nullptr)
        {
            IAUX_EXPECT_TRUE(modalStack().size() == 1 && modalStack().back() == parent);
        }
    }

    void finishTest()
    {
        iWidgetManager::getInstance().onUpdate();
        (iWidgetManager::getInstance().*getSelectBoxTestAccess(SelectBoxTestFlush()))();
    }
}

IAUX_TEST(SelectBoxTests, DropDownClosesWhenDecisionBoxIsReopened)
{
    createSelectBoxTestModules();
    SelectBoxTestScope scope;
    iDialogDecisionBoxPtr dialog = new iDialogDecisionBox();
    iWidgetID previousSelectBox = iWidget::INVALID_WIDGET_ID;

    for (int32 opening = 0; opening < 3; ++opening)
    {
        std::vector<iaString> items = {"Transform", "Camera", "Light", "Mesh", "Animation", "Audio", "Physics", "Script", "Terrain", "Particles"};
        dialog->open(iDialogCloseDelegate(), "Component Type Selection", "Select component type", items, -1, iDialogDecisionBoxStyle::SelectBox);

        for (int32 update = 0; update < 5; ++update)
        {
            iWidgetManager::getInstance().onUpdate();
        }
        IAUX_EXPECT_TRUE(iWidgetManager::getInstance().getWidget(previousSelectBox) == nullptr);

        std::vector<iWidgetSelectBoxPtr> selectBoxes;
        findSelectBoxes(dialog, selectBoxes);
        IAUX_EXPECT_EQUAL(selectBoxes.size(), 1);
        IAUX_EXPECT_EQUAL(dialog->getChildren().size(), 1);

        if (!selectBoxes.empty())
        {
            SelectBoxTestListener listener;
            iWidgetSelectBoxPtr selectBox = selectBoxes.front();
            previousSelectBox = selectBox->getID();
            selectBox->getChangeEvent().add(iChangeDelegate(&listener, &SelectBoxTestListener::onChange));
            pickEntry(_ok, selectBox, opening, dialog);
            selectBox->getChangeEvent().remove(iChangeDelegate(&listener, &SelectBoxTestListener::onChange));

            IAUX_EXPECT_EQUAL(listener._changes, 1);
            IAUX_EXPECT_EQUAL(dialog->getSelection(), opening);
        }

        dialog->close();
        finishTest();
    }

    delete dialog;
    finishTest();
    IAUX_EXPECT_TRUE(modalStack().empty());
}

IAUX_TEST(SelectBoxTests, DecisionBoxSwitchesBetweenSelectBoxAndRadioButtons)
{
    createSelectBoxTestModules();
    SelectBoxTestScope scope;

    iDialogDecisionBoxPtr dialog = new iDialogDecisionBox();
    std::vector<iaString> items = {"One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight", "Nine", "Ten"};

    dialog->open(iDialogCloseDelegate(), "Decision", "Choose", items, 2, iDialogDecisionBoxStyle::SelectBox);
    IAUX_EXPECT_EQUAL(dialog->getSelection(), 2);
    dialog->close();
    finishTest();

    dialog->open(iDialogCloseDelegate(), "Decision", "Choose", items, 1, iDialogDecisionBoxStyle::RadioButtons);
    IAUX_EXPECT_EQUAL(dialog->getChildren().size(), 1);
    IAUX_EXPECT_EQUAL(dialog->getSelection(), 1);
    dialog->close();
    finishTest();

    dialog->open(iDialogCloseDelegate(), "Decision", "Choose", items, 0, iDialogDecisionBoxStyle::RadioButtons);
    IAUX_EXPECT_EQUAL(dialog->getSelection(), 0);
    dialog->close();
    finishTest();

    delete dialog;
    finishTest();
}

IAUX_TEST(SelectBoxTests, ReopenedDropDownContainsOnlyCurrentEntries)
{
    createSelectBoxTestModules();
    SelectBoxTestScope scope;

    iDialogDropDownMenuPtr dropDown = new iDialogDropDownMenu();
    std::vector<iaString> first = {"One", "Two"};
    std::vector<iaString> second = {"Three", "Four", "Five"};

    dropDown->open(iDialogCloseDelegate(), first);
    dropDown->close();
    finishTest();

    dropDown->open(iDialogCloseDelegate(), second);
    IAUX_EXPECT_EQUAL(dropDown->getChildren().size(), 1);
    if (!dropDown->getChildren().empty())
    {
        iWidgetGridLayoutPtr grid = static_cast<iWidgetGridLayoutPtr>(dropDown->getChildren().back());
        IAUX_EXPECT_EQUAL(grid->getChildren().size(), 3);
        grid->select(0, 1);
    }
    IAUX_EXPECT_FALSE(dropDown->isOpen());
    IAUX_EXPECT_EQUAL(dropDown->getSelectionIndex(), 1);

    delete dropDown;
    finishTest();
}

IAUX_TEST(SelectBoxTests, ReopenedMessageBoxReplacesPreviousContent)
{
    createSelectBoxTestModules();
    SelectBoxTestScope scope;

    iDialogMessageBox messageBox;
    for (int32 opening = 0; opening < 2; ++opening)
    {
        messageBox.open("Message", iMessageBoxButtons::Ok);
        IAUX_EXPECT_EQUAL(messageBox.getChildren().size(), 1);
        messageBox.close();
        finishTest();
    }

    IAUX_EXPECT_TRUE(modalStack().empty());
}
