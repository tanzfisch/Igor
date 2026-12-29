#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <igor/data/iOctree.h>
using namespace igor;

#include <algorithm>

static const iAACubef testCube1(iaVector3f(100,100,100), 100);
static const iAACubef testCube2(iaVector3f(100,100,100), 50);
static const iaSpheref testSphere1(iaVector3f(100,100,100), 50);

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
    for (int i = 0; i < 8; ++i)
    {
        if (node->_children[i] != nullptr)
        {
            return false;
        }
    }
    return true;
}

IAUX_TEST(OctreeTests, EmptyTree)
{
    iOctreef tree(testCube1, 4);

    IAUX_EXPECT_EQUAL(tree.getVolume().getCenter(), testCube1.getCenter());
    IAUX_EXPECT_EQUAL(tree.getVolume().getHalfEdge(), testCube1.getHalfEdge());
    IAUX_EXPECT_EQUAL(tree.getSplitThreshold(), 4);
    IAUX_EXPECT_EQUAL(tree.getMaxDepth(), 16);

    IAUX_EXPECT_TRUE(isLeaf(tree.getRoot()));
    IAUX_EXPECT_TRUE(tree.getRoot()->_objects.empty());
    IAUX_EXPECT_TRUE(tree.getRoot()->_parent.lock() == nullptr);

    // queries on an empty tree find nothing
    iOctreef::Objects objects;
    tree.query(testSphere1, objects);
    tree.query(testCube1, objects);
    IAUX_EXPECT_TRUE(objects.empty());
}

IAUX_TEST(OctreeTests, AddObjectsAndClear)
{
    iOctreef tree(testCube1, 3);

    auto object1 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(30,30,30), 10), 1);
    auto object2 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(90,150,30), 10), 2);
    auto object3 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(110,120,30), 10), 3);
    auto object4 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(150,150,130), 10), 4);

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
    for (int i = 0; i < 8; ++i)
    {
        IAUX_EXPECT_TRUE(tree.getRoot()->_children[i] != nullptr);
        IAUX_EXPECT_TRUE(tree.getRoot()->_children[i]->_parent.lock() == tree.getRoot());
    }

    IAUX_EXPECT_EQUAL(tree.getRoot()->_objects.size(), 0);

    IAUX_EXPECT_EQUAL(tree.getRoot()->_children[0]->_objects.size(), 1);
    IAUX_EXPECT_EQUAL(tree.getRoot()->_children[2]->_objects.size(), 1);
    IAUX_EXPECT_EQUAL(tree.getRoot()->_children[3]->_objects.size(), 1);
    IAUX_EXPECT_EQUAL(tree.getRoot()->_children[7]->_objects.size(), 1);

    IAUX_EXPECT_EQUAL(std::any_cast<int>(tree.getRoot()->_children[0]->_objects[0]->_userData), 1);
    IAUX_EXPECT_EQUAL(std::any_cast<int>(tree.getRoot()->_children[2]->_objects[0]->_userData), 2);
    IAUX_EXPECT_EQUAL(std::any_cast<int>(tree.getRoot()->_children[3]->_objects[0]->_userData), 3);
    IAUX_EXPECT_EQUAL(std::any_cast<int>(tree.getRoot()->_children[7]->_objects[0]->_userData), 4);

    // children are half size cubes
    IAUX_EXPECT_EQUAL(tree.getRoot()->_children[0]->_cube.getHalfEdge(), 50.0f);
    IAUX_EXPECT_EQUAL(tree.getRoot()->_children[0]->_cube.getCenter(), iaVector3f(50, 50, 50));
    IAUX_EXPECT_EQUAL(tree.getRoot()->_children[7]->_cube.getCenter(), iaVector3f(150, 150, 150));

    tree.clear();

    IAUX_EXPECT_EQUAL(object1.use_count(), 1);
    IAUX_EXPECT_EQUAL(object2.use_count(), 1);
    IAUX_EXPECT_EQUAL(object3.use_count(), 1);
    IAUX_EXPECT_EQUAL(object4.use_count(), 1);

    IAUX_EXPECT_TRUE(isLeaf(tree.getRoot()));
    IAUX_EXPECT_TRUE(tree.getRoot()->_objects.empty());
    IAUX_EXPECT_EQUAL(tree.getVolume().getCenter(), testCube1.getCenter());
}

