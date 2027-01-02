#include <iaux/test/iaTest.h>

#include <igor/data/iMimeData.h>
using namespace igor;

#include <cstring>
#include <algorithm>

IAUX_TEST(MimeDataTests, ArbitraryData)
{
    iMimeData mimeData;

    IAUX_EXPECT_FALSE(mimeData.hasData());

    uint8 srcData[] = {1,2,3,4,5,6,7,8,9,0};
    mimeData.setData("mytype", srcData, 10);

    IAUX_EXPECT_TRUE(mimeData.hasData());
    IAUX_EXPECT_TRUE(mimeData.hasType("mytype"));
    IAUX_EXPECT_FALSE(mimeData.hasType("othertype"));

    uint8 *data = nullptr;
    uint32 dataSize = 0;
    mimeData.getData("mytype", &data, dataSize);

    IAUX_EXPECT_EQUAL(dataSize, 10);
    IAUX_EXPECT_TRUE(data != nullptr);
    IAUX_EXPECT_TRUE(data != srcData);
    IAUX_EXPECT_TRUE(std::memcmp(data, srcData, 10) == 0);

    // the stored data is a copy, changing the source afterwards does not affect it
    srcData[3] = 42;
    IAUX_EXPECT_EQUAL(data[3], 4);
}

IAUX_TEST(MimeDataTests, OverwriteAndMultipleTypes)
{
    iMimeData mimeData;

    uint8 first[] = {1, 2, 3};
    uint8 second[] = {9, 8, 7, 6, 5};
    uint8 other[] = {4, 4};

    mimeData.setData("a", first, 3);
    mimeData.setData("b", other, 2);
    mimeData.setData("a", second, 5);

    uint8 *data = nullptr;
    uint32 dataSize = 0;
    mimeData.getData("a", &data, dataSize);
    IAUX_EXPECT_EQUAL(dataSize, 5);
    IAUX_EXPECT_TRUE(std::memcmp(data, second, 5) == 0);

    mimeData.getData("b", &data, dataSize);
    IAUX_EXPECT_EQUAL(dataSize, 2);
    IAUX_EXPECT_TRUE(std::memcmp(data, other, 2) == 0);

    std::vector<iaString> types = mimeData.getTypes();
    IAUX_EXPECT_EQUAL(types.size(), 2);
    IAUX_EXPECT_TRUE(std::find(types.begin(), types.end(), iaString("a")) != types.end());
    IAUX_EXPECT_TRUE(std::find(types.begin(), types.end(), iaString("b")) != types.end());

    mimeData.clear();
    IAUX_EXPECT_FALSE(mimeData.hasData());
    IAUX_EXPECT_FALSE(mimeData.hasType("a"));
    IAUX_EXPECT_EQUAL(mimeData.getTypes().size(), 0);
}

IAUX_TEST(MimeDataTests, TextData)
{
    iMimeData mimeData;

    IAUX_EXPECT_FALSE(mimeData.hasText());

    mimeData.setText("my text");
    iaString text = mimeData.getText();

    IAUX_EXPECT_EQUAL(text, "my text");
    IAUX_EXPECT_TRUE(mimeData.hasText());
    IAUX_EXPECT_TRUE(mimeData.hasType("text/plain"));

    mimeData.setText("replaced");
    IAUX_EXPECT_EQUAL(mimeData.getText(), "replaced");

    mimeData.setText("");
    IAUX_EXPECT_EQUAL(mimeData.getText(), "");
    IAUX_EXPECT_TRUE(mimeData.hasText());
}

IAUX_TEST(MimeDataTests, WidgetIDData)
{
    iMimeData mimeData;

    IAUX_EXPECT_FALSE(mimeData.hasWidgetID());

    mimeData.setWidgetID(1337);
    iWidgetID id = mimeData.getWidgetID();

    IAUX_EXPECT_EQUAL(id, 1337);
    IAUX_EXPECT_TRUE(mimeData.hasWidgetID());
    IAUX_EXPECT_FALSE(mimeData.hasText());
    IAUX_EXPECT_FALSE(mimeData.hasResourceID());

    mimeData.setWidgetID(99);
    IAUX_EXPECT_EQUAL(mimeData.getWidgetID(), 99);
}

