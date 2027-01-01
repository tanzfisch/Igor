#include <iaux/test/iaTest.h>

#include <igor/ui/theme/iWidgetDefaultTheme.h>

using namespace igor;
using namespace iaux;

namespace
{
    bool differs(const iaColor4f &a, const iaColor4f &b)
    {
        return a._r != b._r || a._g != b._g || a._b != b._b || a._a != b._a;
    }

    float32 luminance(const iaColor4f &color)
    {
        return 0.2126f * color._r + 0.7152f * color._g + 0.0722f * color._b;
    }
}

IAUX_TEST(ThemeTests, ButtonStatesUseDistinctColours)
{
    IAUX_EXPECT_TRUE(differs(IGOR_THEME_BUTTON, IGOR_THEME_BUTTON_HOVER));
    IAUX_EXPECT_TRUE(differs(IGOR_THEME_BUTTON, IGOR_THEME_BUTTON_PRESSED));
    IAUX_EXPECT_TRUE(differs(IGOR_THEME_BUTTON, IGOR_THEME_BUTTON_DISABLED));
    IAUX_EXPECT_TRUE(differs(IGOR_THEME_BUTTON_HOVER, IGOR_THEME_BUTTON_PRESSED));
    IAUX_EXPECT_TRUE(luminance(IGOR_THEME_BUTTON_HOVER) > luminance(IGOR_THEME_BUTTON));
    IAUX_EXPECT_TRUE(luminance(IGOR_THEME_BUTTON_PRESSED) < luminance(IGOR_THEME_BUTTON));
}

IAUX_TEST(ThemeTests, AccentIsDistinctFromSurfacesAndTextIsReadable)
{
    IAUX_EXPECT_TRUE(differs(IGOR_THEME_ACCENT, IGOR_THEME_BUTTON));
    IAUX_EXPECT_TRUE(differs(IGOR_THEME_ACCENT, IGOR_THEME_BACKGROUND));
    IAUX_EXPECT_TRUE(IGOR_THEME_ACCENT._b > IGOR_THEME_ACCENT._r);
    IAUX_EXPECT_TRUE(luminance(IGOR_THEME_TEXT) - luminance(IGOR_THEME_BACKGROUND) > 0.5f);
    IAUX_EXPECT_TRUE(luminance(IGOR_THEME_PANEL) > luminance(IGOR_THEME_BACKGROUND));
    IAUX_EXPECT_TRUE(luminance(IGOR_THEME_FIELD) > luminance(IGOR_THEME_PANEL));
}
