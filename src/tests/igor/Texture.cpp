#include <iaux/test/iaTest.h>

#include <igor/resources/texture/iTexture.h>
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
