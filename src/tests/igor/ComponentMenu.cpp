#include <iaux/test/iaTest.h>
#include <iaux/system/iaConsole.h>

#include <igor/entities/components/iLightComponent.h>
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

#include "../../tools/mica/src/properties_editor/entities/ComponentMenu.h"

#include <algorithm>
#include <map>
#include <memory>
#include <vector>

using namespace igor;

namespace
{
    template <typename Tag, typename Tag::type Member>
    struct ComponentMenuTestAccess
    {
        friend typename Tag::type getComponentMenuTestAccess(Tag)
        {
            return Member;
        }
    };

    struct ComponentMenuTestGetFactory
    {
        typedef iFactoryPtr (iResourceManager::*type)(const iParameters &);
        friend type getComponentMenuTestAccess(ComponentMenuTestGetFactory);
    };

    struct ComponentMenuTestCreateResource
    {
        typedef iResourcePtr (iResourceManager::*type)(iFactoryPtr, const iParameters &);
        friend type getComponentMenuTestAccess(ComponentMenuTestCreateResource);
    };

    struct ComponentMenuTestSetValid
    {
        typedef void (iResource::*type)(bool);
        friend type getComponentMenuTestAccess(ComponentMenuTestSetValid);
    };

    struct ComponentMenuTestRegistry
    {
        typedef std::unordered_map<std::type_index, iEntityComponentTypeInfo> iEntitySystemModule::*type;
        friend type getComponentMenuTestAccess(ComponentMenuTestRegistry);
    };

    struct ComponentMenuTestConsoleErrors
    {
        typedef uint32 iaux::iaConsole::*type;
        friend type getComponentMenuTestAccess(ComponentMenuTestConsoleErrors);
    };

    template struct ComponentMenuTestAccess<ComponentMenuTestConsoleErrors, &iaux::iaConsole::_errors>;

    struct ComponentMenuTestModal
    {
        typedef iDialogPtr (iWidgetManager::*type)() const;
        friend type getComponentMenuTestAccess(ComponentMenuTestModal);
    };

    template struct ComponentMenuTestAccess<ComponentMenuTestModal, &iWidgetManager::getModal>;
    template struct ComponentMenuTestAccess<ComponentMenuTestGetFactory, &iResourceManager::getFactory>;
    template struct ComponentMenuTestAccess<ComponentMenuTestCreateResource, &iResourceManager::createResource>;
    template struct ComponentMenuTestAccess<ComponentMenuTestSetValid, &iResource::setValid>;
    template struct ComponentMenuTestAccess<ComponentMenuTestRegistry, &iEntitySystemModule::_registeredComponentTypes>;

    class ComponentMenuTestTheme : public iWidgetTheme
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
    class ComponentMenuTestCustomComponent : public iEntityComponent
    {
    public:
        static iEntityComponentPtr createInstance()
        {
            return new ComponentMenuTestCustomComponent();
        }

        static const iaString &getDisplayName()
        {
            static const iaString name("Custom Component");
            return name;
        }

        iEntityComponentPtr getCopy() override
        {
            return new ComponentMenuTestCustomComponent();
        }
    };

    class ComponentMenuTestCategorizedComponent : public ComponentMenuTestCustomComponent
    {
    public:
        static iEntityComponentPtr createInstance()
        {
            return new ComponentMenuTestCategorizedComponent();
        }

        static const iaString &getDisplayName()
        {
            static const iaString name("A Custom Component");
            return name;
        }

        static const iaString &getCategory()
        {
            static const iaString category("Custom Category");
            return category;
        }
    };

    struct ComponentMenuFixture
    {
        iWidgetThemePtr _previousTheme;
        uint32 _previousWidth;
        uint32 _previousHeight;
        iDialogPtr _host = nullptr;
        iWidgetButtonPtr _button = nullptr;
        iDialogMenuPtr _menu = nullptr;
        iEntityScenePtr _scene = nullptr;
        iEntityPtr _entity = nullptr;
        int32 _selections = 0;
        uint32 _previousErrors = 0;

