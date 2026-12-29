#include <iaux/test/iaTest.h>

#include <igor/resources/texture/iPixmap.h>

#include <cstring>
using namespace igor;

IAUX_TEST(PixmapTests, CreateRGB)
{
    auto pixmap = iPixmap::createPixmap(10, 20, iColorFormat::RGB);

    IAUX_EXPECT_EQUAL(pixmap->getWidth(), 10);
    IAUX_EXPECT_EQUAL(pixmap->getHeight(), 20);
    IAUX_EXPECT_EQUAL(pixmap->getBytesPerPixel(), 3);
    IAUX_EXPECT_TRUE(pixmap->getColorFormat() == iColorFormat::RGB);
    IAUX_EXPECT_TRUE(pixmap->getData() != nullptr);

    // new pixmaps are cleared to zero
    const uint8 *data = pixmap->getData();
    bool allZero = true;
    for (uint32 i = 0; i < 10 * 20 * 3; ++i)
    {
        if (data[i] != 0)
        {
            allZero = false;
        }
    }
    IAUX_EXPECT_TRUE(allZero);
}

IAUX_TEST(PixmapTests, CreateFromData)
{
    uint8 source[2 * 2 * 4];
    for (uint32 i = 0; i < sizeof(source); ++i)
    {
        source[i] = static_cast<uint8>(i * 10);
    }

    auto pixmap = iPixmap::createPixmap(2, 2, iColorFormat::RGBA, source);

    IAUX_EXPECT_EQUAL(pixmap->getBytesPerPixel(), 4);
    IAUX_EXPECT_TRUE(pixmap->getColorFormat() == iColorFormat::RGBA);
    IAUX_EXPECT_TRUE(std::memcmp(pixmap->getData(), source, sizeof(source)) == 0);

    // pixel (1, 1) is the last pixel, bytes 12..15
    iaColor4c pixel = pixmap->getPixelRGBA(1, 1);
    IAUX_EXPECT_EQUAL(pixel._r, 120);
    IAUX_EXPECT_EQUAL(pixel._g, 130);
    IAUX_EXPECT_EQUAL(pixel._b, 140);
    IAUX_EXPECT_EQUAL(pixel._a, 150);
}

IAUX_TEST(PixmapTests, GetSetRGB)
{
    auto pixmap = iPixmap::createPixmap(10, 10, iColorFormat::RGB);

    iaColor3c in(10, 20, 30);

    pixmap->setPixel(5, 5, in);
    auto out = pixmap->getPixelRGB(5, 5);
    IAUX_EXPECT_EQUAL(in, out);

    // neighbouring pixels are untouched
    IAUX_EXPECT_EQUAL(pixmap->getPixelRGB(4, 5), iaColor3c(0, 0, 0));
    IAUX_EXPECT_EQUAL(pixmap->getPixelRGB(6, 5), iaColor3c(0, 0, 0));
    IAUX_EXPECT_EQUAL(pixmap->getPixelRGB(5, 4), iaColor3c(0, 0, 0));
    IAUX_EXPECT_EQUAL(pixmap->getPixelRGB(5, 6), iaColor3c(0, 0, 0));

    // corners
    iaColor3c topLeft(1, 2, 3);
    iaColor3c bottomRight(250, 251, 252);
    pixmap->setPixel(0, 0, topLeft);
    pixmap->setPixel(9, 9, bottomRight);
    IAUX_EXPECT_EQUAL(pixmap->getPixelRGB(0, 0), topLeft);
    IAUX_EXPECT_EQUAL(pixmap->getPixelRGB(9, 9), bottomRight);

    // raw layout is row major, RGB
    pixmap->setPixel(2, 1, iaColor3c(7, 8, 9));
    const uint8 *data = pixmap->getData();
    const uint32 offset = (1 * 10 + 2) * 3;
    IAUX_EXPECT_EQUAL(data[offset + 0], 7);
    IAUX_EXPECT_EQUAL(data[offset + 1], 8);
    IAUX_EXPECT_EQUAL(data[offset + 2], 9);
}

