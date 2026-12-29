#include <iaux/test/iaTest.h>

#include <igor/entities/iEntityIDPath.h>

using namespace igor;

IAUX_TEST(EntityIDPathTests, Constructors)
{
    iEntityIDPath empty;
    IAUX_EXPECT_TRUE(empty.getPath().empty());
    IAUX_EXPECT_EQUAL(empty.toString(), "");

    const iEntityID a;
    const iEntityID b;
    iaString text = "/";
    text += a.toString();
    text += "/";
    text += b.toString();

    iEntityIDPath fromString(text);
    IAUX_EXPECT_EQUAL(fromString.getPath().size(), 2);
    IAUX_EXPECT_TRUE(fromString.getPath()[0] == a);
    IAUX_EXPECT_TRUE(fromString.getPath()[1] == b);
    IAUX_EXPECT_EQUAL(fromString.toString(), text);

    iEntityIDPath copy(fromString);
    IAUX_EXPECT_TRUE(copy == fromString);
    IAUX_EXPECT_EQUAL(copy.getPath().size(), 2);
}

IAUX_TEST(EntityIDPathTests, AppendCompareReverse)
{
    const iEntityID a;
    const iEntityID b;
    const iEntityID c;

    iEntityIDPath path;
    path += a;
    path += b;
    path += c;
    IAUX_EXPECT_EQUAL(path.getPath().size(), 3);
    IAUX_EXPECT_TRUE(path.getPath()[0] == a);
    IAUX_EXPECT_TRUE(path.getPath()[2] == c);

    iEntityIDPath same(path);
    IAUX_EXPECT_TRUE(path == same);
    IAUX_EXPECT_FALSE(path != same);

    iEntityIDPath shorter;
    shorter += a;
    shorter += b;
    IAUX_EXPECT_TRUE(path != shorter);
    IAUX_EXPECT_FALSE(path == shorter);

    path.reverse();
    IAUX_EXPECT_TRUE(path.getPath()[0] == c);
    IAUX_EXPECT_TRUE(path.getPath()[1] == b);
    IAUX_EXPECT_TRUE(path.getPath()[2] == a);
    path.reverse();
    IAUX_EXPECT_TRUE(path == same);

    // toString round trip
    iEntityIDPath parsed(same.toString());
    IAUX_EXPECT_TRUE(parsed == same);
}
