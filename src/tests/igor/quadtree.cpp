#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <igor/data/iQuadtree.h>
using namespace igor;

#include <algorithm>

static const iaRectanglef testRect1(-100, -100, 200, 200);
static const iaRectanglef testRect2(20, 0, 50, 50);
static const iaCirclef testCircle1(20, 10, 15);

template <typename Objects>
static std::vector<int> sortedIDs(const Objects &objects)
{
    std::vector<int> ids;
    for (const auto &object : objects)
    {
        ids.push_back(std::any_cast<int>(object->_userData));
    }
    std::sort(ids.begin(), ids.end());
    return ids;
}

template <typename Objects>
static bool hasIDs(const Objects &objects, const std::vector<int> &expected)
{
    return sortedIDs(objects) == expected;
}

template <typename NodePtr>
static bool isLeaf(const NodePtr &node)
{
    for (int i = 0; i < 4; ++i)
    {
        if (node->_children[i] != nullptr)
        {
            return false;
        }
    }
    return true;
}

IAUX_TEST(QuadtreeTests, EmptyTree)
{
    iQuadtreef tree(testRect1);

    IAUX_EXPECT_EQUAL(tree.getArea().getX(), testRect1.getX());
    IAUX_EXPECT_EQUAL(tree.getArea().getY(), testRect1.getY());
    IAUX_EXPECT_EQUAL(tree.getArea().getWidth(), testRect1.getWidth());
    IAUX_EXPECT_EQUAL(tree.getArea().getHeight(), testRect1.getHeight());
    IAUX_EXPECT_EQUAL(tree.getSplitThreshold(), 4);
    IAUX_EXPECT_EQUAL(tree.getMaxDepth(), 16);

    IAUX_EXPECT_TRUE(isLeaf(tree.getRoot()));
    IAUX_EXPECT_TRUE(tree.getRoot()->_objects.empty());
    IAUX_EXPECT_TRUE(tree.getRoot()->_parent.lock() == nullptr);

    iQuadtreef::Objects objects;
    tree.query(testCircle1, objects);
    tree.query(testRect1, objects);
    IAUX_EXPECT_TRUE(objects.empty());
}

IAUX_TEST(QuadtreeTests, AddObjectsAndClear)
{
    iQuadtreef tree(testRect1, 3);

    auto object1 = std::make_shared<iQuadtreef::Object>(iaCirclef(10, 10, 10), 10);
    auto object2 = std::make_shared<iQuadtreef::Object>(iaCirclef(40, 10, 10), 10);
    auto object3 = std::make_shared<iQuadtreef::Object>(iaCirclef(60, 10, 10), 10);
    auto object4 = std::make_shared<iQuadtreef::Object>(iaCirclef(90, 10, 10), 10);

    tree.insert(object1);
    tree.insert(object2);

    IAUX_EXPECT_EQUAL(object1.use_count(), 2);
    IAUX_EXPECT_EQUAL(object2.use_count(), 2);

    IAUX_EXPECT_TRUE(isLeaf(tree.getRoot()));
    IAUX_EXPECT_EQUAL(tree.getRoot()->_objects.size(), 2);

    tree.insert(object3);
    tree.insert(object4);

    IAUX_EXPECT_EQUAL(object3.use_count(), 2);
    IAUX_EXPECT_EQUAL(object2.use_count(), 2);

    IAUX_EXPECT_FALSE(isLeaf(tree.getRoot()));
    for (int i = 0; i < 4; ++i)
    {
        IAUX_EXPECT_TRUE(tree.getRoot()->_children[i] != nullptr);
        IAUX_EXPECT_TRUE(tree.getRoot()->_children[i]->_parent.lock() == tree.getRoot());
    }

    IAUX_EXPECT_EQUAL(tree.getRoot()->_objects.size(), 0);

    IAUX_EXPECT_TRUE(tree.getRoot()->_children[3]->_children[0] != nullptr);
    IAUX_EXPECT_TRUE(tree.getRoot()->_children[3]->_children[1] != nullptr);
    IAUX_EXPECT_TRUE(tree.getRoot()->_children[3]->_children[2] != nullptr);
    IAUX_EXPECT_TRUE(tree.getRoot()->_children[3]->_children[3] != nullptr);

    IAUX_EXPECT_EQUAL(tree.getRoot()->_children[3]->_children[0]->_objects.size(), 2);
    IAUX_EXPECT_EQUAL(tree.getRoot()->_children[3]->_children[1]->_objects.size(), 2);
    IAUX_EXPECT_TRUE(tree.getRoot()->_children[3]->_children[2]->_objects.empty());
    IAUX_EXPECT_TRUE(tree.getRoot()->_children[3]->_children[3]->_objects.empty());

    tree.clear();

    IAUX_EXPECT_EQUAL(object1.use_count(), 1);
    IAUX_EXPECT_EQUAL(object2.use_count(), 1);
    IAUX_EXPECT_EQUAL(object3.use_count(), 1);
    IAUX_EXPECT_EQUAL(object4.use_count(), 1);

    IAUX_EXPECT_TRUE(isLeaf(tree.getRoot()));
    IAUX_EXPECT_TRUE(tree.getRoot()->_objects.empty());
    IAUX_EXPECT_EQUAL(tree.getArea().getWidth(), testRect1.getWidth());

    // objects can be inserted again after clear (their parent nodes are gone)
    tree.insert(object1);
    IAUX_EXPECT_EQUAL(object1.use_count(), 2);
}

