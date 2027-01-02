// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <iaux/test/iaTest.h>

#include "../../tools/mica/src/asset_browser/AssetBrowserText.h"

#include <string>
#include <vector>

using namespace iaux;

namespace
{
    float measureAssetText(const std::string &text)
    {
        return static_cast<float>(AssetBrowserText::splitCharacters(text).size());
    }
}

IAUX_TEST(AssetBrowserTextTests, ShortFilenameStaysOnOneLine)
{
    IAUX_EXPECT_TRUE(AssetBrowserText::wrapFilename("cube.obj", 12, 3, measureAssetText) == std::vector<std::string>{"cube.obj"});
    IAUX_EXPECT_TRUE(AssetBrowserText::wrapFilename("", 12, 3, measureAssetText).empty());
}

IAUX_TEST(AssetBrowserTextTests, WrapsAtUnderscores)
{
    IAUX_EXPECT_TRUE(AssetBrowserText::wrapFilename("material_default_shaded.shader", 17, 3, measureAssetText) == (std::vector<std::string>{"material_default_", "shaded.shader"}));
}

IAUX_TEST(AssetBrowserTextTests, WrapsBeforeDots)
{
    IAUX_EXPECT_TRUE(AssetBrowserText::wrapFilename("material_default.shader", 12, 3, measureAssetText) == (std::vector<std::string>{"material_", "default", ".shader"}));
    IAUX_EXPECT_TRUE(AssetBrowserText::wrapFilename("abcdefgh.mat", 9, 3, measureAssetText) == (std::vector<std::string>{"abcdefgh", ".mat"}));
}

IAUX_TEST(AssetBrowserTextTests, WrapsAtHyphensAndSpaces)
{
    IAUX_EXPECT_TRUE(AssetBrowserText::wrapFilename("some-long-name.txt", 10, 3, measureAssetText) == (std::vector<std::string>{"some-long-", "name.txt"}));
    IAUX_EXPECT_TRUE(AssetBrowserText::wrapFilename("hello world.png", 8, 3, measureAssetText) == (std::vector<std::string>{"hello ", "world", ".png"}));
}

IAUX_TEST(AssetBrowserTextTests, WrapsLongUnbrokenStrings)
{
    IAUX_EXPECT_TRUE(AssetBrowserText::wrapFilename("abcdefghijklmnopqrstuvwxyz", 10, 3, measureAssetText) == (std::vector<std::string>{"abcdefghij", "klmnopqrst", "uvwxyz"}));
}

IAUX_TEST(AssetBrowserTextTests, MiddleEllipsisKeepsExtension)
{
    const std::string filename = "material_default_shaded_environment_light.shader";
    const auto lines = AssetBrowserText::wrapFilename(filename, 16, 3, measureAssetText);
    IAUX_EXPECT_TRUE(lines == (std::vector<std::string>{"material_", "default_shaded_", "env...ght.shader"}));

    const auto unbroken = AssetBrowserText::wrapFilename("abcdefghijklmnopqrstuvwxyz0123456789.png", 12, 3, measureAssetText);
    IAUX_EXPECT_EQUAL(unbroken.size(), (size_t)3);
    if (unbroken.size() == 3)
    {
        IAUX_EXPECT_TRUE(unbroken[2].find("...") != std::string::npos);
        IAUX_EXPECT_TRUE(unbroken[2].find("...") > 0);
        IAUX_EXPECT_TRUE(unbroken[2].substr(unbroken[2].size() - 4) == ".png");
    }

    IAUX_EXPECT_TRUE(AssetBrowserText::ellipsizeMiddle("abcdefghijklmnopqrstuvwxyz.txt", "abcdefghijklmnopqrstuvwxyz.txt", 14, measureAssetText) == "abcd...xyz.txt");
    IAUX_EXPECT_TRUE(AssetBrowserText::ellipsizeMiddle("abcdefghijklmnop", "abcdefghijklmnop", 9, measureAssetText) == "abc...nop");
}

IAUX_TEST(AssetBrowserTextTests, WrapsUTF8CharactersSafely)
{
    IAUX_EXPECT_TRUE(AssetBrowserText::wrapFilename("äöüäöüäöüäöü.png", 5, 3, measureAssetText) == (std::vector<std::string>{"äöüäö", "üäöüä", "ö...g"}));
    IAUX_EXPECT_TRUE(AssetBrowserText::wrapFilename("日本語日本語日本語日本語日本語.shader", 8, 3, measureAssetText) == (std::vector<std::string>{"日本語日本語日本", "語日本語日本語", ".shader"}));

    const std::string combining = "é";
    IAUX_EXPECT_EQUAL(AssetBrowserText::splitCharacters(combining + combining).size(), (size_t)2);

    const std::vector<std::string> names = {
        "🦀🦀🦀🦀🦀🦀🦀🦀🦀🦀🦀🦀🦀🦀🦀🦀🦀.png",
        "日本語日本語日本語日本語日本語日本語日本語日本語.shader",
        combining + combining + combining + combining + combining + combining + combining + combining + "_" + combining + combining + ".mat"};
    for (const auto &name : names)
    {
        for (int width = 8; width <= 14; ++width)
        {
            const auto lines = AssetBrowserText::wrapFilename(name, static_cast<float>(width), 3, measureAssetText);
            IAUX_EXPECT_TRUE(lines.size() <= 3);
            for (const auto &line : lines)
            {
                IAUX_EXPECT_TRUE(measureAssetText(line) <= static_cast<float>(width));
                for (size_t i = 0; i < line.size();)
                {
                    const unsigned char c = static_cast<unsigned char>(line[i]);
                    const size_t length = c < 0x80 ? 1 : (c & 0xe0) == 0xc0 ? 2 : (c & 0xf0) == 0xe0 ? 3 : (c & 0xf8) == 0xf0 ? 4 : 0;
                    IAUX_EXPECT_TRUE(length > 0 && i + length <= line.size());
                    if (length == 0 || i + length > line.size())
                    {
                        break;
                    }
                    for (size_t j = 1; j < length; ++j)
                    {
                        IAUX_EXPECT_TRUE((static_cast<unsigned char>(line[i + j]) & 0xc0) == 0x80);
                    }
                    i += length;
                }
            }
            const std::string extension = name.substr(name.find_last_of('.'));
            if (measureAssetText("..." + extension) <= static_cast<float>(width))
            {
                IAUX_EXPECT_TRUE(!lines.empty() && lines.back().size() >= extension.size() &&
                                 lines.back().substr(lines.back().size() - extension.size()) == extension);
            }
        }
    }
}