        ComponentMenuFixture()
        {
            _previousErrors = iaux::iaConsole::getInstance().*getComponentMenuTestAccess(ComponentMenuTestConsoleErrors());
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
            if (!iEntitySystemModule::isInstantiated())
            {
                iEntitySystemModule::createInstance();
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
            auto factory = (iResourceManager::getInstance().*getComponentMenuTestAccess(ComponentMenuTestGetFactory()))(parameters);
            auto texture = std::dynamic_pointer_cast<iTexture>((iResourceManager::getInstance().*getComponentMenuTestAccess(ComponentMenuTestCreateResource()))(factory, parameters));
            (texture.get()->*getComponentMenuTestAccess(ComponentMenuTestSetValid()))(true);
            auto theme = std::make_shared<ComponentMenuTestTheme>();
            theme->_font = iTextureFont::create(texture);
            manager.setTheme(theme);

            _scene = iEntitySystemModule::getInstance().createScene("component_menu_test", iEntitySceneID::getInvalid(), false);
            _entity = _scene->createEntity("entity");

            _host = new iDialog();
            _host->setHeaderEnabled(false);
            _host->setGrowingByContent(true);
            _host->setPos(iaVector2f(100, 100));
            _button = new iWidgetButton(_host);
            _button->setText("Add Component");
            _button->setHorizontalAlignment(iHorizontalAlignment::Stretch);
            _button->setVerticalAlignment(iVerticalAlignment::Stretch);
            _button->getClickEvent().add(iClickDelegate(this, &ComponentMenuFixture::onAddComponent));
            _host->open();

            _menu = new iDialogMenu();
            update();
        }

        ~ComponentMenuFixture()
        {
            delete _menu;
            delete _host;
            iWidgetManager::getInstance().onUpdate();
            iEntitySystemModule::getInstance().destroyScene(_scene);
            iWidgetManager::getInstance().setTheme(_previousTheme);
            iWidgetManager::getInstance().setDesktopDimensions(_previousWidth, _previousHeight);
            iaux::iaConsole::getInstance().*getComponentMenuTestAccess(ComponentMenuTestConsoleErrors()) = _previousErrors;
        }

        void update()
        {
            for (int32 i = 0; i < 3; ++i)
            {
                iWidgetManager::getInstance().onUpdate();
            }
        }

        void onAddComponent(iWidgetPtr source)
        {
            ComponentMenu::populate(*_menu, iClickDelegate(this, &ComponentMenuFixture::onSelected));
            _menu->openBelow(source);
        }

        void onSelected(iWidgetPtr source)
        {
            ++_selections;
            ComponentMenu::addComponent(_entity, source);
        }

        iWidgetMenuPtr category(const iaString &name)
        {
            for (auto child : _menu->getChildren().front()->getChildren())
            {
                if (child->getWidgetType() == iWidgetType::iWidgetMenu)
                {
                    auto menu = static_cast<iWidgetMenuPtr>(child);
                    if (menu->getTitle() == name)
                    {
                        return menu;
                    }
                }
            }
            return nullptr;
        }

        iWidgetButtonPtr entry(const iaString &categoryName, const iaString &name)
        {
            auto sub = category(categoryName);
            if (sub == nullptr)
            {
                return nullptr;
            }
            for (auto child : sub->getDialogMenu()->getChildren().front()->getChildren())
            {
                if (child->getWidgetType() == iWidgetType::iWidgetButton)
                {
                    auto button = static_cast<iWidgetButtonPtr>(child);
                    if (button->getText() == name)
                    {
                        return button;
                    }
                }
            }
            return nullptr;
        }
    };

    iaVector2f centerOf(iWidgetPtr widget)
    {
        return iaVector2f(widget->getActualPosX() + widget->getActualWidth() * 0.5f,
                          widget->getActualPosY() + widget->getActualHeight() * 0.5f);
    }

    void hover(iaVector2f position)
    {
        iEventMouseMove move(nullptr, iaVector2f(0, 0), position);
        iWidgetManager::getInstance().onEvent(move);
    }

