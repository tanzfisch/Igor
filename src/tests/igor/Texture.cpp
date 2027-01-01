#include <iaux/test/iaTest.h>

#include <igor/resources/texture/iTexture.h>
#include <igor/resources/texture/iTextureFactory.h>
#include <igor/resources/config/iConfig.h>
#include <igor/resources/iResourceManager.h>

#include <cstddef>
#include <filesystem>
#include <string>

using namespace igor;

IAUX_TEST(TextureTests, MipMapCalculation)
{
    IAUX_EXPECT_EQUAL(iTexture::calcMipMapLevels(128, 128), 8);
    IAUX_EXPECT_EQUAL(iTexture::calcMipMapLevels(128, 64), 8);
    IAUX_EXPECT_EQUAL(iTexture::calcMipMapLevels(64, 128), 8);
    IAUX_EXPECT_EQUAL(iTexture::calcMipMapLevels(1, 1), 1);

    IAUX_EXPECT_EQUAL(iTexture::calcMipMapLevels(2, 2), 2);
    IAUX_EXPECT_EQUAL(iTexture::calcMipMapLevels(1024, 1), 11);
    IAUX_EXPECT_EQUAL(iTexture::calcMipMapLevels(1, 4096), 13);

    // non power of two: 100 -> 50 -> 25 -> 12 -> 6 -> 3 -> 1
    IAUX_EXPECT_EQUAL(iTexture::calcMipMapLevels(100, 10), 7);
    IAUX_EXPECT_EQUAL(iTexture::calcMipMapLevels(3, 5), 3);

    // zero or negative sizes are invalid and trigger a con_assert in calcMipMapLevels
}

IAUX_TEST(TextureTests, LoadImageFileWithoutRendering)
{
    const bool createdConfig = !iConfig::isInstantiated();
    if (createdConfig)
    {
        iConfig::createInstance();
    }
    const bool createdResourceManager = !iResourceManager::isInstantiated();
    if (createdResourceManager)
    {
        iResourceManager::createInstance();
    }

    const std::string filename = (std::filesystem::temp_directory_path() / "igor_test_texture_image.png").string();
    unsigned char pixels[4 * 2 * 4];
    for (size_t i = 0; i < sizeof(pixels); ++i)
    {
        pixels[i] = 255;
    }
    pixels[3] = 128;

    iPixmapPtr pixmap = iPixmap::createPixmap(4, 2, iColorFormat::RGBA, pixels);
    IAUX_EXPECT_TRUE(iTextureFactory::writePixmap(pixmap, iaString(filename.c_str())));

    {
        iParameters parameters({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_TEXTURE},
                                {IGOR_RESOURCE_PARAM_SOURCE, iaString(filename.c_str())},
                                {IGOR_RESOURCE_PARAM_CACHE_MODE, iResourceCacheMode::DontCache}});
        iTexturePtr texture = iResourceManager::getInstance().loadResource<iTexture>(parameters);
        IAUX_EXPECT_TRUE(texture != nullptr);
        if (texture != nullptr)
        {
            IAUX_EXPECT_TRUE(texture->isValid());
            IAUX_EXPECT_TRUE(texture->isProcessed());
            IAUX_EXPECT_EQUAL(texture->getWidth(), 4);
            IAUX_EXPECT_EQUAL(texture->getHeight(), 2);
            IAUX_EXPECT_TRUE(texture->getColorFormat() == iColorFormat::RGBA);
            IAUX_EXPECT_TRUE(texture->hasTransparency());
            IAUX_EXPECT_EQUAL(texture->getMipMapLevels(), 3u);
        }

        parameters.setParameter(IGOR_RESOURCE_PARAM_TEXTURE_BUILD_MODE, iTextureBuildMode::Normal);
        iTexturePtr normal = iResourceManager::getInstance().loadResource<iTexture>(parameters);
        IAUX_EXPECT_TRUE(normal != nullptr);
        if (normal != nullptr)
        {
            IAUX_EXPECT_TRUE(normal->isValid());
            IAUX_EXPECT_EQUAL(normal->getWidth(), 4);
            IAUX_EXPECT_EQUAL(normal->getHeight(), 2);
            IAUX_EXPECT_TRUE(normal->getBuildMode() == iTextureBuildMode::Normal);
            IAUX_EXPECT_EQUAL(normal->getMipMapLevels(), 1u);
        }
    }

    std::filesystem::remove(filename);

    if (createdResourceManager)
    {
        iResourceManager::destroyInstance();
    }
    if (createdConfig)
    {
        iConfig::destroyInstance();
    }
}
