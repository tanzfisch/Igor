#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/system/iaDate.h>
using namespace iaux;

IAUX_TEST(DateTests, ConstructorsAndGetters)
{
    iaDate def;
    IAUX_EXPECT_EQUAL(def.getDay(), 0u);
    IAUX_EXPECT_EQUAL(def.getMonth(), 0u);
    IAUX_EXPECT_EQUAL(def.getYear(), 0u);

    iaDate d(29, 12, 2026);
    IAUX_EXPECT_EQUAL(d.getDay(), 29u);
    IAUX_EXPECT_EQUAL(d.getMonth(), 12u);
    IAUX_EXPECT_EQUAL(d.getYear(), 2026u);

    iaDate copy(d);
    IAUX_EXPECT_EQUAL(copy.getDay(), 29u);
    IAUX_EXPECT_EQUAL(copy.getMonth(), 12u);
    IAUX_EXPECT_EQUAL(copy.getYear(), 2026u);
}

IAUX_TEST(DateTests, EqualityAndInequality)
{
    iaDate a(15, 6, 2025);
    iaDate b(15, 6, 2025);
    iaDate diffDay(16, 6, 2025);
    iaDate diffMonth(15, 7, 2025);
    iaDate diffYear(15, 6, 2026);

    IAUX_EXPECT_TRUE(a == b);
    IAUX_EXPECT_FALSE(a != b);

    IAUX_EXPECT_FALSE(a == diffDay);
    IAUX_EXPECT_TRUE(a != diffDay);

    IAUX_EXPECT_FALSE(a == diffMonth);
    IAUX_EXPECT_TRUE(a != diffMonth);

    IAUX_EXPECT_FALSE(a == diffYear);
    IAUX_EXPECT_TRUE(a != diffYear);
}

IAUX_TEST(DateTests, GetToday)
{
    iaDate today = iaDate::getToday();
    IAUX_EXPECT_TRUE(today.getDay() >= 1u && today.getDay() <= 31u);
    IAUX_EXPECT_TRUE(today.getMonth() >= 1u && today.getMonth() <= 12u);
    IAUX_EXPECT_TRUE(today.getYear() >= 2020u);
}
