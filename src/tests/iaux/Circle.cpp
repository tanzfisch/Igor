#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/data/iaCircle.h>
using namespace iaux;

#include <sstream>

IAUX_TEST(CircleTests, Constructor1)
{
    iaCircled circle;

    IAUX_EXPECT_EQUAL(circle._center._x, 0.0);
    IAUX_EXPECT_EQUAL(circle._center._y, 0.0);
    IAUX_EXPECT_EQUAL(circle._radius, 1.0);
}

IAUX_TEST(CircleTests, Constructor2)
{
    iaCircled circle(1.0, 2.0, 3.0);

    IAUX_EXPECT_EQUAL(circle._center._x, 1.0);
    IAUX_EXPECT_EQUAL(circle._center._y, 2.0);
    IAUX_EXPECT_EQUAL(circle._radius, 3.0);

    iaCircled defaultRadius(4.0, 5.0);
    IAUX_EXPECT_EQUAL(defaultRadius._center._x, 4.0);
    IAUX_EXPECT_EQUAL(defaultRadius._center._y, 5.0);
    IAUX_EXPECT_EQUAL(defaultRadius._radius, 1.0);
}

IAUX_TEST(CircleTests, Constructor3)
{
    iaCircled circle(iaVector2d(1.0, 2.0), 3.0);

    IAUX_EXPECT_EQUAL(circle._center._x, 1.0);
    IAUX_EXPECT_EQUAL(circle._center._y, 2.0);
    IAUX_EXPECT_EQUAL(circle._radius, 3.0);

    iaCircled defaultRadius(iaVector2d(-3.0, 7.0));
    IAUX_EXPECT_EQUAL(defaultRadius._center._x, -3.0);
    IAUX_EXPECT_EQUAL(defaultRadius._center._y, 7.0);
    IAUX_EXPECT_EQUAL(defaultRadius._radius, 1.0);
}

IAUX_TEST(CircleTests, CopyConstructor)
{
    iaCircled circle1(iaVector2d(1.0, 2.0), 3.0);
    iaCircled circle2(circle1);

    IAUX_EXPECT_EQUAL(circle2._center._x, 1.0);
    IAUX_EXPECT_EQUAL(circle2._center._y, 2.0);
    IAUX_EXPECT_EQUAL(circle2._radius, 3.0);
}

IAUX_TEST(CircleTests, Getters)
{
    iaCircled circle(iaVector2d(1.0, 2.0), 3.0);

    IAUX_EXPECT_EQUAL(circle.getX(), 1.0);
    IAUX_EXPECT_EQUAL(circle.getY(), 2.0);
    IAUX_EXPECT_EQUAL(circle.getRadius(), 3.0);
    IAUX_EXPECT_EQUAL(circle.getCenter(), iaVector2d(1.0, 2.0));
}

IAUX_TEST(CircleTests, Setters)
{
    iaCircled circle;

    circle.setX(1.0);
    circle.setY(2.0);
    circle.setRadius(3.0);

    IAUX_EXPECT_EQUAL(circle._center._x, 1.0);
    IAUX_EXPECT_EQUAL(circle._center._y, 2.0);
    IAUX_EXPECT_EQUAL(circle._radius, 3.0);

    circle.setCenter(iaVector2d(5.0, 6.0));

    IAUX_EXPECT_EQUAL(circle._center._x, 5.0);
    IAUX_EXPECT_EQUAL(circle._center._y, 6.0);

    circle.set(8.0, 9.0, 10.0);

    IAUX_EXPECT_EQUAL(circle._center._x, 8.0);
    IAUX_EXPECT_EQUAL(circle._center._y, 9.0);
    IAUX_EXPECT_EQUAL(circle._radius, 10.0);

    circle.set(iaVector2d(18.0, 19.0), 110.0);

    IAUX_EXPECT_EQUAL(circle._center._x, 18.0);
    IAUX_EXPECT_EQUAL(circle._center._y, 19.0);
    IAUX_EXPECT_EQUAL(circle._radius, 110.0);
}

IAUX_TEST(CircleTests, AssignmentOperator)
{
    iaCircled circle1(iaVector2d(1.0, 2.0), 3.0);
    iaCircled circle2;
    circle2 = circle1;

    IAUX_EXPECT_EQUAL(circle2._center._x, 1.0);
    IAUX_EXPECT_EQUAL(circle2._center._y, 2.0);
    IAUX_EXPECT_EQUAL(circle2._radius, 3.0);

    // self-assignment
    circle2 = circle2;
    IAUX_EXPECT_EQUAL(circle2._center._x, 1.0);
    IAUX_EXPECT_EQUAL(circle2._center._y, 2.0);
    IAUX_EXPECT_EQUAL(circle2._radius, 3.0);
}

IAUX_TEST(CircleTests, EqualityAndInequality)
{
    iaCircled c1(1.0, 2.0, 3.0);
    iaCircled c2(1.0, 2.0, 3.0);
    iaCircled diffX(9.0, 2.0, 3.0);
    iaCircled diffY(1.0, 9.0, 3.0);
    iaCircled diffR(1.0, 2.0, 9.0);

    IAUX_EXPECT_TRUE(c1 == c2);
    IAUX_EXPECT_FALSE(c1 != c2);

    IAUX_EXPECT_FALSE(c1 == diffX);
    IAUX_EXPECT_TRUE(c1 != diffX);

    IAUX_EXPECT_FALSE(c1 == diffY);
    IAUX_EXPECT_TRUE(c1 != diffY);

    IAUX_EXPECT_FALSE(c1 == diffR);
    IAUX_EXPECT_TRUE(c1 != diffR);
}

IAUX_TEST(CircleTests, EdgeCasesAndVariants)
{
    iaCirclef cf(-5.5f, -2.25f, 0.0f);
    IAUX_EXPECT_EQUAL(cf.getX(), -5.5f);
    IAUX_EXPECT_EQUAL(cf.getY(), -2.25f);
    IAUX_EXPECT_EQUAL(cf.getRadius(), 0.0f);

    iaCirclei ci(-10, 20, 0);
    IAUX_EXPECT_EQUAL(ci.getX(), -10);
    IAUX_EXPECT_EQUAL(ci.getY(), 20);
    IAUX_EXPECT_EQUAL(ci.getRadius(), 0);

    std::wstringstream ss;
    ss << iaCircled(1.0, 2.0, 3.0);
    IAUX_EXPECT_FALSE(ss.str().empty());
}
