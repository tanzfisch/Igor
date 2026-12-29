#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/data/iaKeyFrameGraph.h>
using namespace iaux;

IAUX_TEST(GradientTests, Empty)
{
	iaKeyFrameGraphd gradient;

	IAUX_EXPECT_TRUE(gradient.isEmpty());
	IAUX_EXPECT_TRUE(gradient.getValues().empty());
	IAUX_EXPECT_EQUAL(gradient.getValueCount(), 0);

	gradient.setValue(100.0, 150.0);
	gradient.setValue(200.0, 250.0);
	gradient.clear();

	IAUX_EXPECT_TRUE(gradient.isEmpty());
	IAUX_EXPECT_TRUE(gradient.getValues().empty());
	IAUX_EXPECT_EQUAL(gradient.getValueCount(), 0);	
}

IAUX_TEST(GradientTests, GetValue)
{
	iaKeyFrameGraphd gradient;

	gradient.setValue(-13.0, 100.0);
	gradient.setValue(13.0, 200.0);

	float64 value1 = gradient.getValue(0.0);
	float64 value2;
	value2 = gradient.getValue(6.5);

	IAUX_EXPECT_EQUAL(value1, 150.0);
	IAUX_EXPECT_EQUAL(value2, 175.0);
}

IAUX_TEST(GradientTests, WorkWithIndex)
{
	iaKeyFrameGraphd gradient;

	gradient.setValue(100.0, 150.0);
	gradient.setValue(200.0, 250.0);
	gradient.setValueAtIndex(0, 300.0, 350.0);

	float64 at;
	float64 value;
	gradient.getValueAtIndex(1, at, value);

	IAUX_EXPECT_EQUAL(at, 300.0);
	IAUX_EXPECT_EQUAL(value, 350.0);
	IAUX_EXPECT_EQUAL(gradient.getValueCount(), 2);

	gradient.removeIndex(0);
	IAUX_EXPECT_EQUAL(gradient.getValueCount(), 1);

	gradient.removeIndex(0);
	IAUX_EXPECT_EQUAL(gradient.getValueCount(), 0);
	IAUX_EXPECT_TRUE(gradient.isEmpty());
	IAUX_EXPECT_TRUE(gradient.getValues().empty());
}

IAUX_TEST(GradientTests, ClampingAndSingleKeyframe)
{
    iaKeyFrameGraphd single;
    single.setValue(5.0, 42.0);
    IAUX_EXPECT_EQUAL(single.getValue(-100.0), 42.0);
    IAUX_EXPECT_EQUAL(single.getValue(5.0), 42.0);
    IAUX_EXPECT_EQUAL(single.getValue(100.0), 42.0);

    iaKeyFrameGraphd multi;
    multi.setValue(10.0, 200.0);
    multi.setValue(0.0, 100.0); // inserted out of order
    IAUX_EXPECT_EQUAL(multi.getValue(-5.0), 100.0);
    IAUX_EXPECT_EQUAL(multi.getValue(0.0), 100.0);
    IAUX_EXPECT_EQUAL(multi.getValue(5.0), 150.0);
    IAUX_EXPECT_EQUAL(multi.getValue(10.0), 200.0);
    IAUX_EXPECT_EQUAL(multi.getValue(50.0), 200.0);
}

IAUX_TEST(GradientTests, OverwriteDuplicateAt)
{
    iaKeyFrameGraphd gradient;
    gradient.setValue(1.0, 10.0);
    gradient.setValue(2.0, 20.0);
    gradient.setValue(1.0, 99.0);

    IAUX_EXPECT_EQUAL(gradient.getValueCount(), 2);
    IAUX_EXPECT_EQUAL(gradient.getValue(1.0), 99.0);
}

IAUX_TEST(GradientTests, InterpolationMode)
{
    iaKeyFrameGraphd gradient;
    IAUX_EXPECT_TRUE(gradient.getInterpolationMode() == iInterpolationMode::Linear);

    gradient.setValue(0.0, 10.0);
    gradient.setValue(10.0, 20.0);
    IAUX_EXPECT_NEAR(gradient.getValue(5.0), 15.0, 0.000001);

    gradient.setInterpolationMode(iInterpolationMode::None);
    IAUX_EXPECT_TRUE(gradient.getInterpolationMode() == iInterpolationMode::None);
    IAUX_EXPECT_EQUAL(gradient.getValue(5.0), 10.0);
    IAUX_EXPECT_EQUAL(gradient.getValue(9.99), 10.0);
    IAUX_EXPECT_EQUAL(gradient.getValue(10.0), 20.0);
}