IAUX_TEST(OctreeTests, AddObjectsAndRemove)
{
    iOctreef tree(testCube1, 3);

    auto object1 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(30,30,30), 10), 1);
    auto object2 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(100,150,100), 10), 2);
    auto object3 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(100,100,150), 10), 3);
    auto object4 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(10,10,100), 10), 4);

    tree.insert(object1);
    tree.insert(object2);
    tree.insert(object3);
    tree.insert(object4);

    tree.remove(object3);

    IAUX_EXPECT_EQUAL(object3.use_count(), 1);

    iOctreef::Objects objects;
    tree.query(testCube1, objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {1, 2, 4}));

    // removed object no longer references a node
    IAUX_EXPECT_TRUE(object3->_parent.expired());

    // and can be inserted again
    tree.insert(object3);
    IAUX_EXPECT_FALSE(object3->_parent.expired());
    objects.clear();
    tree.query(testCube1, objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {1, 2, 3, 4}));

    // remove and re-insert repeatedly
    for (int i = 0; i < 3; ++i)
    {
        tree.remove(object3);
        IAUX_EXPECT_TRUE(object3->_parent.expired());
        tree.insert(object3);
    }
    objects.clear();
    tree.query(testCube1, objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {1, 2, 3, 4}));
}

IAUX_TEST(OctreeTests, RemoveMergesEmptyNodes)
{
    iOctreef tree(testCube1, 3);

    auto object1 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(30,30,30), 10), 1);
    auto object2 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(90,150,30), 10), 2);
    auto object3 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(110,120,30), 10), 3);
    auto object4 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(150,150,130), 10), 4);

    tree.insert(object1);
    tree.insert(object2);
    tree.insert(object3);
    tree.insert(object4);
    IAUX_EXPECT_FALSE(isLeaf(tree.getRoot()));

    tree.remove(object1);
    tree.remove(object2);
    tree.remove(object3);
    IAUX_EXPECT_FALSE(isLeaf(tree.getRoot()));

    // removing the last object merges the children back into the root
    tree.remove(object4);
    IAUX_EXPECT_TRUE(isLeaf(tree.getRoot()));
    IAUX_EXPECT_TRUE(tree.getRoot()->_objects.empty());
}

IAUX_TEST(OctreeTests, InsertOutOfBoundsAndDuplicates)
{
    iOctreef tree(testCube1, 3);

    auto inside = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(30,30,30), 10), 1);
    auto outside = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(300,30,30), 10), 2);

    tree.insert(inside);
    tree.insert(outside);

    IAUX_EXPECT_EQUAL(inside.use_count(), 2);
    IAUX_EXPECT_EQUAL(outside.use_count(), 1);
    IAUX_EXPECT_TRUE(outside->_parent.lock() == nullptr);

    // inserting an object that is already in the tree does nothing
    tree.insert(inside);
    IAUX_EXPECT_EQUAL(inside.use_count(), 2);
    IAUX_EXPECT_EQUAL(tree.getRoot()->_objects.size(), 1);
}

IAUX_TEST(OctreeTests, AddObjectsAndQueryCube)
{
    iOctreef tree(testCube1, 3);

    auto object1 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(30,30,30), 10), 1);
    auto object2 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(110,90,120), 10), 2);
    auto object3 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(160,180,150), 10), 3);
    auto object4 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(10,10,100), 10), 4);

    tree.insert(object1);
    tree.insert(object2);
    tree.insert(object3);
    tree.insert(object4);

    iOctreef::Objects objects;
    tree.query(testCube2, objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {2}));

    // the whole volume contains every object
    objects.clear();
    tree.query(testCube1, objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {1, 2, 3, 4}));

    // a query outside the tree finds nothing
    objects.clear();
    tree.query(iAACubef(iaVector3f(500, 500, 500), 10), objects);
    IAUX_EXPECT_TRUE(objects.empty());
}

