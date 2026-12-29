#include <iaux/test/iaTest.h>

#include <igor/data/iItem.h>
#include <igor/data/iItemData.h>
#include <igor/data/iItemPath.h>
#include <igor/igor.h>

using namespace igor;

IAUX_TEST(ItemPathTests, Constructors)
{
    iItemPath empty;
    IAUX_EXPECT_TRUE(empty.getPath().empty());
    IAUX_EXPECT_EQUAL(empty.toString(), "");

    iItemPath fromString("root/child/leaf");
    IAUX_EXPECT_EQUAL(fromString.getPath().size(), 3);
    IAUX_EXPECT_EQUAL(fromString.getPath()[0], "root");
    IAUX_EXPECT_EQUAL(fromString.getPath()[1], "child");
    IAUX_EXPECT_EQUAL(fromString.getPath()[2], "leaf");
    IAUX_EXPECT_EQUAL(fromString.toString(), "/root/child/leaf");

    iItemPath single("only");
    IAUX_EXPECT_EQUAL(single.getPath().size(), 1);
    IAUX_EXPECT_EQUAL(single.toString(), "/only");

    std::vector<iaString> parts = {"a", "b"};
    iItemPath fromVector(parts);
    IAUX_EXPECT_EQUAL(fromVector.getPath().size(), 2);
    IAUX_EXPECT_EQUAL(fromVector.getPath()[1], "b");

    // leading slash is ignored by the split
    iItemPath leading("/a/b");
    IAUX_EXPECT_EQUAL(leading.getPath().size(), 2);
    IAUX_EXPECT_EQUAL(leading.getPath()[0], "a");
}

IAUX_TEST(ItemPathTests, AppendCompareReverse)
{
    iItemPath path("a");
    path += "b";
    path += "c";
    IAUX_EXPECT_EQUAL(path.getPath().size(), 3);
    IAUX_EXPECT_EQUAL(path.toString(), "/a/b/c");

    iItemPath same("a/b/c");
    IAUX_EXPECT_TRUE(path == same);
    IAUX_EXPECT_FALSE(path != same);

    iItemPath other("a/b");
    IAUX_EXPECT_TRUE(path != other);
    IAUX_EXPECT_FALSE(path == other);

    path.reverse();
    IAUX_EXPECT_EQUAL(path.toString(), "/c/b/a");
    path.reverse();
    IAUX_EXPECT_TRUE(path == same);

    iItemPath empty;
    empty.reverse();
    IAUX_EXPECT_TRUE(empty.getPath().empty());
}

IAUX_TEST(ItemTests, Values)
{
    iItem item;
    IAUX_EXPECT_FALSE(item.hasData());
    IAUX_EXPECT_TRUE(item.getParent() == nullptr);
    IAUX_EXPECT_TRUE(item.getItems().empty());
    IAUX_EXPECT_FALSE(item.hasValue("key"));

    item.setValue<iaString>("text", "hello");
    item.setValue<bool>("flag", true);
    item.setValue<uint64>("number", 1234567890123ULL);
    item.setValue<float64>("real", 1.5);

    IAUX_EXPECT_TRUE(item.hasData());
    IAUX_EXPECT_TRUE(item.hasValue("text"));
    IAUX_EXPECT_TRUE(item.hasValue("flag"));
    IAUX_EXPECT_FALSE(item.hasValue("missing"));

    IAUX_EXPECT_EQUAL(item.getValue<iaString>("text"), "hello");
    IAUX_EXPECT_TRUE(item.getValue<bool>("flag") == true);
    IAUX_EXPECT_EQUAL(item.getValue<uint64>("number"), 1234567890123ULL);
    IAUX_EXPECT_EQUAL(item.getValue<float64>("real"), 1.5);

    item.setValue<bool>("flag", false);
    IAUX_EXPECT_TRUE(item.getValue<bool>("flag") == false);
    item.setValue<iaString>("text", "");
    IAUX_EXPECT_EQUAL(item.getValue<iaString>("text"), "");

    const iaUUID uuid;
    item.setValue<iaUUID>("uuid", uuid);
    IAUX_EXPECT_TRUE(item.getValue<iaUUID>("uuid") == uuid);

    // missing values return defaults
    IAUX_EXPECT_EQUAL(item.getValue<iaString>("missing"), "");
    IAUX_EXPECT_TRUE(item.getValue<bool>("missing") == false);
    IAUX_EXPECT_EQUAL(item.getValue<uint64>("missing"), 0);
    IAUX_EXPECT_EQUAL(item.getValue<float64>("missing"), 0.0);

    item.clear();
    IAUX_EXPECT_FALSE(item.hasData());
    IAUX_EXPECT_FALSE(item.hasValue("text"));
}