IAUX_TEST(GradientTests, VectorAndColorGraphs)
{
    iaKeyFrameGraphVector3f vecGraph;
    vecGraph.setValue(0.0, iaVector3f(0.0f, 10.0f, -20.0f));
    vecGraph.setValue(1.0, iaVector3f(10.0f, 20.0f, 20.0f));
    iaVector3f mid = vecGraph.getValue(0.5);
    IAUX_EXPECT_NEAR(mid._x, 5.0f, 0.0001f);
    IAUX_EXPECT_NEAR(mid._y, 15.0f, 0.0001f);
    IAUX_EXPECT_NEAR(mid._z, 0.0f, 0.0001f);

    iaKeyFrameGraphColor4f colorGraph;
    colorGraph.setValue(0.0, iaColor4f(0.0f, 0.0f, 0.0f, 0.0f));
    colorGraph.setValue(1.0, iaColor4f(1.0f, 0.5f, 0.25f, 1.0f));
    iaColor4f midColor = colorGraph.getValue(0.5);
    IAUX_EXPECT_NEAR(midColor._r, 0.5f, 0.0001f);
    IAUX_EXPECT_NEAR(midColor._g, 0.25f, 0.0001f);
    IAUX_EXPECT_NEAR(midColor._b, 0.125f, 0.0001f);
    IAUX_EXPECT_NEAR(midColor._a, 0.5f, 0.0001f);

    // Out-of-bounds removeIndex should be a safe no-op
    colorGraph.removeIndex(99);
    IAUX_EXPECT_EQUAL(colorGraph.getValueCount(), 2);
}

IAUX_TEST(GradientTests, EmptyGetValue)
{
	iaKeyFrameGraphd gradient;
	IAUX_EXPECT_EQUAL(gradient.getValue(0.0), 0.0);
	IAUX_EXPECT_EQUAL(gradient.getValue(-10.0), 0.0);

	gradient.setValue(1.0, 5.0);
	IAUX_EXPECT_EQUAL(gradient.getValue(1.0), 5.0);
	gradient.clear();
	IAUX_EXPECT_EQUAL(gradient.getValue(1.0), 0.0);

	const iaKeyFrameGraphVector3f vectorGraph;
	IAUX_EXPECT_EQUAL(vectorGraph.getValue(0.5), iaVector3f());

	const iaKeyFrameGraphColor4f colorGraph;
	IAUX_EXPECT_EQUAL(colorGraph.getValue(0.5), iaColor4f());
}

IAUX_TEST(GradientTests, DoublePrecisionKeys)
{
	iaKeyFrameGraphd gradient;
	const float64 first = 1.000000001;
	const float64 second = 1.000000002;
	const float64 third = 1.000000003;

	// Append, insert before, and insert between existing keys
	gradient.setValue(second, 20.0);
	gradient.setValue(first, 10.0);
	gradient.setValue(third + 0.000000001, 40.0);
	gradient.setValue(third, 30.0);

	IAUX_EXPECT_EQUAL(gradient.getValueCount(), 4u);
	const auto &values = gradient.getValues();
	if (values.size() == 4)
	{
		IAUX_EXPECT_EQUAL(values[0].first, first);
		IAUX_EXPECT_EQUAL(values[1].first, second);
		IAUX_EXPECT_EQUAL(values[2].first, third);
		IAUX_EXPECT_EQUAL(values[3].first, third + 0.000000001);
	}

	IAUX_EXPECT_EQUAL(gradient.getValue(first), 10.0);
	IAUX_EXPECT_EQUAL(gradient.getValue(second), 20.0);
	IAUX_EXPECT_EQUAL(gradient.getValue(third), 30.0);

	gradient.setValue(second, 25.0);
	IAUX_EXPECT_EQUAL(gradient.getValueCount(), 4u);
	IAUX_EXPECT_EQUAL(gradient.getValue(second), 25.0);
}