IAUX_TEST(OctreeTests, AddObjectsAndQuerySphere)
{
    iOctreef tree(testCube1, 3);

    auto object1 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(30,30,30), 10), 1);
    auto object2 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(110,90,120), 10), 2);
    auto object3 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(160,180,150), 10), 3);
    auto object4 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(10,10,100), 10), 4);

    tree.insert(object1);
    tree.insert(object2);
    tree.insert(object3);
    tree.insert(object4);

    iOctreef::Objects objects;
    tree.query(testSphere1, objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {2}));

    objects.clear();
    tree.query(iaSpheref(iaVector3f(100, 100, 100), 200), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {1, 2, 3, 4}));

    objects.clear();
    tree.query(iaSpheref(iaVector3f(160, 180, 150), 1), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {3}));
}

IAUX_TEST(OctreeTests, QueryFrustum)
{
    iOctreed tree(iAACubed(iaVector3d(0, 0, -50), 100), 3);

    auto inside = std::make_shared<iOctreed::Object>(iaSphered(iaVector3d(0, 0, -50), 1), 1);
    auto behindCamera = std::make_shared<iOctreed::Object>(iaSphered(iaVector3d(0, 0, 20), 1), 2);
    auto farAway = std::make_shared<iOctreed::Object>(iaSphered(iaVector3d(90, 90, 40), 1), 3);

    tree.insert(inside);
    tree.insert(behindCamera);
    tree.insert(farAway);

    iaMatrixd matrix;
    matrix.perspective(90, 1, 10, 100);
    iFrustumd frustum(matrix);

    iOctreed::Objects objects;
    tree.query(frustum, objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {1}));
}

IAUX_TEST(OctreeTests, QueryFrustumFloat)
{
    iOctreef tree(iAACubef(iaVector3f(0, 0, -50), 100), 3);

    auto inside = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(0, 0, -50), 1), 1);
    auto behindCamera = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(0, 0, 20), 1), 2);
    auto farAway = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(90, 90, 40), 1), 3);

    tree.insert(inside);
    tree.insert(behindCamera);
    tree.insert(farAway);

    iaMatrixf matrix;
    matrix.perspective(90, 1, 10, 100);
    iFrustumf frustum(matrix);

    iOctreef::Objects objects;
    tree.query(frustum, objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {1}));
}

IAUX_TEST(OctreeTests, MoveObjects)
{
    iOctreef tree(testCube1, 3);

    auto object1 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(30,30,30), 10), 1);
    auto object2 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(110,90,120), 10), 2);
    auto object3 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(160,180,150), 10), 3);
    auto object4 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(10,10,100), 10), 4);

    tree.insert(object1);
    tree.insert(object2);
    tree.insert(object3);
    tree.insert(object4);

    iOctreef::Objects objects;
    tree.query(testSphere1, objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {2}));

    tree.update(object2, iaVector3f(10,20,10));
    tree.update(object3, iaVector3f(100,100,100));

    objects.clear();
    tree.query(testSphere1, objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {3}));

    IAUX_EXPECT_EQUAL(object2->_sphere._center, iaVector3f(10, 20, 10));
    IAUX_EXPECT_EQUAL(object3->_sphere._center, iaVector3f(100, 100, 100));

    // moved object is found at its new position, and no object got lost or duplicated
    objects.clear();
    tree.query(iaSpheref(iaVector3f(10, 20, 10), 1), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {2}));

    objects.clear();
    tree.query(testCube1, objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {1, 2, 3, 4}));

    // update with sphere changes the radius as well
    tree.update(object4, iaSpheref(iaVector3f(15, 15, 100), 12));
    IAUX_EXPECT_EQUAL(object4->_sphere._radius, 12.0f);
    IAUX_EXPECT_EQUAL(object4->_sphere._center, iaVector3f(15, 15, 100));

    // growing object1 at (30, 30, 30) to radius 80 promotes it so a sphere query at
    // (100, 100, 100) radius 50 finds it (distance ~121.24 <= 80 + 50)
    tree.update(object1, iaSpheref(iaVector3f(30, 30, 30), 80));
    IAUX_EXPECT_TRUE(object1->_parent.lock() == tree.getRoot());
    objects.clear();
    tree.query(testSphere1, objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {1, 3}));
}

