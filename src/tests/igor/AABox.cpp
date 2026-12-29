#include <iaux/test/iaTest.h>

#include <igor/data/iAABox.h>
#include <igor/data/iAACube.h>

#include <sstream>
using namespace igor;

IAUX_TEST(AABoxTests, Constructors)
{
    iAABoxd box;
    // default constructor does nothing, members are uninitialized, so nothing to check here

    iAABoxd box2(iaVector3d(1.0, 2.0, 3.0), iaVector3d(4.0, 5.0, 6.0));
    IAUX_EXPECT_EQUAL(box2._center._x, 1.0);
    IAUX_EXPECT_EQUAL(box2._center._y, 2.0);
    IAUX_EXPECT_EQUAL(box2._center._z, 3.0);
    IAUX_EXPECT_EQUAL(box2._halfWidths._x, 4.0);
    IAUX_EXPECT_EQUAL(box2._halfWidths._y, 5.0);
    IAUX_EXPECT_EQUAL(box2._halfWidths._z, 6.0);
}

IAUX_TEST(AABoxTests, MinMax)
{
    const iAABoxd box = iAABoxd::fromMinMax(iaVector3d(-1.0, 2.0, -3.0), iaVector3d(3.0, 6.0, 5.0));
    IAUX_EXPECT_EQUAL(box._center._x, 1.0);
    IAUX_EXPECT_EQUAL(box._center._y, 4.0);
    IAUX_EXPECT_EQUAL(box._center._z, 1.0);
    IAUX_EXPECT_EQUAL(box._halfWidths._x, 2.0);
    IAUX_EXPECT_EQUAL(box._halfWidths._y, 2.0);
    IAUX_EXPECT_EQUAL(box._halfWidths._z, 4.0);

    iaVector3d min;
    iaVector3d max;
    iAABoxd copy(box);
    copy.getMinMax(min, max);
    IAUX_EXPECT_EQUAL(min._x, -1.0);
    IAUX_EXPECT_EQUAL(min._y, 2.0);
    IAUX_EXPECT_EQUAL(min._z, -3.0);
    IAUX_EXPECT_EQUAL(max._x, 3.0);
    IAUX_EXPECT_EQUAL(max._y, 6.0);
    IAUX_EXPECT_EQUAL(max._z, 5.0);

    // degenerate box: min == max
    iAABoxd flat;
    flat.setMinMax(iaVector3d(2.0, 2.0, 2.0), iaVector3d(2.0, 2.0, 2.0));
    IAUX_EXPECT_EQUAL(flat._center._x, 2.0);
    IAUX_EXPECT_EQUAL(flat._halfWidths._x, 0.0);
    IAUX_EXPECT_EQUAL(flat._halfWidths._y, 0.0);
    IAUX_EXPECT_EQUAL(flat._halfWidths._z, 0.0);

    // integer box
    const iAABoxi ibox = iAABoxi::fromMinMax(iaVector3i(0, 0, 0), iaVector3i(10, 20, 30));
    IAUX_EXPECT_EQUAL(ibox._center._x, 5);
    IAUX_EXPECT_EQUAL(ibox._center._y, 10);
    IAUX_EXPECT_EQUAL(ibox._center._z, 15);
    IAUX_EXPECT_EQUAL(ibox._halfWidths._z, 15);
}

IAUX_TEST(AABoxTests, StreamOperator)
{
    const iAABoxd box(iaVector3d(1.0, 2.0, 3.0), iaVector3d(4.0, 5.0, 6.0));
    std::wstringstream stream;
    stream << box;
    const iaString text(stream.str().c_str());
    IAUX_EXPECT_TRUE(text.find("1") != iaString::INVALID_POSITION);
    IAUX_EXPECT_TRUE(text[0] == L'{');
    IAUX_EXPECT_TRUE(text[text.getLength() - 1] == L'}');
}

IAUX_TEST(AACubeTests, ConstructorsAndGetters)
{
    iAACubed cube;
    IAUX_EXPECT_EQUAL(cube.getHalfEdge(), 0.0);
    IAUX_EXPECT_EQUAL(cube.getCenter()._x, 0.0);
    IAUX_EXPECT_EQUAL(cube.getCenter()._y, 0.0);
    IAUX_EXPECT_EQUAL(cube.getCenter()._z, 0.0);

    iAACubed cube2(iaVector3d(1.0, -2.0, 3.5), 2.5);
    IAUX_EXPECT_EQUAL(cube2.getHalfEdge(), 2.5);
    IAUX_EXPECT_EQUAL(cube2.getCenter()._x, 1.0);
    IAUX_EXPECT_EQUAL(cube2.getCenter()._y, -2.0);
    IAUX_EXPECT_EQUAL(cube2.getCenter()._z, 3.5);
    IAUX_EXPECT_EQUAL(cube2._halfEdgeLength, 2.5);

    iAACubef cubef(iaVector3f(1.0f, 2.0f, 3.0f), 0.5f);
    IAUX_EXPECT_EQUAL(cubef.getHalfEdge(), 0.5f);
}