IAUX_TEST(QuadtreeTests, AddObjectsAndRemove)
{
    iQuadtreef tree(testRect1, 3);

    auto object1 = std::make_shared<iQuadtreef::Object>(iaCirclef(10, 10, 10), 1);
    auto object2 = std::make_shared<iQuadtreef::Object>(iaCirclef(40, 10, 10), 2);
    auto object3 = std::make_shared<iQuadtreef::Object>(iaCirclef(60, 10, 10), 3);
    auto object4 = std::make_shared<iQuadtreef::Object>(iaCirclef(90, 10, 10), 4);

    tree.insert(object1);
    tree.insert(object2);
    tree.insert(object3);
    tree.insert(object4);

    tree.remove(object3);

    IAUX_EXPECT_EQUAL(object3.use_count(), 1);

    iQuadtreef::Objects objects;
    tree.query(testRect1, objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {1, 2, 4}));

    // removed object no longer references a node
    IAUX_EXPECT_TRUE(object3->_parent.expired());

    // and can be inserted again
    tree.insert(object3);
    IAUX_EXPECT_FALSE(object3->_parent.expired());
    objects.clear();
    tree.query(testRect1, objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {1, 2, 3, 4}));

    // remove and re-insert repeatedly
    for (int i = 0; i < 3; ++i)
    {
        tree.remove(object3);
        IAUX_EXPECT_TRUE(object3->_parent.expired());
        tree.insert(object3);
    }
    objects.clear();
    tree.query(testRect1, objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {1, 2, 3, 4}));
}

IAUX_TEST(QuadtreeTests, RemoveMergesEmptyNodes)
{
    iQuadtreef tree(testRect1, 3);

    auto object1 = std::make_shared<iQuadtreef::Object>(iaCirclef(10, 10, 10), 1);
    auto object2 = std::make_shared<iQuadtreef::Object>(iaCirclef(40, 10, 10), 2);
    auto object3 = std::make_shared<iQuadtreef::Object>(iaCirclef(60, 10, 10), 3);
    auto object4 = std::make_shared<iQuadtreef::Object>(iaCirclef(90, 10, 10), 4);

    tree.insert(object1);
    tree.insert(object2);
    tree.insert(object3);
    tree.insert(object4);
    IAUX_EXPECT_FALSE(isLeaf(tree.getRoot()));

    tree.remove(object2);
    tree.remove(object3);
    tree.remove(object4);

    tree.remove(object1);
    IAUX_EXPECT_TRUE(isLeaf(tree.getRoot()));
    IAUX_EXPECT_TRUE(tree.getRoot()->_objects.empty());
}