IAUX_TEST(OctreeTests, InsertAfterSplitUsesZ)
{
    iOctreef tree(testCube1, 3);

    // these four cause the root to split
    auto object1 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(30,30,170), 1), 1);
    auto object2 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(170,170,30), 1), 2);
    auto object3 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(20,20,20), 1), 3);
    auto object4 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(180,20,180), 1), 4);
    tree.insert(object1);
    tree.insert(object2);
    tree.insert(object3);
    tree.insert(object4);
    IAUX_EXPECT_FALSE(isLeaf(tree.getRoot()));
    IAUX_EXPECT_EQUAL(object1->_parent.lock()->_cube.getCenter(), iaVector3f(50, 50, 150));

    // inserting after the split classifies along Z properly
    auto object5 = std::make_shared<iOctreef::Object>(iaSpheref(iaVector3f(30,30,170), 1), 5);
    tree.insert(object5);
    IAUX_EXPECT_EQUAL(object5->_parent.lock()->_cube.getCenter(), iaVector3f(50, 50, 150));

    iOctreef::Objects objects;
    tree.query(iaSpheref(iaVector3f(30, 30, 170), 5), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {1, 5}));
}

IAUX_TEST(OctreeTests, LooseStraddlingRootCenter)
{
    iOctreed tree(iAACubed(iaVector3d(100, 100, 100), 100), 1);

    // two small objects force the root to split
    auto small1 = std::make_shared<iOctreed::Object>(iaSphered(iaVector3d(10, 10, 10), 1), 1);
    auto small2 = std::make_shared<iOctreed::Object>(iaSphered(iaVector3d(190, 190, 190), 1), 2);
    auto big = std::make_shared<iOctreed::Object>(iaSphered(iaVector3d(100, 100, 100), 80), 3);

    tree.insert(small1);
    tree.insert(small2);
    tree.insert(big);

    IAUX_EXPECT_FALSE(isLeaf(tree.getRoot()));
    IAUX_EXPECT_TRUE(big->_parent.lock() == tree.getRoot());

    // query in every octant finds the large straddling object
    const double offsets[2] = {-40.0, 40.0};
    for (int ix = 0; ix < 2; ++ix)
    {
        for (int iy = 0; iy < 2; ++iy)
        {
            for (int iz = 0; iz < 2; ++iz)
            {
                const iaVector3d qPos(100.0 + offsets[ix], 100.0 + offsets[iy], 100.0 + offsets[iz]);
                iOctreed::Objects objects;
                tree.query(iaSphered(qPos, 1.0), objects);
                IAUX_EXPECT_TRUE(hasIDs(objects, {3}));

                objects.clear();
                tree.query(iAACubed(qPos, 1.0), objects);
                IAUX_EXPECT_TRUE(hasIDs(objects, {3}));
            }
        }
    }
}