IAUX_TEST(ItemTests, Children)
{
    iItem root;
    IAUX_EXPECT_TRUE(root.getID().isEmpty());

    iItemPtr a = root.addItem("a");
    iItemPtr b = root.addItem("b");
    IAUX_EXPECT_TRUE(a != nullptr);
    IAUX_EXPECT_TRUE(b != nullptr);
    IAUX_EXPECT_EQUAL(a->getID(), "a");
    IAUX_EXPECT_EQUAL(b->getID(), "b");
    IAUX_EXPECT_TRUE(a->getParent() == &root);
    IAUX_EXPECT_TRUE(b->getParent() == &root);

    const std::vector<iItemPtr> items = root.getItems();
    IAUX_EXPECT_EQUAL(items.size(), 2);
    IAUX_EXPECT_TRUE(items[0] == a);
    IAUX_EXPECT_TRUE(items[1] == b);

    iItemPtr nested = a->addItem("nested");
    IAUX_EXPECT_TRUE(nested->getParent() == a);
    IAUX_EXPECT_EQUAL(a->getItems().size(), 1);

    root.removeItem(a);
    IAUX_EXPECT_EQUAL(root.getItems().size(), 1);
    IAUX_EXPECT_TRUE(root.getItems()[0] == b);

    root.clear();
    IAUX_EXPECT_TRUE(root.getItems().empty());

    // removing an item that is not a child logs an error and leaves the children unchanged
    iItemPtr c = root.addItem("c");
    iItemPtr d = root.addItem("d");
    iItemPtr grandchild = c->addItem("grandchild");
    root.removeItem(grandchild);
    IAUX_EXPECT_EQUAL(root.getItems().size(), 2);
    IAUX_EXPECT_TRUE(root.getItems()[0] == c);
    IAUX_EXPECT_TRUE(root.getItems()[1] == d);
    IAUX_EXPECT_EQUAL(c->getItems().size(), 1);
    IAUX_EXPECT_TRUE(c->getItems()[0] == grandchild);

    // removing nullptr logs an error and leaves the children unchanged
    root.removeItem(nullptr);
    IAUX_EXPECT_EQUAL(root.getItems().size(), 2);

    // removing from an item without children
    d->removeItem(c);
    IAUX_EXPECT_TRUE(d->getItems().empty());
    IAUX_EXPECT_EQUAL(root.getItems().size(), 2);
}

IAUX_TEST(ItemTests, Compare)
{
    iItem a;
    iItem b;
    IAUX_EXPECT_TRUE(a == b);

    a.setValue<uint64>("x", 1);
    IAUX_EXPECT_TRUE(a != b);
    b.setValue<uint64>("x", 1);
    IAUX_EXPECT_TRUE(a == b);

    b.setValue<uint64>("x", 2);
    IAUX_EXPECT_TRUE(a != b);
    b.setValue<uint64>("x", 1);

    iItemPtr child = a.addItem("child");
    child->setValue<iaString>("name", "n");
    IAUX_EXPECT_TRUE(a != b);

    iItemPtr childB = b.addItem("child");
    IAUX_EXPECT_TRUE(a != b);
    childB->setValue<iaString>("name", "n");
    IAUX_EXPECT_TRUE(a == b);

    b.addItem("second");
    IAUX_EXPECT_TRUE(a != b);
}

IAUX_TEST(ItemDataTests, AddGetRemove)
{
    iItemData data;
    IAUX_EXPECT_TRUE(data.getItems().empty());

    iItemPtr a = data.addItem("a");
    iItemPtr b = data.addItem("b");
    IAUX_EXPECT_EQUAL(data.getItems().size(), 2);
    IAUX_EXPECT_EQUAL(a->getID(), "a");

    iItemPtr a1 = a->addItem("a1");
    iItemPtr a1x = a1->addItem("x");

    IAUX_EXPECT_TRUE(data.getItem(iItemPath("a")) == a);
    IAUX_EXPECT_TRUE(data.getItem(iItemPath("b")) == b);
    IAUX_EXPECT_TRUE(data.getItem(iItemPath("a/a1")) == a1);
    IAUX_EXPECT_TRUE(data.getItem(iItemPath("a/a1/x")) == a1x);
    IAUX_EXPECT_TRUE(data.getItem(iItemPath("a/missing")) == nullptr);
    IAUX_EXPECT_TRUE(data.getItem(iItemPath("missing")) == nullptr);
    IAUX_EXPECT_TRUE(data.getItem(iItemPath("a/a1/x/deeper")) == nullptr);

    // empty path addresses the root
    IAUX_EXPECT_TRUE(data.getItem(iItemPath()) != nullptr);

    data.removeItem(b);
    IAUX_EXPECT_EQUAL(data.getItems().size(), 1);
    IAUX_EXPECT_TRUE(data.getItem(iItemPath("b")) == nullptr);

    data.clear();
    IAUX_EXPECT_TRUE(data.getItems().empty());
}

IAUX_TEST(ItemDataTests, Compare)
{
    iItemData a;
    iItemData b;
    IAUX_EXPECT_TRUE(a == b);
    IAUX_EXPECT_FALSE(a != b);

    a.addItem("x")->setValue<float64>("v", 1.0);
    IAUX_EXPECT_TRUE(a != b);

    b.addItem("x")->setValue<float64>("v", 1.0);
    IAUX_EXPECT_TRUE(a == b);

    b.getItem(iItemPath("x"))->setValue<float64>("v", 2.0);
    IAUX_EXPECT_TRUE(a != b);
}
