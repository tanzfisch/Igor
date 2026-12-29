#include <iaux/test/iaTest.h>

#include <igor/system/iKeyboard.h>
#include <igor/renderer/utils/iRendererDefines.h>
#include <igor/entities/components/iLightComponent.h>
#include <igor/entities/iEntityComponent.h>
#include <igor/resources/iResourceManager.h>

#include <sstream>
using namespace igor;

static iaString streamToString(const std::wstringstream &stream)
{
    return iaString(stream.str().c_str());
}

IAUX_TEST(KeyboardTests, KeyNames)
{
    IAUX_EXPECT_EQUAL(iKeyboard::getKeyName(iKeyCode::Undefined), "Undefined");
    IAUX_EXPECT_EQUAL(iKeyboard::getKeyName(iKeyCode::Space), "Space");
    IAUX_EXPECT_EQUAL(iKeyboard::getKeyName(iKeyCode::A), "A");
    IAUX_EXPECT_EQUAL(iKeyboard::getKeyName(iKeyCode::Zero), "0");
    IAUX_EXPECT_EQUAL(iKeyboard::getKeyName(iKeyCode::NP_Five), "NP_5");
    IAUX_EXPECT_EQUAL(iKeyboard::getKeyName(iKeyCode::F12), "F12");
    IAUX_EXPECT_EQUAL(iKeyboard::getKeyName(iKeyCode::MouseLeft), "MouseLeft");
    IAUX_EXPECT_EQUAL(iKeyboard::getKeyName(iKeyCode::MouseWheelDown), "MouseWheelDown");

    IAUX_EXPECT_TRUE(iKeyboard::getKeyCode("Space") == iKeyCode::Space);
    IAUX_EXPECT_TRUE(iKeyboard::getKeyCode("A") == iKeyCode::A);
    IAUX_EXPECT_TRUE(iKeyboard::getKeyCode("0") == iKeyCode::Zero);
    IAUX_EXPECT_TRUE(iKeyboard::getKeyCode("NP_5") == iKeyCode::NP_Five);
    IAUX_EXPECT_TRUE(iKeyboard::getKeyCode("MouseWheelDown") == iKeyCode::MouseWheelDown);
    IAUX_EXPECT_TRUE(iKeyboard::getKeyCode("Undefined") == iKeyCode::Undefined);

    // every key code round trips through its name
    bool allRoundTrip = true;
    for (int i = 0; i < static_cast<int>(iKeyCode::KeyCodeCount); ++i)
    {
        const iKeyCode key = static_cast<iKeyCode>(i);
        if (iKeyboard::getKeyCode(iKeyboard::getKeyName(key)) != key)
        {
            allRoundTrip = false;
        }
    }
    IAUX_EXPECT_TRUE(allRoundTrip);

    std::wstringstream stream;
    stream << iKeyCode::Return;
    IAUX_EXPECT_EQUAL(streamToString(stream), "Return");

    // Note: getKeyCode() of an unknown name loops 128 times over s_keyNames, which only has
    // 125 entries (iKeyboard.cpp:951-953), so it reads past the end of the array. Not tested.
}

IAUX_TEST(EnumStreamTests, RendererEnums)
{
    {
        std::wstringstream s;
        s << iColorFormat::RGB;
        IAUX_EXPECT_EQUAL(streamToString(s), "RGB");
    }
    {
        std::wstringstream s;
        s << iColorFormat::RGBA;
        IAUX_EXPECT_EQUAL(streamToString(s), "RGBA");
    }
    {
        std::wstringstream s;
        s << iTextureBuildMode::Mipmapped;
        IAUX_EXPECT_EQUAL(streamToString(s), "Mipmapped");
    }
    {
        std::wstringstream s;
        s << iTextureWrapMode::Repeat;
        IAUX_EXPECT_EQUAL(streamToString(s), "Repeat");
    }
    {
        std::wstringstream s;
        s << iTextureWrapMode::Clamp;
        IAUX_EXPECT_EQUAL(streamToString(s), "Clamp");
    }
    {
        std::wstringstream s;
        s << iRenderState::DepthTest;
        IAUX_EXPECT_EQUAL(streamToString(s), "DepthTest");
    }
    {
        std::wstringstream s;
        s << iRenderStateValue::On;
        IAUX_EXPECT_EQUAL(streamToString(s), "On");
    }
    {
        std::wstringstream s;
        s << iShaderDataType::Float3;
        IAUX_EXPECT_EQUAL(streamToString(s), "Float3");
    }
    {
        std::wstringstream s;
        s << iShaderObjectType::Vertex;
        IAUX_EXPECT_EQUAL(streamToString(s), "Vertex");
    }
}

IAUX_TEST(EnumStreamTests, OtherEnums)
{
    {
        std::wstringstream s;
        s << iLightType::Directional;
        IAUX_EXPECT_EQUAL(streamToString(s), "Directional");
    }
    {
        std::wstringstream s;
        s << iLightType::Point;
        IAUX_EXPECT_EQUAL(streamToString(s), "Point");
    }
    {
        std::wstringstream s;
        s << iEntityComponentState::Unloaded;
        IAUX_EXPECT_EQUAL(streamToString(s), "Unloaded");
    }
    {
        std::wstringstream s;
        s << iEntityComponentState::Active;
        IAUX_EXPECT_EQUAL(streamToString(s), "Active");
    }
    {
        std::wstringstream s;
        s << iResourceCacheMode::DontCache;
        IAUX_EXPECT_EQUAL(streamToString(s), "DontCache");
    }
    {
        std::wstringstream s;
        s << iResourceCacheMode::Cache;
        // bug: the text table in iResourceManager.cpp:748 misses "DontCache", so every
        // cache mode is printed shifted by one (Cache prints "Keep")
        IAUX_EXPECT_EQUAL(streamToString(s), "Cache");
    }
}