IAUX_TEST(QuadtreeTests, InsertOutOfBoundsAndDuplicates)
{
    iQuadtreef tree(testRect1, 3);

    auto inside = std::make_shared<iQuadtreef::Object>(iaCirclef(10, 10, 10), 1);
    auto outside = std::make_shared<iQuadtreef::Object>(iaCirclef(150, 10, 10), 2);

    tree.insert(inside);
    tree.insert(outside);

    IAUX_EXPECT_EQUAL(inside.use_count(), 2);
    IAUX_EXPECT_EQUAL(outside.use_count(), 1);
    IAUX_EXPECT_TRUE(outside->_parent.lock() == nullptr);

    tree.insert(inside);
    IAUX_EXPECT_EQUAL(inside.use_count(), 2);
    IAUX_EXPECT_EQUAL(tree.getRoot()->_objects.size(), 1);
}

IAUX_TEST(QuadtreeTests, MaxDepth)
{
    // split threshold 1 would split on every insert, but max depth 2 limits the tree
    iQuadtreef tree(testRect1, 1, 2);
    IAUX_EXPECT_EQUAL(tree.getMaxDepth(), 2);

    std::vector<std::shared_ptr<iQuadtreef::Object>> kept;
    for (int i = 0; i < 10; ++i)
    {
        auto object = std::make_shared<iQuadtreef::Object>(iaCirclef(10.0f + i * 0.1f, 10, 0.01f), i);
        kept.push_back(object);
        tree.insert(object);
    }

    iQuadtreef::Objects objects;
    tree.query(testRect1, objects);
    IAUX_EXPECT_EQUAL(objects.size(), 10);
}

IAUX_TEST(QuadtreeTests, AddObjectsAndQueryRectangle)
{
    iQuadtreef tree(testRect1, 3);

    auto object1 = std::make_shared<iQuadtreef::Object>(iaCirclef(10, 10, 5), 1);
    auto object2 = std::make_shared<iQuadtreef::Object>(iaCirclef(40, 10, 10), 2);
    auto object3 = std::make_shared<iQuadtreef::Object>(iaCirclef(60, 10, 10), 3);
    auto object4 = std::make_shared<iQuadtreef::Object>(iaCirclef(90, 10, 10), 4);

    tree.insert(object1);
    tree.insert(object2);
    tree.insert(object3);
    tree.insert(object4);

    iQuadtreef::Objects objects;
    tree.query(testRect2, objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {2, 3}));

    objects.clear();
    tree.query(testRect1, objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {1, 2, 3, 4}));

    // query outside the tree
    objects.clear();
    tree.query(iaRectanglef(500, 500, 10, 10), objects);
    IAUX_EXPECT_TRUE(objects.empty());

    // circle reaching into a neighbouring node is still found by queries in that neighbour
    iQuadtreed looseTree(iaRectangled(0, 0, 100, 100), 1);
    auto reaching = std::make_shared<iQuadtreed::Object>(iaCircled(45, 25, 20), 1);
    auto other = std::make_shared<iQuadtreed::Object>(iaCircled(10, 10, 1), 2);
    looseTree.insert(reaching);
    looseTree.insert(other);
    IAUX_EXPECT_FALSE(isLeaf(looseTree.getRoot()));

    iQuadtreed::Objects looseObjects;
    looseTree.query(iaCircled(62, 25, 1), looseObjects);
    IAUX_EXPECT_TRUE(hasIDs(looseObjects, {1}));

    looseObjects.clear();
    looseTree.query(iaRectangled(60, 20, 10, 10), looseObjects);
    IAUX_EXPECT_TRUE(hasIDs(looseObjects, {1}));
}

