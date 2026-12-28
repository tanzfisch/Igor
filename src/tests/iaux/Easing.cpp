#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/math/iaEasing.h>
using namespace iaux;

namespace
{
    using EasingFn = float64 (*)(float64, float64, float64, float64);

    struct NamedEasing
    {
        EasingFn fn;
    };
}

IAUX_TEST(EasingTests, AllFunctionsUnitBoundaries)
{
    const NamedEasing fns[] = {
        {iaEasing::inSine}, {iaEasing::outSine}, {iaEasing::inOutSine}, {iaEasing::outInSine},
        {iaEasing::inQuad}, {iaEasing::outQuad}, {iaEasing::inOutQuad}, {iaEasing::outInQuad},
        {iaEasing::inCubic}, {iaEasing::outCubic}, {iaEasing::inOutCubic}, {iaEasing::outInCubic},
        {iaEasing::inQuart}, {iaEasing::outQuart}, {iaEasing::inOutQuart}, {iaEasing::outInQuart},
        {iaEasing::inQuint}, {iaEasing::outQuint}, {iaEasing::inOutQuint}, {iaEasing::outInQuint},
        {iaEasing::inExpo}, {iaEasing::outExpo}, {iaEasing::inOutExpo}, {iaEasing::outInExpo},
        {iaEasing::inCirc}, {iaEasing::outCirc}, {iaEasing::inOutCirc}, {iaEasing::outInCirc},
        {iaEasing::inBounce}, {iaEasing::outBounce}, {iaEasing::inOutBounce}, {iaEasing::outInBounce}
    };

    for (const auto &entry : fns)
    {
        IAUX_EXPECT_NEAR(entry.fn(0.0, 0.0, 1.0, 1.0), 0.0, 0.002);
        IAUX_EXPECT_NEAR(entry.fn(1.0, 0.0, 1.0, 1.0), 1.0, 0.002);
    }
}

IAUX_TEST(EasingTests, CustomOffsetChangeDurationAndNegativeRange)
{
    const EasingFn fns[] = {
        iaEasing::inSine, iaEasing::outSine, iaEasing::inOutSine,
        iaEasing::inQuad, iaEasing::outQuad, iaEasing::inOutQuad,
        iaEasing::inCubic, iaEasing::outCubic, iaEasing::inOutCubic,
        iaEasing::inQuart, iaEasing::outQuart, iaEasing::inOutQuart,
        iaEasing::inQuint, iaEasing::outQuint, iaEasing::inOutQuint,
        iaEasing::inExpo, iaEasing::outExpo, iaEasing::inOutExpo,
        iaEasing::inCirc, iaEasing::outCirc, iaEasing::inOutCirc,
        iaEasing::inBounce, iaEasing::outBounce, iaEasing::inOutBounce
    };

    for (EasingFn fn : fns)
    {
        // Positive delta, non-unit duration
        IAUX_EXPECT_NEAR(fn(0.0, 10.0, 50.0, 4.0), 10.0, 0.1);
        IAUX_EXPECT_NEAR(fn(4.0, 10.0, 50.0, 4.0), 60.0, 0.1);

        // Negative delta
        IAUX_EXPECT_NEAR(fn(0.0, 100.0, -40.0, 2.0), 100.0, 0.1);
        IAUX_EXPECT_NEAR(fn(2.0, 100.0, -40.0, 2.0), 60.0, 0.1);
    }
}

IAUX_TEST(EasingTests, ShapeProperties)
{
    // Ease-in accelerates (midpoint < 0.5), ease-out decelerates (midpoint > 0.5), inOut is symmetric (midpoint == 0.5)
    IAUX_EXPECT_LESS_THEN(iaEasing::inQuad(0.5), 0.5);
    IAUX_EXPECT_GREATER_THEN(iaEasing::outQuad(0.5), 0.5);
    IAUX_EXPECT_NEAR(iaEasing::inOutQuad(0.5), 0.5, 1e-9);

    IAUX_EXPECT_LESS_THEN(iaEasing::inCubic(0.5), 0.5);
    IAUX_EXPECT_GREATER_THEN(iaEasing::outCubic(0.5), 0.5);
    IAUX_EXPECT_NEAR(iaEasing::inOutCubic(0.5), 0.5, 1e-9);

    IAUX_EXPECT_LESS_THEN(iaEasing::inSine(0.5), 0.5);
    IAUX_EXPECT_GREATER_THEN(iaEasing::outSine(0.5), 0.5);
    IAUX_EXPECT_NEAR(iaEasing::inOutSine(0.5), 0.5, 1e-9);

    IAUX_EXPECT_NEAR(iaEasing::inOutExpo(0.5), 0.5, 0.001);
    IAUX_EXPECT_NEAR(iaEasing::inOutCirc(0.5), 0.5, 1e-9);
    IAUX_EXPECT_NEAR(iaEasing::inOutBounce(0.5), 0.5, 1e-9);
}