IAUX_TEST(OctreeTests, LooseInnerNodeQueries)
{
    // root spans [-100, 100] x [-100, 100] x [-150, 50], half edge 100
    iOctreed tree(iAACubed(iaVector3d(0, 0, -50), 100), 1);

    // two tiny objects in the same depth-1 child (-50, -50, -100, half edge 50) force a 2-level split
    auto tiny1 = std::make_shared<iOctreed::Object>(iaSphered(iaVector3d(-90, -90, -140), 1), 1);
    auto tiny2 = std::make_shared<iOctreed::Object>(iaSphered(iaVector3d(-85, -90, -140), 1), 2);
    // lives at root (radius 60 > child half edge 50)
    auto atRoot = std::make_shared<iOctreed::Object>(iaSphered(iaVector3d(0, 0, -50), 60), 3);
    // lives at depth-1 inner node (radius 30 <= 50, > grandchild half edge 25)
    auto atInner = std::make_shared<iOctreed::Object>(iaSphered(iaVector3d(-20, -20, -70), 30), 4);

    tree.insert(tiny1);
    tree.insert(tiny2);
    tree.insert(atRoot);
    tree.insert(atInner);

    IAUX_EXPECT_TRUE(atRoot->_parent.lock() == tree.getRoot());
    IAUX_EXPECT_EQUAL(atInner->_parent.lock()->_cube.getHalfEdge(), 50.0);
    IAUX_EXPECT_FALSE(isLeaf(atInner->_parent.lock()));

    // cube query finds both inner-node objects
    iOctreed::Objects objects;
    tree.query(iAACubed(iaVector3d(-15, -15, -60), 10), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {3, 4}));

    // sphere query finds both inner-node objects
    objects.clear();
    tree.query(iaSphered(iaVector3d(-15, -15, -60), 10), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {3, 4}));

    // frustum query finds both inner-node objects (tiny1/tiny2 at z=-140 are past far plane 100)
    iaMatrixd matrix;
    matrix.perspective(90, 1, 10, 100);
    iFrustumd frustum(matrix);

    objects.clear();
    tree.query(frustum, objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {3, 4}));
}

IAUX_TEST(OctreeTests, LooseRadiusUpdateMovesLevels)
{
    iOctreed tree(iAACubed(iaVector3d(100, 100, 100), 100), 1);

    // split down to depth 2 (half edge 25) in child 0
    auto anchor1 = std::make_shared<iOctreed::Object>(iaSphered(iaVector3d(10, 10, 10), 1), 1);
    auto anchor2 = std::make_shared<iOctreed::Object>(iaSphered(iaVector3d(60, 10, 10), 1), 2);
    auto mover = std::make_shared<iOctreed::Object>(iaSphered(iaVector3d(30, 30, 30), 15), 3);

    tree.insert(anchor1);
    tree.insert(anchor2);
    tree.insert(mover);

    // starts in grandchild (half edge 25)
    IAUX_EXPECT_EQUAL(mover->_parent.lock()->_cube.getHalfEdge(), 25.0);

    // grow to radius 30 -> moves up to depth-1 child (half edge 50)
    tree.update(mover, iaSphered(iaVector3d(30, 30, 30), 30));
    IAUX_EXPECT_EQUAL(mover->_parent.lock()->_cube.getHalfEdge(), 50.0);

    iOctreed::Objects objects;
    tree.query(iaSphered(iaVector3d(55, 30, 30), 1), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {3}));

    // grow to radius 80 -> moves up to root (half edge 100)
    tree.update(mover, iaSphered(iaVector3d(30, 30, 30), 80));
    IAUX_EXPECT_TRUE(mover->_parent.lock() == tree.getRoot());

    objects.clear();
    tree.query(iaSphered(iaVector3d(105, 30, 30), 1), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {3}));

    // shrink back to radius 30 -> descends to depth-1 child (half edge 50)
    tree.update(mover, iaSphered(iaVector3d(30, 30, 30), 30));
    IAUX_EXPECT_EQUAL(mover->_parent.lock()->_cube.getHalfEdge(), 50.0);

    // shrink back to radius 15 -> descends to grandchild (half edge 25)
    tree.update(mover, iaSphered(iaVector3d(30, 30, 30), 15));
    IAUX_EXPECT_EQUAL(mover->_parent.lock()->_cube.getHalfEdge(), 25.0);

    objects.clear();
    tree.query(iaSphered(iaVector3d(30, 30, 30), 1), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {3}));
}