IAUX_TEST(PixmapTests, GetSetRGBA)
{
    auto pixmap = iPixmap::createPixmap(10, 10, iColorFormat::RGBA);

    iaColor4c in(10, 20, 30, 40);

    pixmap->setPixel(5, 5, in);
    auto out = pixmap->getPixelRGBA(5, 5);
    IAUX_EXPECT_EQUAL(in, out);

    IAUX_EXPECT_EQUAL(pixmap->getPixelRGBA(4, 5), iaColor4c(0, 0, 0, 0));

    iaColor4c corner(1, 2, 3, 4);
    pixmap->setPixel(9, 0, corner);
    IAUX_EXPECT_EQUAL(pixmap->getPixelRGBA(9, 0), corner);

    pixmap->setPixel(3, 7, iaColor4c(11, 12, 13, 14));
    const uint8 *data = pixmap->getData();
    const uint32 offset = (7 * 10 + 3) * 4;
    IAUX_EXPECT_EQUAL(data[offset + 0], 11);
    IAUX_EXPECT_EQUAL(data[offset + 1], 12);
    IAUX_EXPECT_EQUAL(data[offset + 2], 13);
    IAUX_EXPECT_EQUAL(data[offset + 3], 14);
}

IAUX_TEST(PixmapTests, SubPixelCoordinatesAreRounded)
{
    auto pixmap = iPixmap::createPixmap(10, 10, iColorFormat::RGB);

    pixmap->setPixel(5, 5, iaColor3c(1, 1, 1));
    pixmap->setPixel(6, 5, iaColor3c(2, 2, 2));

    IAUX_EXPECT_EQUAL(pixmap->getPixelRGB(5.2, 4.8), iaColor3c(1, 1, 1));
    IAUX_EXPECT_EQUAL(pixmap->getPixelRGB(5.8, 5.3), iaColor3c(2, 2, 2));

    // coordinates wrap around (fmod), so x == width reads pixel 0
    pixmap->setPixel(0, 0, iaColor3c(3, 3, 3));
    IAUX_EXPECT_EQUAL(pixmap->getPixelRGB(10, 0), iaColor3c(3, 3, 3));

    // within 0.5 of the edge rounds up to the size and wraps to pixel 0 instead of running off the row
    IAUX_EXPECT_EQUAL(pixmap->getPixelRGB(9.6, 0), iaColor3c(3, 3, 3));
    IAUX_EXPECT_EQUAL(pixmap->getPixelRGB(9.4, 0), pixmap->getPixelRGB(9, 0));
}

IAUX_TEST(PixmapTests, CoordinatesStayInBounds)
{
    // 4x3 RGBA pixmap, every pixel gets a unique color
    auto pixmap = iPixmap::createPixmap(4, 3, iColorFormat::RGBA);
    for (int y = 0; y < 3; ++y)
    {
        for (int x = 0; x < 4; ++x)
        {
            pixmap->setPixel(x, y, iaColor4c(x, y, 10 + x + y * 4, 255));
        }
    }

    // rounding up at the right and bottom edge wraps to the first column / row
    IAUX_EXPECT_EQUAL(pixmap->getPixelRGBA(3.6, 1), iaColor4c(0, 1, 14, 255));
    IAUX_EXPECT_EQUAL(pixmap->getPixelRGBA(1, 2.7), iaColor4c(1, 0, 11, 255));
    IAUX_EXPECT_EQUAL(pixmap->getPixelRGBA(3.9, 2.9), iaColor4c(0, 0, 10, 255));

    // negative coordinates wrap from the other side
    IAUX_EXPECT_EQUAL(pixmap->getPixelRGBA(-1, 0), iaColor4c(3, 0, 13, 255));
    IAUX_EXPECT_EQUAL(pixmap->getPixelRGBA(0, -1), iaColor4c(0, 2, 18, 255));
    IAUX_EXPECT_EQUAL(pixmap->getPixelRGBA(-0.4, 0), iaColor4c(0, 0, 10, 255));
    IAUX_EXPECT_EQUAL(pixmap->getPixelRGBA(-5, -4), iaColor4c(3, 2, 21, 255));

    // writing at the edge does not touch memory outside the pixmap
    pixmap->setPixel(3.6, 2.6, iaColor4c(7, 7, 7, 7));
    IAUX_EXPECT_EQUAL(pixmap->getPixelRGBA(0, 0), iaColor4c(7, 7, 7, 7));
    IAUX_EXPECT_EQUAL(pixmap->getPixelRGBA(3, 2), iaColor4c(3, 2, 21, 255));
}
