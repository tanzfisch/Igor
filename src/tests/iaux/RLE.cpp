#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/data/iaRLE.h>
using namespace iaux;

typedef iaRLE<uint8, uint8> iaRLE88;

IAUX_TEST(RLETests, Initial)
{
    iaRLE88 data(10);
    iaRLE88 data2;

    IAUX_EXPECT_EQUAL(data.getSize(), 10);
    IAUX_EXPECT_EQUAL(data2.getSize(), 0);
}

IAUX_TEST(RLETests, SetSize)
{
    iaRLE88 data(5);

    IAUX_EXPECT_EQUAL(data.getSize(), 5);

    data.setSize(10);

    IAUX_EXPECT_EQUAL(data.getSize(), 10);
}

IAUX_TEST(RLETests, SetValue)
{
    iaRLE88 data(5);

    data.setValue(0, 1);
    data.setValue(1, 2);
    data.setValue(2, 3);
    data.setValue(3, 4);
    data.setValue(4, 5);

    IAUX_EXPECT_EQUAL(data.getSize(), 5);
    IAUX_EXPECT_EQUAL(data.getValue(0), 1);
    IAUX_EXPECT_EQUAL(data.getValue(1), 2);
    IAUX_EXPECT_EQUAL(data.getValue(2), 3);
    IAUX_EXPECT_EQUAL(data.getValue(3), 4);
    IAUX_EXPECT_EQUAL(data.getValue(4), 5);
}

IAUX_TEST(RLETests, Clear)
{
    iaRLE88 data(5);

    data.setValue(0, 1);
    data.setValue(1, 2);
    data.setValue(2, 3);
    data.setValue(3, 4);
    data.setValue(4, 5);

    IAUX_EXPECT_EQUAL(data.getSize(), 5);
    IAUX_EXPECT_EQUAL(data.getValue(0), 1);
    IAUX_EXPECT_EQUAL(data.getValue(1), 2);
    IAUX_EXPECT_EQUAL(data.getValue(2), 3);
    IAUX_EXPECT_EQUAL(data.getValue(3), 4);
    IAUX_EXPECT_EQUAL(data.getValue(4), 5);

    data.clear(15);

    IAUX_EXPECT_EQUAL(data.getSize(), 5);
    IAUX_EXPECT_EQUAL(data.getValue(0), 15);
    IAUX_EXPECT_EQUAL(data.getValue(1), 15);
    IAUX_EXPECT_EQUAL(data.getValue(2), 15);
    IAUX_EXPECT_EQUAL(data.getValue(3), 15);
    IAUX_EXPECT_EQUAL(data.getValue(4), 15);
}

IAUX_TEST(RLETests, SetValueReverseOrder)
{
    iaRLE88 data(5);

    data.setValue(4, 5);
    data.setValue(3, 4);
    data.setValue(2, 3);
    data.setValue(1, 2);
    data.setValue(0, 1);

    IAUX_EXPECT_EQUAL(data.getSize(), 5);
    IAUX_EXPECT_EQUAL(data.getValue(0), 1);
    IAUX_EXPECT_EQUAL(data.getValue(1), 2);
    IAUX_EXPECT_EQUAL(data.getValue(2), 3);
    IAUX_EXPECT_EQUAL(data.getValue(3), 4);
    IAUX_EXPECT_EQUAL(data.getValue(4), 5);
}

IAUX_TEST(RLETests, SetValueMixedOrder)
{
    iaRLE88 data(5);

    data.setValue(2, 3);
    data.setValue(4, 5);
    data.setValue(1, 2);
    data.setValue(3, 4);
    data.setValue(0, 1);

    IAUX_EXPECT_EQUAL(data.getSize(), 5);
    IAUX_EXPECT_EQUAL(data.getValue(0), 1);
    IAUX_EXPECT_EQUAL(data.getValue(1), 2);
    IAUX_EXPECT_EQUAL(data.getValue(2), 3);
    IAUX_EXPECT_EQUAL(data.getValue(3), 4);
    IAUX_EXPECT_EQUAL(data.getValue(4), 5);
}