IAUX_TEST(MimeDataTests, ResourceIDData)
{
    iMimeData mimeData;

    IAUX_EXPECT_FALSE(mimeData.hasResourceID());

    iResourceID resourceID;
    mimeData.setResourceID(resourceID);

    IAUX_EXPECT_TRUE(mimeData.hasResourceID());
    IAUX_EXPECT_TRUE(mimeData.getResourceID() == resourceID);
    IAUX_EXPECT_FALSE(mimeData.hasWidgetID());
    IAUX_EXPECT_TRUE(mimeData.hasType("application/vnd.igor.resource-id"));
}

IAUX_TEST(MimeDataTests, CopyAndCompare)
{
    iMimeData a;
    a.setText("hello");
    a.setWidgetID(7);

    iMimeData b(a);
    IAUX_EXPECT_TRUE(a == b);
    IAUX_EXPECT_FALSE(a != b);
    IAUX_EXPECT_EQUAL(b.getText(), "hello");
    IAUX_EXPECT_EQUAL(b.getWidgetID(), 7);

    // copies are independent
    b.setWidgetID(8);
    IAUX_EXPECT_TRUE(a != b);
    IAUX_EXPECT_EQUAL(a.getWidgetID(), 7);

    iMimeData c;
    c = a;
    IAUX_EXPECT_TRUE(a == c);

    c.setText("other");
    IAUX_EXPECT_TRUE(a != c);
    IAUX_EXPECT_EQUAL(a.getText(), "hello");

    // different set of types
    iMimeData d;
    d.setText("hello");
    IAUX_EXPECT_TRUE(a != d);
}

IAUX_TEST(MimeDataTests, MissingResourceID)
{
    iMimeData mimeData;

    // without resource id data, the invalid resource id is expected
    const iResourceID id = mimeData.getResourceID();
    IAUX_EXPECT_FALSE(id.isValid());
    IAUX_EXPECT_TRUE(id == iResourceID::getInvalid());
}

IAUX_TEST(MimeDataTests, ResourceIDRoundTrip)
{
    iMimeData mimeData;
    const iResourceID resourceID;
    mimeData.setResourceID(resourceID);
    IAUX_EXPECT_TRUE(mimeData.getResourceID() == resourceID);

    const iResourceID other(0x1234567890abcdefULL);
    mimeData.setResourceID(other);
    IAUX_EXPECT_TRUE(mimeData.getResourceID() == other);
    IAUX_EXPECT_TRUE(mimeData.hasResourceID());
}

IAUX_TEST(MimeDataTests, MissingTypesAndAssignmentResult)
{
    iMimeData mimeData;
    IAUX_EXPECT_FALSE(mimeData.hasType("missing"));
    IAUX_EXPECT_TRUE(mimeData.getTypes().empty());
    IAUX_EXPECT_EQUAL(mimeData.getText(), "");
    IAUX_EXPECT_EQUAL(mimeData.getWidgetID(), 0);

    // assignment returns *this, so assignments can be chained
    iMimeData a;
    a.setText("chain");
    iMimeData b;
    iMimeData c;
    c = b = a;
    IAUX_EXPECT_EQUAL(b.getText(), "chain");
    IAUX_EXPECT_EQUAL(c.getText(), "chain");

    // self assignment keeps the data
    a = a;
    IAUX_EXPECT_EQUAL(a.getText(), "chain");
}

IAUX_TEST(MimeDataTests, EntityIDData)
{
    iMimeData mime;
    IAUX_EXPECT_FALSE(mime.hasEntityID());

    const iEntityID entity(iaString("0123-4567-89ab-cdef"));
    const iaUUID scene(iaString("1111-2222-3333-4444"));
    mime.setEntityID(entity, scene);

    IAUX_EXPECT_TRUE(mime.hasEntityID());
    IAUX_EXPECT_TRUE(mime.hasType("application/vnd.igor.entity-id"));
    IAUX_EXPECT_TRUE(mime.hasType("application/vnd.igor.entity-scene-id"));
    IAUX_EXPECT_FALSE(mime.hasResourceID());
    IAUX_EXPECT_TRUE(mime.getEntityID() == entity);
    IAUX_EXPECT_TRUE(mime.getEntitySceneID() == scene);

    iMimeData copy(mime);
    IAUX_EXPECT_TRUE(copy == mime);
    mime.clear();
    IAUX_EXPECT_FALSE(mime.hasEntityID());
}