IAUX_TEST(QuadtreeTests, AddObjectsAndQueryCircle)
{
    iQuadtreef tree(testRect1, 3);

    auto object1 = std::make_shared<iQuadtreef::Object>(iaCirclef(10, 10, 10), 1);
    auto object2 = std::make_shared<iQuadtreef::Object>(iaCirclef(30, 10, 10), 2);
    auto object3 = std::make_shared<iQuadtreef::Object>(iaCirclef(60, 10, 10), 3);
    auto object4 = std::make_shared<iQuadtreef::Object>(iaCirclef(90, 10, 10), 4);

    tree.insert(object1);
    tree.insert(object2);
    tree.insert(object3);
    tree.insert(object4);

    iQuadtreef::Objects objects;
    tree.query(testCircle1, objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {1, 2}));

    objects.clear();
    tree.query(iaCirclef(90, 10, 1), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {4}));
}

IAUX_TEST(QuadtreeTests, MoveObjects)
{
    iQuadtreef tree(testRect1, 3);

    auto object1 = std::make_shared<iQuadtreef::Object>(iaCirclef(10, 10, 10), 1);
    auto object2 = std::make_shared<iQuadtreef::Object>(iaCirclef(30, 10, 10), 2);
    auto object3 = std::make_shared<iQuadtreef::Object>(iaCirclef(60, 10, 10), 3);
    auto object4 = std::make_shared<iQuadtreef::Object>(iaCirclef(90, 10, 10), 4);

    tree.insert(object1);
    tree.insert(object2);
    tree.insert(object3);
    tree.insert(object4);

    iQuadtreef::Objects objects;
    tree.query(testCircle1, objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {1, 2}));

    tree.update(object2, iaVector2f(50,50));
    tree.update(object3, iaVector2f(25,12));

    objects.clear();
    tree.query(testCircle1, objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {1, 3}));

    IAUX_EXPECT_EQUAL(object2->_circle._center, iaVector2f(50, 50));
    IAUX_EXPECT_EQUAL(object3->_circle._center, iaVector2f(25, 12));

    objects.clear();
    tree.query(iaCirclef(50, 50, 1), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {2}));

    // nothing lost or duplicated
    objects.clear();
    tree.query(testRect1, objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {1, 2, 3, 4}));

    // update with circle changes the radius as well
    tree.update(object4, iaCirclef(90, 10, 3));
    IAUX_EXPECT_EQUAL(object4->_circle._radius, 3.0f);
}

IAUX_TEST(QuadtreeTests, LooseStraddlingRootCenter)
{
    iQuadtreed tree(iaRectangled(-100, -100, 200, 200), 1);

    // two small objects force the root to split
    auto small1 = std::make_shared<iQuadtreed::Object>(iaCircled(-90, -90, 1), 1);
    auto small2 = std::make_shared<iQuadtreed::Object>(iaCircled(90, 90, 1), 2);
    auto big = std::make_shared<iQuadtreed::Object>(iaCircled(0, 0, 80), 3);

    tree.insert(small1);
    tree.insert(small2);
    tree.insert(big);

    IAUX_EXPECT_FALSE(isLeaf(tree.getRoot()));
    IAUX_EXPECT_TRUE(big->_parent.lock() == tree.getRoot());

    // query in every quadrant finds the large straddling circle
    const double offsets[2] = {-40.0, 40.0};
    for (int ix = 0; ix < 2; ++ix)
    {
        for (int iy = 0; iy < 2; ++iy)
        {
            const double qx = offsets[ix];
            const double qy = offsets[iy];

            iQuadtreed::Objects objects;
            tree.query(iaCircled(qx, qy, 1.0), objects);
            IAUX_EXPECT_TRUE(hasIDs(objects, {3}));

            objects.clear();
            tree.query(iaRectangled(qx - 1.0, qy - 1.0, 2.0, 2.0), objects);
            IAUX_EXPECT_TRUE(hasIDs(objects, {3}));
        }
    }
}

