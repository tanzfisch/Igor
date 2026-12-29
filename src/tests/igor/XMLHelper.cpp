#include <iaux/test/iaTest.h>

#include <igor/data/iXMLHelper.h>

using namespace igor;

static TiXmlElement *parseRoot(TiXmlDocument &document, const char *xml)
{
    document.Parse(xml);
    return document.RootElement();
}

IAUX_TEST(XMLHelperTests, StringAndFloat)
{
    TiXmlDocument document;
    TiXmlElement *root = parseRoot(document,
                                   "<Root>"
                                   "<Name>hello</Name>"
                                   "<Value>2.5</Value>"
                                   "<Spaced>  3.5 </Spaced>"
                                   "<Empty></Empty>"
                                   "<Nested><Inner>x</Inner></Nested>"
                                   "</Root>");
    IAUX_EXPECT_TRUE(root != nullptr);

    IAUX_EXPECT_EQUAL(iXMLHelper::getValue<iaString>(root, "Name", "default"), "hello");
    IAUX_EXPECT_EQUAL(iXMLHelper::getValue<iaString>(root, "Missing", "default"), "default");
    IAUX_EXPECT_EQUAL(iXMLHelper::getValue<iaString>(root, "Empty", "default"), "default");

    IAUX_EXPECT_NEAR(iXMLHelper::getValue<float32>(root, "Value", 0.0f), 2.5f, 1e-6);
    IAUX_EXPECT_NEAR(iXMLHelper::getValue<float32>(root, "Spaced", 0.0f), 3.5f, 1e-6);
    IAUX_EXPECT_NEAR(iXMLHelper::getValue<float32>(root, "Missing", -1.0f), -1.0f, 1e-6);
    IAUX_EXPECT_NEAR(iXMLHelper::getValue<float32>(root, "Empty", -1.0f), -1.0f, 1e-6);

    // only direct children are found
    IAUX_EXPECT_EQUAL(iXMLHelper::getValue<iaString>(root, "Inner", "default"), "default");
}

IAUX_TEST(XMLHelperTests, VectorAndColor)
{
    TiXmlDocument document;
    TiXmlElement *root = parseRoot(document,
                                   "<Root>"
                                   "<Pos>1.5, 2.5</Pos>"
                                   "<BadPos>1.5</BadPos>"
                                   "<Color>0.1, 0.2, 0.3</Color>"
                                   "<BadColor>0.1, 0.2</BadColor>"
                                   "</Root>");
    IAUX_EXPECT_TRUE(root != nullptr);

    const iaVector2f pos = iXMLHelper::getValue<iaVector2f>(root, "Pos", iaVector2f());
    IAUX_EXPECT_NEAR(pos._x, 1.5f, 1e-6);
    IAUX_EXPECT_NEAR(pos._y, 2.5f, 1e-6);

    const iaVector2f badPos = iXMLHelper::getValue<iaVector2f>(root, "BadPos", iaVector2f(9.0f, 9.0f));
    IAUX_EXPECT_NEAR(badPos._x, 9.0f, 1e-6);
    const iaVector2f missingPos = iXMLHelper::getValue<iaVector2f>(root, "Missing", iaVector2f(8.0f, 7.0f));
    IAUX_EXPECT_NEAR(missingPos._y, 7.0f, 1e-6);

    const iaColor3f color = iXMLHelper::getValue<iaColor3f>(root, "Color", iaColor3f());
    IAUX_EXPECT_NEAR(color._r, 0.1f, 1e-6);
    IAUX_EXPECT_NEAR(color._g, 0.2f, 1e-6);
    IAUX_EXPECT_NEAR(color._b, 0.3f, 1e-6);

    const iaColor3f badColor = iXMLHelper::getValue<iaColor3f>(root, "BadColor", iaColor3f(1.0f, 1.0f, 1.0f));
    IAUX_EXPECT_NEAR(badColor._r, 1.0f, 1e-6);
    IAUX_EXPECT_NEAR(badColor._g, 1.0f, 1e-6);
}