IAUX_TEST(RLETests, SetValues)
{
    iaRLE88 data(5);

    data.setValue(0, 5, 42);

    IAUX_EXPECT_EQUAL(data.getSize(), 5);
    IAUX_EXPECT_EQUAL(data.getValue(0), 42);
    IAUX_EXPECT_EQUAL(data.getValue(1), 42);
    IAUX_EXPECT_EQUAL(data.getValue(2), 42);
    IAUX_EXPECT_EQUAL(data.getValue(3), 42);
    IAUX_EXPECT_EQUAL(data.getValue(4), 42);

    data.setValue(3, 2, 12);

    IAUX_EXPECT_EQUAL(data.getSize(), 5);
    IAUX_EXPECT_EQUAL(data.getValue(0), 42);
    IAUX_EXPECT_EQUAL(data.getValue(1), 42);
    IAUX_EXPECT_EQUAL(data.getValue(2), 42);
    IAUX_EXPECT_EQUAL(data.getValue(3), 12);
    IAUX_EXPECT_EQUAL(data.getValue(4), 12);

    data.setValue(1, 3, 72);

    IAUX_EXPECT_EQUAL(data.getSize(), 5);
    IAUX_EXPECT_EQUAL(data.getValue(0), 42);
    IAUX_EXPECT_EQUAL(data.getValue(1), 72);
    IAUX_EXPECT_EQUAL(data.getValue(2), 72);
    IAUX_EXPECT_EQUAL(data.getValue(3), 72);
    IAUX_EXPECT_EQUAL(data.getValue(4), 12);

    data.setValue(2, 3, 56);

    IAUX_EXPECT_EQUAL(data.getSize(), 5);
    IAUX_EXPECT_EQUAL(data.getValue(0), 42);
    IAUX_EXPECT_EQUAL(data.getValue(1), 72);
    IAUX_EXPECT_EQUAL(data.getValue(2), 56);
    IAUX_EXPECT_EQUAL(data.getValue(3), 56);
    IAUX_EXPECT_EQUAL(data.getValue(4), 56);
}

IAUX_TEST(RLETests, DefaultConstructorAndSetSize)
{
    iaRLE88 data;
    IAUX_EXPECT_EQUAL(data.getSize(), 0);

    data.setSize(10, 7);
    IAUX_EXPECT_EQUAL(data.getSize(), 10);
    for (uint8 i = 0; i < 10; ++i)
    {
        IAUX_EXPECT_EQUAL(data.getValue(i), 7);
    }

    data.clear(3);
    for (uint8 i = 0; i < 10; ++i)
    {
        IAUX_EXPECT_EQUAL(data.getValue(i), 3);
    }
}

IAUX_TEST(RLETests, AssignmentAndSingleElement)
{
    iaRLE88 single(1);
    IAUX_EXPECT_EQUAL(single.getSize(), 1);
    IAUX_EXPECT_EQUAL(single.getValue(0), 0);
    single.setValue(0, 99);
    IAUX_EXPECT_EQUAL(single.getValue(0), 99);

    iaRLE88 src(6);
    src.setValue(0, 2, 10);
    src.setValue(2, 2, 20);
    src.setValue(4, 2, 30);

    iaRLE88 dst;
    dst = src;
    IAUX_EXPECT_EQUAL(dst.getSize(), 6);
    IAUX_EXPECT_EQUAL(dst.getValue(0), 10);
    IAUX_EXPECT_EQUAL(dst.getValue(3), 20);
    IAUX_EXPECT_EQUAL(dst.getValue(5), 30);

    // Mutating dst must not affect src
    dst.setValue(3, 99);
    IAUX_EXPECT_EQUAL(src.getValue(3), 20);
    IAUX_EXPECT_EQUAL(dst.getValue(3), 99);
}

IAUX_TEST(RLETests, AdjacentMergeAndOverwrite)
{
    iaRLE<uint32, uint32> data(10);
    data.setValue(0, 10, 1);
    data.setValue(2, 3, 2);
    data.setValue(5, 3, 2); // adjacent same value
    for (uint32 i = 0; i < 10; ++i)
    {
        uint32 expected = (i >= 2 && i < 8) ? 2u : 1u;
        IAUX_EXPECT_EQUAL(data.getValue(i), expected);
    }

    // Overwrite back to uniform
    data.setValue(2, 6, 1);
    for (uint32 i = 0; i < 10; ++i)
    {
        IAUX_EXPECT_EQUAL(data.getValue(i), 1u);
    }
}