IAUX_TEST(QuadtreeTests, LooseInnerNodeQueries)
{
    // root (-100, -100, 200, 200); children are 100x100 (half 50), grandchildren 50x50 (half 25)
    iQuadtreed tree(iaRectangled(-100, -100, 200, 200), 1);

    auto tiny1 = std::make_shared<iQuadtreed::Object>(iaCircled(-90, -90, 1), 1);
    auto tiny2 = std::make_shared<iQuadtreed::Object>(iaCircled(-85, -90, 1), 2);
    // lives at root (radius 60 > child half width 50)
    auto atRoot = std::make_shared<iQuadtreed::Object>(iaCircled(0, 0, 60), 3);
    // lives at depth-1 inner node (-100, -100, 100, 100) (radius 30 <= 50, > grandchild half width 25)
    auto atInner = std::make_shared<iQuadtreed::Object>(iaCircled(-20, -20, 30), 4);

    tree.insert(tiny1);
    tree.insert(tiny2);
    tree.insert(atRoot);
    tree.insert(atInner);

    IAUX_EXPECT_TRUE(atRoot->_parent.lock() == tree.getRoot());
    IAUX_EXPECT_EQUAL(atInner->_parent.lock()->_box.getWidth(), 100.0);
    IAUX_EXPECT_FALSE(isLeaf(atInner->_parent.lock()));

    iQuadtreed::Objects objects;
    tree.query(iaRectangled(-25, -25, 20, 20), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {3, 4}));

    objects.clear();
    tree.query(iaCircled(-15, -15, 10), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {3, 4}));
}

IAUX_TEST(QuadtreeTests, LooseRadiusUpdateMovesLevels)
{
    iQuadtreed tree(iaRectangled(0, 0, 200, 200), 1);

    // split down to depth 2 (50x50) in child 0
    auto anchor1 = std::make_shared<iQuadtreed::Object>(iaCircled(10, 10, 1), 1);
    auto anchor2 = std::make_shared<iQuadtreed::Object>(iaCircled(60, 10, 1), 2);
    auto mover = std::make_shared<iQuadtreed::Object>(iaCircled(30, 30, 15), 3);

    tree.insert(anchor1);
    tree.insert(anchor2);
    tree.insert(mover);

    // starts in grandchild (50x50)
    IAUX_EXPECT_EQUAL(mover->_parent.lock()->_box.getWidth(), 50.0);

    // grow to radius 30 -> moves up to depth-1 child (100x100)
    tree.update(mover, iaCircled(30, 30, 30));
    IAUX_EXPECT_EQUAL(mover->_parent.lock()->_box.getWidth(), 100.0);

    iQuadtreed::Objects objects;
    tree.query(iaCircled(55, 30, 1), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {3}));

    // grow to radius 80 -> moves up to root (200x200)
    tree.update(mover, iaCircled(30, 30, 80));
    IAUX_EXPECT_TRUE(mover->_parent.lock() == tree.getRoot());

    objects.clear();
    tree.query(iaCircled(105, 30, 1), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {3}));

    // shrink back to radius 30 -> descends to depth-1 child (100x100)
    tree.update(mover, iaCircled(30, 30, 30));
    IAUX_EXPECT_EQUAL(mover->_parent.lock()->_box.getWidth(), 100.0);

    // shrink back to radius 15 -> descends to grandchild (50x50)
    tree.update(mover, iaCircled(30, 30, 15));
    IAUX_EXPECT_EQUAL(mover->_parent.lock()->_box.getWidth(), 50.0);

    objects.clear();
    tree.query(iaCircled(30, 30, 1), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {3}));
}

