#include <iaux/test/iaTest.h>

#include <igor/data/iParameters.h>

#include <sstream>
using namespace igor;

IAUX_TEST(ParametersTests, SetGetHas)
{
    iParameters parameters;
    IAUX_EXPECT_TRUE(parameters.getData().empty());
    IAUX_EXPECT_FALSE(parameters.hasParameter("a"));

    parameters.setParameter("a", int32(5));
    parameters.setParameter("b", iaString("text"));
    parameters.setParameter("c", float64(2.5));

    IAUX_EXPECT_TRUE(parameters.hasParameter("a"));
    IAUX_EXPECT_TRUE(parameters.hasParameter("b"));
    IAUX_EXPECT_FALSE(parameters.hasParameter("d"));
    IAUX_EXPECT_EQUAL(parameters.getData().size(), 3);

    IAUX_EXPECT_EQUAL(parameters.getParameterValue<int32>("a"), 5);
    IAUX_EXPECT_EQUAL(parameters.getParameterValue<iaString>("b"), "text");
    IAUX_EXPECT_EQUAL(parameters.getParameterValue<float64>("c"), 2.5);

    IAUX_EXPECT_EQUAL(parameters.getParameter("a").getValue<int32>(), 5);
    IAUX_EXPECT_TRUE(parameters.getParameterType("a") == iAnyType::int32);
    IAUX_EXPECT_TRUE(parameters.getParameterType("b") == iAnyType::iaString);
    IAUX_EXPECT_TRUE(parameters.getParameterType("c") == iAnyType::float64);
}

IAUX_TEST(ParametersTests, Defaults)
{
    iParameters parameters;
    parameters.setParameter("a", int32(5));

    // missing parameter returns the default
    IAUX_EXPECT_EQUAL(parameters.getParameterValue<int32>("missing"), 0);
    IAUX_EXPECT_EQUAL(parameters.getParameterValue<int32>("missing", 42), 42);
    IAUX_EXPECT_EQUAL(parameters.getParameterValue<iaString>("missing", "fallback"), "fallback");

    const iAny defaultValue(int32(9));
    IAUX_EXPECT_EQUAL(parameters.getParameter("missing", defaultValue).getValue<int32>(), 9);
    IAUX_EXPECT_FALSE(parameters.getParameter("missing").hasValue());

    // missing parameter type logs an error and returns Unknown
    IAUX_EXPECT_TRUE(parameters.getParameterType("missing") == iAnyType::Unknown);

    // Note: getParameterValue<T>() with a type that does not match the stored type calls con_crit
    // (iParameters.inl). Not tested.
}

IAUX_TEST(ParametersTests, OverwriteRemoveRename)
{
    iParameters parameters;
    parameters.setParameter("a", int32(5));

    // overwrite changes value and type
    parameters.setParameter("a", iaString("five"));
    IAUX_EXPECT_TRUE(parameters.getParameterType("a") == iAnyType::iaString);
    IAUX_EXPECT_EQUAL(parameters.getParameterValue<iaString>("a"), "five");
    IAUX_EXPECT_EQUAL(parameters.getData().size(), 1);

    parameters.setParameter("b", int32(2));
    parameters.renameParameter("b", "c");
    IAUX_EXPECT_FALSE(parameters.hasParameter("b"));
    IAUX_EXPECT_TRUE(parameters.hasParameter("c"));
    IAUX_EXPECT_EQUAL(parameters.getParameterValue<int32>("c"), 2);

    // rename to an existing name does nothing
    parameters.renameParameter("c", "a");
    IAUX_EXPECT_TRUE(parameters.hasParameter("c"));
    IAUX_EXPECT_EQUAL(parameters.getParameterValue<iaString>("a"), "five");

    // rename of a missing parameter does nothing
    parameters.renameParameter("missing", "new");
    IAUX_EXPECT_FALSE(parameters.hasParameter("new"));

    parameters.removeParameter("c");
    IAUX_EXPECT_FALSE(parameters.hasParameter("c"));
    parameters.removeParameter("missing");
    IAUX_EXPECT_EQUAL(parameters.getData().size(), 1);

    parameters.clear();
    IAUX_EXPECT_TRUE(parameters.getData().empty());
}

IAUX_TEST(ParametersTests, ConstructFromMapAndStream)
{
    iParametersMap map;
    map["x"] = int32(1);
    map["y"] = iaString("two");

    iParameters parameters(map);
    IAUX_EXPECT_EQUAL(parameters.getData().size(), 2);
    IAUX_EXPECT_EQUAL(parameters.getParameterValue<int32>("x"), 1);
    IAUX_EXPECT_EQUAL(parameters.getParameterValue<iaString>("y"), "two");

    std::wstringstream stream;
    stream << parameters;
    const iaString text(stream.str().c_str());
    IAUX_EXPECT_TRUE(text.find("x") != iaString::INVALID_POSITION);
    IAUX_EXPECT_TRUE(text.find("two") != iaString::INVALID_POSITION);

    iParametersPtr ptr = std::make_shared<iParameters>(parameters);
    IAUX_EXPECT_EQUAL(ptr->getData().size(), 2);
}
