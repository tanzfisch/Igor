#include <iaux/test/iaTest.h>

#include <igor/data/iSkeleton.h>
#include <igor/data/iBone.h>
#include <igor/data/iJoint.h>

using namespace igor;

IAUX_TEST(SkeletonTests, Empty)
{
    iSkeleton skeleton;
    IAUX_EXPECT_TRUE(skeleton.getRootJoint() == nullptr);
    IAUX_EXPECT_TRUE(skeleton.getLastBone() == nullptr);

    skeleton.clear();
    IAUX_EXPECT_TRUE(skeleton.getRootJoint() == nullptr);
}

IAUX_TEST(SkeletonTests, Chain)
{
    iSkeleton skeleton;

    iaMatrixf identity;
    skeleton.addBone(identity, 2.0);

    iJoint *root = skeleton.getRootJoint();
    IAUX_EXPECT_TRUE(root != nullptr);
    iBone *first = skeleton.getLastBone();
    IAUX_EXPECT_TRUE(first != nullptr);
    IAUX_EXPECT_EQUAL(first->getLenght(), 2.0);
    IAUX_EXPECT_EQUAL(root->getChildren().size(), 1);
    IAUX_EXPECT_TRUE(root->getChildren()[0] == first);
    IAUX_EXPECT_TRUE(first->getBottomJoint() == root);

    // second bone continues the chain from the top of the first bone
    iaMatrixf offset;
    offset.translate(1.0f, 0.0f, 0.0f);
    skeleton.addBone(offset, 3.0);
    iBone *second = skeleton.getLastBone();
    IAUX_EXPECT_TRUE(second != first);
    IAUX_EXPECT_EQUAL(second->getLenght(), 3.0);

    iaMatrixf stored;
    second->getMatrix(stored);
    IAUX_EXPECT_EQUAL(stored._pos._x, 1.0f);

    iJoint *top = first->getTopJoint();
    IAUX_EXPECT_TRUE(top != nullptr);
    if (top != nullptr)
    {
        IAUX_EXPECT_TRUE(top->getBaseBone() == first);
        IAUX_EXPECT_EQUAL(top->getChildren().size(), 1);
        IAUX_EXPECT_TRUE(top->getChildren()[0] == second);
        IAUX_EXPECT_TRUE(second->getBottomJoint() == top);
    }

    skeleton.clear();
    IAUX_EXPECT_TRUE(skeleton.getRootJoint() == nullptr);
    IAUX_EXPECT_TRUE(skeleton.getLastBone() == nullptr);
}

IAUX_TEST(SkeletonTests, PushPopBranch)
{
    iSkeleton skeleton;
    iaMatrixf identity;

    skeleton.addBone(identity, 1.0);
    iBone *first = skeleton.getLastBone();

    skeleton.push();
    skeleton.addBone(identity, 2.0);
    iBone *branchA = skeleton.getLastBone();
    skeleton.pop();
    IAUX_EXPECT_TRUE(skeleton.getLastBone() == first);

    skeleton.push();
    skeleton.addBone(identity, 3.0);
    iBone *branchB = skeleton.getLastBone();
    skeleton.pop();

    IAUX_EXPECT_TRUE(branchA != branchB);
    iJoint *top = first->getTopJoint();
    IAUX_EXPECT_TRUE(top != nullptr);
    if (top != nullptr)
    {
        IAUX_EXPECT_EQUAL(top->getChildren().size(), 2);
    }

    skeleton.clear();

    // Note: pop() on an empty stack calls _boneStack.back() (iSkeleton.cpp), which is
    // undefined behaviour. Not tested.
    // Note: push() before any bone was added triggers con_assert. Not tested.
}

IAUX_TEST(SkeletonTests, BoneAndJointData)
{
    iSkeleton skeleton;
    iaMatrixf identity;
    skeleton.addBone(identity, 1.0);
    skeleton.addBone(identity, 1.0);

    iBone *bone = skeleton.getLastBone();
    bone->setLenght(5.5);
    IAUX_EXPECT_EQUAL(bone->getLenght(), 5.5);

    iaMatrixf matrix;
    matrix.translate(2.0f, 3.0f, 4.0f);
    bone->setMatrix(matrix);
    iaMatrixf stored;
    bone->getMatrix(stored);
    IAUX_EXPECT_EQUAL(stored._pos._y, 3.0f);
    IAUX_EXPECT_EQUAL(stored._pos._z, 4.0f);

    bone->setCustomData(int32(42));
    IAUX_EXPECT_TRUE(bone->getCustomData().has_value());
    IAUX_EXPECT_EQUAL(std::any_cast<int32>(bone->getCustomData()), 42);

    iJoint *root = skeleton.getRootJoint();
    root->setCustomData(iaString("root"));
    IAUX_EXPECT_EQUAL(std::any_cast<iaString>(root->getCustomData()), "root");

    // removing and re-adding a child bone
    iBone *child = root->getChildren()[0];
    root->removeChildBone(child);
    IAUX_EXPECT_TRUE(root->getChildren().empty());
    IAUX_EXPECT_TRUE(child->getBottomJoint() == nullptr);
    root->addChildBone(child);
    IAUX_EXPECT_EQUAL(root->getChildren().size(), 1);
    IAUX_EXPECT_TRUE(child->getBottomJoint() == root);

    skeleton.clear();

    // Note: setLenght() with a negative length triggers con_assert (iBone.cpp). Not tested.
}