IAUX_TEST(QuadtreeTests, LooseInnerNodeRemoveReinsertAndMerge)
{
    iQuadtreed tree(iaRectangled(0, 0, 200, 200), 1);

    auto small1 = std::make_shared<iQuadtreed::Object>(iaCircled(20, 20, 5), 1);
    auto small2 = std::make_shared<iQuadtreed::Object>(iaCircled(180, 180, 5), 2);
    auto big = std::make_shared<iQuadtreed::Object>(iaCircled(100, 100, 80), 3);

    tree.insert(small1);
    tree.insert(small2);
    tree.insert(big);

    IAUX_EXPECT_FALSE(isLeaf(tree.getRoot()));
    IAUX_EXPECT_TRUE(big->_parent.lock() == tree.getRoot());

    // remove and re-insert the inner-node object
    tree.remove(big);
    IAUX_EXPECT_TRUE(big->_parent.expired());
    IAUX_EXPECT_FALSE(isLeaf(tree.getRoot()));

    iQuadtreed::Objects objects;
    tree.query(iaCircled(100, 100, 10), objects);
    IAUX_EXPECT_TRUE(objects.empty());

    tree.insert(big);
    IAUX_EXPECT_TRUE(big->_parent.lock() == tree.getRoot());
    objects.clear();
    tree.query(iaCircled(100, 100, 10), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {3}));

    // removing all child objects merges children while keeping the inner-node object at root
    tree.remove(small1);
    tree.remove(small2);
    IAUX_EXPECT_TRUE(isLeaf(tree.getRoot()));
    IAUX_EXPECT_EQUAL(tree.getRoot()->_objects.size(), 1);

    objects.clear();
    tree.query(iaCircled(100, 100, 10), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {3}));

    tree.remove(big);
    IAUX_EXPECT_TRUE(tree.getRoot()->_objects.empty());
}

IAUX_TEST(QuadtreeTests, LooseBeyondRootBoundsAndNonDescendableSplit)
{
    iQuadtreed tree(iaRectangled(0, 0, 200, 200), 2);

    // center inside root, but circle extends far beyond root's loose box (-100, -100, 400, 400)
    auto giant = std::make_shared<iQuadtreed::Object>(iaCircled(100, 100, 500), 1);
    tree.insert(giant);
    IAUX_EXPECT_TRUE(giant->_parent.lock() == tree.getRoot());

    // queries completely outside root's loose bounds still find the giant object
    iQuadtreed::Objects objects;
    tree.query(iaCircled(550, 100, 10), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {1}));

    objects.clear();
    tree.query(iaRectangled(540, 90, 20, 20), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {1}));

    // inserting more non-descendable objects than splitThreshold does not split into empty children
    auto big2 = std::make_shared<iQuadtreed::Object>(iaCircled(50, 50, 80), 2);
    auto big3 = std::make_shared<iQuadtreed::Object>(iaCircled(150, 150, 80), 3);
    auto big4 = std::make_shared<iQuadtreed::Object>(iaCircled(100, 50, 80), 4);
    tree.insert(big2);
    tree.insert(big3);
    tree.insert(big4);

    IAUX_EXPECT_TRUE(isLeaf(tree.getRoot()));
    IAUX_EXPECT_EQUAL(tree.getRoot()->_objects.size(), 4);

    objects.clear();
    tree.query(iaRectangled(0, 0, 200, 200), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {1, 2, 3, 4}));

    // non-square area uses min(width, height) / 2 for child fit
    iQuadtreed wideTree(iaRectangled(0, 0, 200, 100), 1);
    auto small1 = std::make_shared<iQuadtreed::Object>(iaCircled(10, 10, 5), 1);
    auto small2 = std::make_shared<iQuadtreed::Object>(iaCircled(190, 90, 5), 2);
    // child is 100x50 -> half width 50, half height 25; radius 30 fits width but not height, stays at root
    auto tall = std::make_shared<iQuadtreed::Object>(iaCircled(50, 45, 30), 3);
    wideTree.insert(small1);
    wideTree.insert(small2);
    wideTree.insert(tall);

    IAUX_EXPECT_FALSE(isLeaf(wideTree.getRoot()));
    IAUX_EXPECT_TRUE(tall->_parent.lock() == wideTree.getRoot());

    objects.clear();
    wideTree.query(iaCircled(50, 70, 1), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {3}));
}