IAUX_TEST(OctreeTests, LooseInnerNodeRemoveReinsertAndMerge)
{
    iOctreed tree(iAACubed(iaVector3d(100, 100, 100), 100), 1);

    auto small1 = std::make_shared<iOctreed::Object>(iaSphered(iaVector3d(20, 20, 20), 5), 1);
    auto small2 = std::make_shared<iOctreed::Object>(iaSphered(iaVector3d(180, 180, 180), 5), 2);
    auto big = std::make_shared<iOctreed::Object>(iaSphered(iaVector3d(100, 100, 100), 80), 3);

    tree.insert(small1);
    tree.insert(small2);
    tree.insert(big);

    IAUX_EXPECT_FALSE(isLeaf(tree.getRoot()));
    IAUX_EXPECT_TRUE(big->_parent.lock() == tree.getRoot());

    // remove and re-insert the inner-node object
    tree.remove(big);
    IAUX_EXPECT_TRUE(big->_parent.expired());
    IAUX_EXPECT_FALSE(isLeaf(tree.getRoot()));

    iOctreed::Objects objects;
    tree.query(iaSphered(iaVector3d(100, 100, 100), 10), objects);
    IAUX_EXPECT_TRUE(objects.empty());

    tree.insert(big);
    IAUX_EXPECT_TRUE(big->_parent.lock() == tree.getRoot());
    objects.clear();
    tree.query(iaSphered(iaVector3d(100, 100, 100), 10), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {3}));

    // removing all child objects merges children while keeping the inner-node object at root
    tree.remove(small1);
    tree.remove(small2);
    IAUX_EXPECT_TRUE(isLeaf(tree.getRoot()));
    IAUX_EXPECT_EQUAL(tree.getRoot()->_objects.size(), 1);

    objects.clear();
    tree.query(iaSphered(iaVector3d(100, 100, 100), 10), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {3}));

    tree.remove(big);
    IAUX_EXPECT_TRUE(tree.getRoot()->_objects.empty());
}

IAUX_TEST(OctreeTests, LooseBeyondRootBoundsAndNonDescendableSplit)
{
    iOctreed tree(iAACubed(iaVector3d(100, 100, 100), 100), 2);

    // center inside root, but sphere extends far beyond root's loose cube [-100, 300]^3
    auto giant = std::make_shared<iOctreed::Object>(iaSphered(iaVector3d(100, 100, 100), 500), 1);
    tree.insert(giant);
    IAUX_EXPECT_TRUE(giant->_parent.lock() == tree.getRoot());

    // queries completely outside root's loose bounds still find the giant object
    iOctreed::Objects objects;
    tree.query(iaSphered(iaVector3d(550, 100, 100), 10), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {1}));

    objects.clear();
    tree.query(iAACubed(iaVector3d(550, 100, 100), 10), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {1}));

    // inserting more non-descendable objects than splitThreshold does not split into empty children
    auto big2 = std::make_shared<iOctreed::Object>(iaSphered(iaVector3d(50, 50, 50), 80), 2);
    auto big3 = std::make_shared<iOctreed::Object>(iaSphered(iaVector3d(150, 150, 150), 80), 3);
    auto big4 = std::make_shared<iOctreed::Object>(iaSphered(iaVector3d(100, 50, 150), 80), 4);
    tree.insert(big2);
    tree.insert(big3);
    tree.insert(big4);

    IAUX_EXPECT_TRUE(isLeaf(tree.getRoot()));
    IAUX_EXPECT_EQUAL(tree.getRoot()->_objects.size(), 4);

    objects.clear();
    tree.query(iAACubed(iaVector3d(100, 100, 100), 100), objects);
    IAUX_EXPECT_TRUE(hasIDs(objects, {1, 2, 3, 4}));
}