    void click(ComponentMenuFixture &fixture, iWidgetPtr widget, iKeyCode key = iKeyCode::MouseLeft)
    {
        iaVector2f position = centerOf(widget);
        hover(position);
        iEventMouseKeyDown down(nullptr, key, position);
        iWidgetManager::getInstance().onEvent(down);
        iEventMouseKeyUp up(nullptr, key, position);
        iWidgetManager::getInstance().onEvent(up);
        fixture.update();
    }

    std::map<std::wstring, std::vector<std::wstring>> expectedCategories()
    {
        return {
            {L"Audio", {L"Audio Listener", L"Audio Source"}},
            {L"Effects", {L"Particle Emitter", L"Particle System"}},
            {L"Environment", {L"Voxel Terrain", L"Water"}},
            {L"Logic", {L"Animation", L"Prefab", L"Script", L"User Data"}},
            {L"Physics", {L"Character Controller", L"Circle", L"Physics Body", L"Sphere"}},
            {L"Rendering", {L"Camera", L"Light", L"Mesh Reference", L"Mesh Renderer", L"Sky Box", L"Sprite Renderer"}},
            {L"Spatial", {L"Global Boundary", L"LOD Switch", L"LOD Trigger", L"Octree", L"Quadtree"}},
            {L"Transform", {L"Transform", L"Velocity"}}};
    }
}

IAUX_TEST(ComponentMenuTests, RegisteredComponentsDeclareTheirCategory)
{
    ComponentMenuFixture fixture;
    std::map<std::wstring, std::vector<std::wstring>> actual;
    for (const auto &componentType : iEntitySystemModule::getInstance().getRegisteredComponentTypes())
    {
        actual[componentType.second._category.getData()].push_back(componentType.second._displayName.getData());
    }
    for (auto &category : actual)
    {
        std::sort(category.second.begin(), category.second.end());
    }
    IAUX_EXPECT_TRUE(actual == expectedCategories());
}

IAUX_TEST(ComponentMenuTests, CustomComponentsUseDeclaredOrDefaultCategory)
{
    ComponentMenuFixture fixture;
    auto &entities = iEntitySystemModule::getInstance();
    entities.registerComponentType<ComponentMenuTestCustomComponent>(ComponentMenuTestCustomComponent::createInstance, "test_component_menu_custom");
    entities.registerComponentType<ComponentMenuTestCategorizedComponent>(ComponentMenuTestCategorizedComponent::createInstance, "test_component_menu_categorized");

    const auto &types = entities.getRegisteredComponentTypes();
    IAUX_EXPECT_EQUAL(types.at(typeid(ComponentMenuTestCustomComponent))._category, iaString(ComponentMenu::getDefaultCategory()));
    IAUX_EXPECT_EQUAL(types.at(typeid(ComponentMenuTestCategorizedComponent))._category, iaString("Custom Category"));

    ComponentMenu::populate(*fixture._menu, iClickDelegate(&fixture, &ComponentMenuFixture::onSelected));
    IAUX_EXPECT_TRUE(fixture.entry(ComponentMenu::getDefaultCategory(), "Custom Component") != nullptr);
    IAUX_EXPECT_TRUE(fixture.entry("Custom Category", "A Custom Component") != nullptr);
    IAUX_EXPECT_EQUAL(static_cast<iWidgetMenuPtr>(fixture._menu->getChildren().front()->getChildren().back())->getTitle(), ComponentMenu::getDefaultCategory());

    auto &registry = entities.*getComponentMenuTestAccess(ComponentMenuTestRegistry());
    registry.erase(typeid(ComponentMenuTestCustomComponent));
    registry.erase(typeid(ComponentMenuTestCategorizedComponent));
}

IAUX_TEST(ComponentMenuTests, MenuContainsSortedCategorySubMenus)
{
    ComponentMenuFixture fixture;
    click(fixture, fixture._button);
    IAUX_EXPECT_TRUE(fixture._menu->isOpen());

    for (int32 rebuild = 0; rebuild < 2; ++rebuild)
    {
        if (rebuild > 0)
        {
            ComponentMenu::populate(*fixture._menu, iClickDelegate(&fixture, &ComponentMenuFixture::onSelected));
            fixture.update();
        }

        std::map<std::wstring, std::vector<std::wstring>> actual;
        std::vector<iaString> categories;
        for (auto child : fixture._menu->getChildren().front()->getChildren())
        {
            IAUX_EXPECT_TRUE(child->getWidgetType() == iWidgetType::iWidgetMenu);
            if (child->getWidgetType() != iWidgetType::iWidgetMenu)
            {
                continue;
            }
            auto sub = static_cast<iWidgetMenuPtr>(child);
            categories.push_back(sub->getTitle());
            for (auto item : sub->getDialogMenu()->getChildren().front()->getChildren())
            {
                IAUX_EXPECT_TRUE(item->getWidgetType() == iWidgetType::iWidgetButton);
                if (item->getWidgetType() == iWidgetType::iWidgetButton)
                {
                    actual[sub->getTitle().getData()].push_back(static_cast<iWidgetButtonPtr>(item)->getText().getData());
                }
            }
        }
        IAUX_EXPECT_TRUE(actual == expectedCategories());
        IAUX_EXPECT_TRUE(std::is_sorted(categories.begin(), categories.end()));
    }
}

IAUX_TEST(ComponentMenuTests, LeftClickOpensMenuBelowButton)
{
    ComponentMenuFixture fixture;
    click(fixture, fixture._button, iKeyCode::MouseRight);
    IAUX_EXPECT_FALSE(fixture._menu->isOpen());

    click(fixture, fixture._button);
    IAUX_EXPECT_TRUE(fixture._menu->isOpen());
    IAUX_EXPECT_EQUAL(fixture._menu->getActualPosX(), fixture._button->getActualPosX());
    IAUX_EXPECT_EQUAL(fixture._menu->getActualPosY(), fixture._button->getActualPosY() + fixture._button->getActualHeight());
    IAUX_EXPECT_TRUE((iWidgetManager::getInstance().*getComponentMenuTestAccess(ComponentMenuTestModal()))() == nullptr);
}

IAUX_TEST(ComponentMenuTests, SelectingSubMenuEntryAddsComponentAndClosesMenus)
{
    ComponentMenuFixture fixture;
    click(fixture, fixture._button);

    auto rendering = fixture.category("Rendering");
    IAUX_EXPECT_TRUE(rendering != nullptr);
    if (rendering == nullptr)
    {
        return;
    }
    click(fixture, rendering);
    IAUX_EXPECT_TRUE(rendering->getDialogMenu()->isOpen());
    IAUX_EXPECT_EQUAL(rendering->getDialogMenu()->getActualPosX(), fixture._menu->getActualPosX() + fixture._menu->getActualWidth());

    auto light = fixture.entry("Rendering", "Light");
    IAUX_EXPECT_TRUE(light != nullptr);
    if (light == nullptr)
    {
        return;
    }
    IAUX_EXPECT_TRUE(fixture._entity->getComponent(typeid(iLightComponent)) == nullptr);
    click(fixture, light);
    IAUX_EXPECT_EQUAL(fixture._selections, 1);
    IAUX_EXPECT_TRUE(fixture._entity->getComponent(typeid(iLightComponent)) != nullptr);
    IAUX_EXPECT_FALSE(rendering->getDialogMenu()->isOpen());
    IAUX_EXPECT_FALSE(fixture._menu->isOpen());
}

IAUX_TEST(ComponentMenuTests, HoveringSwitchesBetweenSubMenus)
{
    ComponentMenuFixture fixture;
    click(fixture, fixture._button);

    auto audio = fixture.category("Audio");
    auto physics = fixture.category("Physics");
    IAUX_EXPECT_TRUE(audio != nullptr && physics != nullptr);
    if (audio == nullptr || physics == nullptr)
    {
        return;
    }

    hover(centerOf(audio));
    fixture.update();
    IAUX_EXPECT_TRUE(audio->getDialogMenu()->isOpen());
    IAUX_EXPECT_FALSE(physics->getDialogMenu()->isOpen());

    hover(centerOf(physics));
    fixture.update();
    IAUX_EXPECT_FALSE(audio->getDialogMenu()->isOpen());
    IAUX_EXPECT_TRUE(physics->getDialogMenu()->isOpen());
    IAUX_EXPECT_TRUE(fixture._menu->isOpen());
}

IAUX_TEST(ComponentMenuTests, MenuAndSubMenusStayInsideDesktop)
{
    ComponentMenuFixture fixture;
    fixture._host->setPos(iaVector2f(924, 668));
    fixture.update();
    fixture._menu->openBelow(fixture._button);
    ComponentMenu::populate(*fixture._menu, iClickDelegate(&fixture, &ComponentMenuFixture::onSelected));
    fixture.update();

    IAUX_EXPECT_TRUE(fixture._menu->getActualPosX() >= 0);
    IAUX_EXPECT_TRUE(fixture._menu->getActualPosX() + fixture._menu->getActualWidth() <= 1024);
    IAUX_EXPECT_TRUE(fixture._menu->getActualPosY() >= 0);
    IAUX_EXPECT_TRUE(fixture._menu->getActualPosY() + fixture._menu->getActualHeight() <= fixture._button->getActualPosY());

    auto rendering = fixture.category("Rendering");
    IAUX_EXPECT_TRUE(rendering != nullptr);
    if (rendering == nullptr)
    {
        return;
    }
    click(fixture, rendering);
    auto sub = rendering->getDialogMenu();
    IAUX_EXPECT_TRUE(sub->isOpen());
    IAUX_EXPECT_TRUE(sub->getActualPosX() >= 0);
    IAUX_EXPECT_TRUE(sub->getActualPosX() + sub->getActualWidth() <= fixture._menu->getActualPosX());
    IAUX_EXPECT_TRUE(sub->getActualPosY() >= 0);
    IAUX_EXPECT_TRUE(sub->getActualPosY() + sub->getActualHeight() <= 768);
}

IAUX_TEST(ComponentMenuTests, OutsideClickAndEscapeDismissAllMenus)
{
    ComponentMenuFixture fixture;
    for (int32 mode = 0; mode < 2; ++mode)
    {
        hover(iaVector2f(0, 0));
        click(fixture, fixture._button);
        auto effects = fixture.category("Effects");
        IAUX_EXPECT_TRUE(effects != nullptr);
        if (effects == nullptr)
        {
            return;
        }
        click(fixture, effects);
        IAUX_EXPECT_TRUE(effects->getDialogMenu()->isOpen());

        if (mode == 0)
        {
            iaVector2f outside(1000, 740);
            hover(outside);
            iEventMouseKeyDown down(nullptr, iKeyCode::MouseLeft, outside);
            iWidgetManager::getInstance().onEvent(down);
            iEventMouseKeyUp up(nullptr, iKeyCode::MouseLeft, outside);
            iWidgetManager::getInstance().onEvent(up);
        }
        else
        {
            iEventKeyDown escape(nullptr, iKeyCode::ESC);
            iWidgetManager::getInstance().onEvent(escape);
        }
        fixture.update();

        IAUX_EXPECT_FALSE(fixture._menu->isOpen());
        IAUX_EXPECT_FALSE(effects->getDialogMenu()->isOpen());
        IAUX_EXPECT_EQUAL(fixture._selections, 0);
    }
}

IAUX_TEST(ComponentMenuTests, RemovingMenuReleasesSubMenuDialogs)
{
    ComponentMenuFixture fixture;
    ComponentMenu::populate(*fixture._menu, iClickDelegate(&fixture, &ComponentMenuFixture::onSelected));
    fixture._menu->openBelow(fixture._button);
    fixture.update();

    auto audio = fixture.category("Audio");
    IAUX_EXPECT_TRUE(audio != nullptr);
    if (audio == nullptr)
    {
        return;
    }
    const iWidgetID id = audio->getDialogMenu()->getID();
    fixture._menu->clear();
    fixture.update();
    IAUX_EXPECT_TRUE(iWidgetManager::getInstance().getWidget(id) == nullptr);
    IAUX_EXPECT_FALSE(fixture._menu->hasEntries());
}
