#include <iaux/test/iaTest.h>

#include <igor/generation/iLSystem.h>

using namespace igor;

IAUX_TEST(LSystemTests, NoRulesKeepsInput)
{
    iLSystem lsystem;

    IAUX_EXPECT_EQUAL(lsystem.generate("F+F", 0), "F+F");
    IAUX_EXPECT_EQUAL(lsystem.generate("F+F", 3), "F+F");
    IAUX_EXPECT_EQUAL(lsystem.generate("", 3), "");
}

IAUX_TEST(LSystemTests, SimpleRule)
{
    iLSystem lsystem;
    lsystem.setRule(L'A', "AB");
    lsystem.setRule(L'B', "A");

    IAUX_EXPECT_EQUAL(lsystem.generate("A", 0), "A");
    IAUX_EXPECT_EQUAL(lsystem.generate("A", 1), "AB");
    IAUX_EXPECT_EQUAL(lsystem.generate("A", 2), "ABA");
    IAUX_EXPECT_EQUAL(lsystem.generate("A", 3), "ABAAB");
    IAUX_EXPECT_EQUAL(lsystem.generate("A", 4), "ABAABABA");
}

IAUX_TEST(LSystemTests, ReplaceRule)
{
    iLSystem lsystem;
    lsystem.setRule(L'A', "AB");
    IAUX_EXPECT_EQUAL(lsystem.generate("A", 1), "AB");

    lsystem.setRule(L'A', "BA");
    IAUX_EXPECT_EQUAL(lsystem.generate("A", 1), "BA");
}

IAUX_TEST(LSystemTests, ClearRule)
{
    iLSystem lsystem;
    lsystem.setRule(L'A', "AB");
    lsystem.setRule(L'B', "A");
    lsystem.clearRule(L'B');

    IAUX_EXPECT_EQUAL(lsystem.generate("A", 2), "ABB");

    lsystem.clear();
    IAUX_EXPECT_EQUAL(lsystem.generate("A", 2), "A");
}

IAUX_TEST(LSystemTests, WeightedRulesAreDeterministicForSameSeed)
{
    iLSystem lsystem;
    lsystem.setRule(L'A', {{0.5, "AB"}, {0.5, "BA"}});

    const iaString first = lsystem.generate("AAAAAAAA", 4, 42);
    const iaString second = lsystem.generate("AAAAAAAA", 4, 42);
    IAUX_EXPECT_EQUAL(first, second);
    IAUX_EXPECT_GREATER_THEN(first.getLength(), 8);
}

IAUX_TEST(LSystemTests, WeightedRuleWithSingleChoice)
{
    iLSystem lsystem;
    lsystem.setRule(L'A', {{1.0, "AB"}});
    lsystem.setRule(L'B', {{1.0, "A"}});

    IAUX_EXPECT_EQUAL(lsystem.generate("A", 3), "ABAAB");
}

IAUX_TEST(LSystemTests, AgeFilter)
{
    iLSystem lsystem;
    lsystem.setRule(L'A', "AA");
    lsystem.setAgeFilter(L'A', iLSystemAgeFunction::Less, 2);

    // rule applies while age is less than 2
    IAUX_EXPECT_EQUAL(lsystem.generate("A", 1), "AA");
    IAUX_EXPECT_EQUAL(lsystem.generate("A", 2), "AAAA");
    IAUX_EXPECT_EQUAL(lsystem.generate("A", 4), "AAAA");
}
