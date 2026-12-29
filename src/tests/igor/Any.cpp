#include <iaux/test/iaTest.h>

#include <igor/data/iAny.h>
#include <igor/data/iItemPath.h>
#include <igor/resources/iResource.h>

#include <sstream>
#include <string>
using namespace igor;

IAUX_TEST(AnyTests, DefaultAndHasValue)
{
    iAny empty;
    IAUX_EXPECT_FALSE(empty.hasValue());
    IAUX_EXPECT_TRUE(empty.getType() == iAnyType::Unknown);
    IAUX_EXPECT_EQUAL(empty.toString(), "unknown type");

    iAny value(int32(5));
    IAUX_EXPECT_TRUE(value.hasValue());

    // copy from a non-const iAny
    iAny copy(value);
    IAUX_EXPECT_TRUE(copy.hasValue());
    IAUX_EXPECT_EQUAL(copy.getValue<int32>(), 5);
    IAUX_EXPECT_TRUE(copy.getType() == iAnyType::int32);

    // copy from a const iAny
    const iAny &constValue = value;
    iAny constCopy(constValue);
    IAUX_EXPECT_EQUAL(constCopy.getValue<int32>(), 5);
    IAUX_EXPECT_TRUE(constCopy.getType() == iAnyType::int32);

    // copies are independent of the original
    iAny other(iaString("text"));
    iAny otherCopy(other);
    IAUX_EXPECT_EQUAL(otherCopy.getValue<iaString>(), "text");
    IAUX_EXPECT_TRUE(otherCopy.getType() == iAnyType::iaString);

    // copy assignment from a non-const iAny
    iAny assigned;
    assigned = value;
    IAUX_EXPECT_EQUAL(assigned.getValue<int32>(), 5);
    IAUX_EXPECT_TRUE(assigned.getType() == iAnyType::int32);
}

IAUX_TEST(AnyTests, Types)
{
    IAUX_EXPECT_TRUE(iAny(true).getType() == iAnyType::Bool);
    IAUX_EXPECT_TRUE(iAny(uint8(1)).getType() == iAnyType::uint8);
    IAUX_EXPECT_TRUE(iAny(int8(1)).getType() == iAnyType::int8);
    IAUX_EXPECT_TRUE(iAny(uint16(1)).getType() == iAnyType::uint16);
    IAUX_EXPECT_TRUE(iAny(int16(1)).getType() == iAnyType::int16);
    IAUX_EXPECT_TRUE(iAny(uint32(1)).getType() == iAnyType::uint32);
    IAUX_EXPECT_TRUE(iAny(int32(1)).getType() == iAnyType::int32);
    IAUX_EXPECT_TRUE(iAny(uint64(1)).getType() == iAnyType::uint64);
    IAUX_EXPECT_TRUE(iAny(int64(1)).getType() == iAnyType::int64);
    IAUX_EXPECT_TRUE(iAny(float32(1.0f)).getType() == iAnyType::float32);
    IAUX_EXPECT_TRUE(iAny(float64(1.0)).getType() == iAnyType::float64);
    IAUX_EXPECT_TRUE(iAny(std::string("a")).getType() == iAnyType::std_string);
    IAUX_EXPECT_TRUE(iAny(std::wstring(L"a")).getType() == iAnyType::std_wstring);
    IAUX_EXPECT_TRUE(iAny(iaString("a")).getType() == iAnyType::iaString);
    IAUX_EXPECT_TRUE(iAny(iaVector2f()).getType() == iAnyType::iaVector2f);
    IAUX_EXPECT_TRUE(iAny(iaVector2d()).getType() == iAnyType::iaVector2d);
    IAUX_EXPECT_TRUE(iAny(iaVector2i()).getType() == iAnyType::iaVector2i);
    IAUX_EXPECT_TRUE(iAny(iaVector2I()).getType() == iAnyType::iaVector2I);
    IAUX_EXPECT_TRUE(iAny(iaVector3f()).getType() == iAnyType::iaVector3f);
    IAUX_EXPECT_TRUE(iAny(iaVector3d()).getType() == iAnyType::iaVector3d);
    IAUX_EXPECT_TRUE(iAny(iaVector3i()).getType() == iAnyType::iaVector3i);
    IAUX_EXPECT_TRUE(iAny(iaVector3I()).getType() == iAnyType::iaVector3I);
    IAUX_EXPECT_TRUE(iAny(iaVector4f()).getType() == iAnyType::iaVector4f);
    IAUX_EXPECT_TRUE(iAny(iaVector4d()).getType() == iAnyType::iaVector4d);
    IAUX_EXPECT_TRUE(iAny(iaVector4i()).getType() == iAnyType::iaVector4i);
    IAUX_EXPECT_TRUE(iAny(iaVector4I()).getType() == iAnyType::iaVector4I);
    IAUX_EXPECT_TRUE(iAny(iItemPath()).getType() == iAnyType::iItemPath);
    // iResourceID is a typedef of iaUUID, so both share one type id. The map keeps the last
    // entry (iaUUID), which makes iAnyType::iResourceID unreachable. Not a bug by itself.
    IAUX_EXPECT_TRUE(iAny(iResourceID()).getType() == iAny(iaUUID()).getType());
    // since iResourceID is iaUUID, a UUID is reported as iResourceID and iAnyType::iaUUID is unreachable
    IAUX_EXPECT_TRUE(iAny(iaUUID()).getType() == iAny(iResourceID()).getType());

    // char pointers are stored as iaString
    const char *text = "hello";
    iAny fromCharPtr(text);
    IAUX_EXPECT_TRUE(fromCharPtr.getType() == iAnyType::iaString);
    IAUX_EXPECT_EQUAL(fromCharPtr.getValue<iaString>(), "hello");

    // unsupported type stays unknown
    iAny unsupported(std::vector<int>{1, 2});
    IAUX_EXPECT_TRUE(unsupported.getType() == iAnyType::Unknown);
}

IAUX_TEST(AnyTests, GetValue)
{
    IAUX_EXPECT_EQUAL(iAny(int64(-42)).getValue<int64>(), -42);
    IAUX_EXPECT_EQUAL(iAny(uint64(42)).getValue<uint64>(), 42);
    IAUX_EXPECT_NEAR(iAny(float64(1.25)).getValue<float64>(), 1.25, 1e-15);
    IAUX_EXPECT_NEAR(iAny(float32(0.5f)).getValue<float32>(), 0.5f, 1e-7);
    IAUX_EXPECT_TRUE(iAny(false).getValue<bool>() == false);
    IAUX_EXPECT_EQUAL(iAny(iaString("abc")).getValue<iaString>(), "abc");

    const iaVector3d v(1.0, 2.0, 3.0);
    const iaVector3d stored = iAny(v).getValue<iaVector3d>();
    IAUX_EXPECT_EQUAL(stored._x, 1.0);
    IAUX_EXPECT_EQUAL(stored._y, 2.0);
    IAUX_EXPECT_EQUAL(stored._z, 3.0);

    IAUX_EXPECT_TRUE(iAny(int32(7)).getData().type() == typeid(int32));

    // Note: getValue<T>() with the wrong type calls con_crit (iAny.inl:26). Not tested.
}

IAUX_TEST(AnyTests, ToString)
{
    IAUX_EXPECT_EQUAL(iAny(true).toString(), "true");
    IAUX_EXPECT_EQUAL(iAny(false).toString(), "false");
    IAUX_EXPECT_EQUAL(iAny(int32(-12)).toString(), "-12");
    IAUX_EXPECT_EQUAL(iAny(uint32(12)).toString(), "12");
    IAUX_EXPECT_EQUAL(iAny(iaString("text")).toString(), "text");
    IAUX_EXPECT_EQUAL(iAny(std::string("std")).toString(), "std");
    IAUX_EXPECT_EQUAL(iAny(std::wstring(L"wide")).toString(), "wide");

    const iaString path = iAny(iItemPath("a/b")).toString();
    IAUX_EXPECT_EQUAL(path, iItemPath("a/b").toString());

    std::wstringstream stream;
    stream << iAny(int32(99));
    IAUX_EXPECT_EQUAL(iaString(stream.str().c_str()), "99");
}

IAUX_TEST(AnyTests, TypeNames)
{
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::Unknown), "Unknown");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::Bool), "Bool");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::uint8), "uint8");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::int8), "int8");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::uint16), "uint16");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::int16), "int16");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::uint32), "uint32");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::int32), "int32");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::uint64), "uint64");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::int64), "int64");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::float32), "float32");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::float64), "float64");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::std_string), "std_string");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::std_wstring), "std_wstring");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::iaString), "iaString");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::iaVector2f), "iaVector2f");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::iaVector2d), "iaVector2d");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::iaVector2i), "iaVector2i");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::iaVector2I), "iaVector2I");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::iaVector3f), "iaVector3f");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::iaVector3d), "iaVector3d");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::iaVector3i), "iaVector3i");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::iaVector3I), "iaVector3I");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::iaVector4f), "iaVector4f");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::iaVector4d), "iaVector4d");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::iaVector4i), "iaVector4i");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::iaVector4I), "iaVector4I");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::iItemPath), "iItemPath");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::iResourceID), "iResourceID");
    IAUX_EXPECT_EQUAL(iAny::toString(iAnyType::iaUUID), "iaUUID");
}

IAUX_TEST(AnyTests, GetAnyDefaults)
{
    IAUX_EXPECT_TRUE(std::any_cast<bool>(iAny::getAny(iAnyType::Bool)) == false);
    IAUX_EXPECT_EQUAL(std::any_cast<uint8>(iAny::getAny(iAnyType::uint8)), 0);
    IAUX_EXPECT_EQUAL(std::any_cast<int8>(iAny::getAny(iAnyType::int8)), 0);
    IAUX_EXPECT_EQUAL(std::any_cast<uint16>(iAny::getAny(iAnyType::uint16)), 0);
    IAUX_EXPECT_EQUAL(std::any_cast<int16>(iAny::getAny(iAnyType::int16)), 0);
    IAUX_EXPECT_EQUAL(std::any_cast<uint32>(iAny::getAny(iAnyType::uint32)), 0);
    IAUX_EXPECT_EQUAL(std::any_cast<int32>(iAny::getAny(iAnyType::int32)), 0);
    IAUX_EXPECT_EQUAL(std::any_cast<uint64>(iAny::getAny(iAnyType::uint64)), 0);
    IAUX_EXPECT_EQUAL(std::any_cast<int64>(iAny::getAny(iAnyType::int64)), 0);
    IAUX_EXPECT_EQUAL(std::any_cast<float32>(iAny::getAny(iAnyType::float32)), 0.0f);
    IAUX_EXPECT_EQUAL(std::any_cast<float64>(iAny::getAny(iAnyType::float64)), 0.0);
    IAUX_EXPECT_TRUE(std::any_cast<std::string>(iAny::getAny(iAnyType::std_string)).empty());
    IAUX_EXPECT_TRUE(std::any_cast<std::wstring>(iAny::getAny(iAnyType::std_wstring)).empty());
    IAUX_EXPECT_TRUE(std::any_cast<iaString>(iAny::getAny(iAnyType::iaString)).isEmpty());
    IAUX_EXPECT_EQUAL(std::any_cast<iaVector3d>(iAny::getAny(iAnyType::iaVector3d))._x, 0.0);
    IAUX_EXPECT_TRUE(std::any_cast<iItemPath>(iAny::getAny(iAnyType::iItemPath)).getPath().empty());
    IAUX_EXPECT_FALSE(std::any_cast<iResourceID>(iAny::getAny(iAnyType::iResourceID)).isValid());
    IAUX_EXPECT_FALSE(std::any_cast<iaUUID>(iAny::getAny(iAnyType::iaUUID)).isValid());

    // every known type gives a value of that type
    IAUX_EXPECT_TRUE(iAny::getAny(iAnyType::iaVector2f).type() == typeid(iaVector2f));
    IAUX_EXPECT_TRUE(iAny::getAny(iAnyType::iaVector2d).type() == typeid(iaVector2d));
    IAUX_EXPECT_TRUE(iAny::getAny(iAnyType::iaVector2i).type() == typeid(iaVector2i));
    IAUX_EXPECT_TRUE(iAny::getAny(iAnyType::iaVector2I).type() == typeid(iaVector2I));
    IAUX_EXPECT_TRUE(iAny::getAny(iAnyType::iaVector3f).type() == typeid(iaVector3f));
    IAUX_EXPECT_TRUE(iAny::getAny(iAnyType::iaVector3i).type() == typeid(iaVector3i));
    IAUX_EXPECT_TRUE(iAny::getAny(iAnyType::iaVector3I).type() == typeid(iaVector3I));
    IAUX_EXPECT_TRUE(iAny::getAny(iAnyType::iaVector4f).type() == typeid(iaVector4f));
    IAUX_EXPECT_TRUE(iAny::getAny(iAnyType::iaVector4d).type() == typeid(iaVector4d));
    IAUX_EXPECT_TRUE(iAny::getAny(iAnyType::iaVector4i).type() == typeid(iaVector4i));
    IAUX_EXPECT_TRUE(iAny::getAny(iAnyType::iaVector4I).type() == typeid(iaVector4I));

    // Note: iAny::getAny(iAnyType::Unknown) hits con_assert_sticky (iAny.cpp). Not tested.
}

IAUX_TEST(AnyTests, Compare)
{
    IAUX_EXPECT_TRUE(iAny::compare(iAny(int32(3)), iAny(int32(3))));
    IAUX_EXPECT_FALSE(iAny::compare(iAny(int32(3)), iAny(int32(4))));
    IAUX_EXPECT_FALSE(iAny::compare(iAny(int32(3)), iAny(uint32(3))));
    IAUX_EXPECT_FALSE(iAny::compare(iAny(float32(1.0f)), iAny(float64(1.0))));

    IAUX_EXPECT_TRUE(iAny::compare(iAny(true), iAny(true)));
    IAUX_EXPECT_FALSE(iAny::compare(iAny(true), iAny(false)));
    IAUX_EXPECT_TRUE(iAny::compare(iAny(uint8(1)), iAny(uint8(1))));
    IAUX_EXPECT_TRUE(iAny::compare(iAny(int8(1)), iAny(int8(1))));
    IAUX_EXPECT_TRUE(iAny::compare(iAny(uint16(1)), iAny(uint16(1))));
    IAUX_EXPECT_TRUE(iAny::compare(iAny(int16(1)), iAny(int16(1))));
    IAUX_EXPECT_TRUE(iAny::compare(iAny(uint32(1)), iAny(uint32(1))));
    IAUX_EXPECT_TRUE(iAny::compare(iAny(uint64(1)), iAny(uint64(1))));
    IAUX_EXPECT_TRUE(iAny::compare(iAny(int64(1)), iAny(int64(1))));
    IAUX_EXPECT_TRUE(iAny::compare(iAny(float32(1.5f)), iAny(float32(1.5f))));
    IAUX_EXPECT_TRUE(iAny::compare(iAny(float64(1.5)), iAny(float64(1.5))));
    IAUX_EXPECT_TRUE(iAny::compare(iAny(std::string("a")), iAny(std::string("a"))));
    IAUX_EXPECT_FALSE(iAny::compare(iAny(std::string("a")), iAny(std::string("b"))));
    IAUX_EXPECT_TRUE(iAny::compare(iAny(std::wstring(L"a")), iAny(std::wstring(L"a"))));
    IAUX_EXPECT_TRUE(iAny::compare(iAny(iaString("a")), iAny(iaString("a"))));
    IAUX_EXPECT_FALSE(iAny::compare(iAny(iaString("a")), iAny(iaString("b"))));

    IAUX_EXPECT_TRUE(iAny::compare(iAny(iaVector2f(1.0f, 2.0f)), iAny(iaVector2f(1.0f, 2.0f))));
    IAUX_EXPECT_TRUE(iAny::compare(iAny(iaVector2d(1.0, 2.0)), iAny(iaVector2d(1.0, 2.0))));
    IAUX_EXPECT_TRUE(iAny::compare(iAny(iaVector2i(1, 2)), iAny(iaVector2i(1, 2))));
    IAUX_EXPECT_TRUE(iAny::compare(iAny(iaVector2I(1, 2)), iAny(iaVector2I(1, 2))));
    IAUX_EXPECT_TRUE(iAny::compare(iAny(iaVector3f(1.0f, 2.0f, 3.0f)), iAny(iaVector3f(1.0f, 2.0f, 3.0f))));
    IAUX_EXPECT_TRUE(iAny::compare(iAny(iaVector3d(1.0, 2.0, 3.0)), iAny(iaVector3d(1.0, 2.0, 3.0))));
    IAUX_EXPECT_FALSE(iAny::compare(iAny(iaVector3d(1.0, 2.0, 3.0)), iAny(iaVector3d(1.0, 2.0, 4.0))));
    IAUX_EXPECT_TRUE(iAny::compare(iAny(iaVector3i(1, 2, 3)), iAny(iaVector3i(1, 2, 3))));
    IAUX_EXPECT_TRUE(iAny::compare(iAny(iaVector3I(1, 2, 3)), iAny(iaVector3I(1, 2, 3))));
    IAUX_EXPECT_TRUE(iAny::compare(iAny(iaVector4f(1.0f, 2.0f, 3.0f, 4.0f)), iAny(iaVector4f(1.0f, 2.0f, 3.0f, 4.0f))));
    IAUX_EXPECT_TRUE(iAny::compare(iAny(iaVector4d(1.0, 2.0, 3.0, 4.0)), iAny(iaVector4d(1.0, 2.0, 3.0, 4.0))));
    IAUX_EXPECT_TRUE(iAny::compare(iAny(iaVector4i(1, 2, 3, 4)), iAny(iaVector4i(1, 2, 3, 4))));
    IAUX_EXPECT_TRUE(iAny::compare(iAny(iaVector4I(1, 2, 3, 4)), iAny(iaVector4I(1, 2, 3, 4))));

    IAUX_EXPECT_TRUE(iAny::compare(iAny(iItemPath("a/b")), iAny(iItemPath("a/b"))));
    IAUX_EXPECT_FALSE(iAny::compare(iAny(iItemPath("a/b")), iAny(iItemPath("a/c"))));

    const iaUUID uuid;
    IAUX_EXPECT_TRUE(iAny::compare(iAny(uuid), iAny(uuid)));
    IAUX_EXPECT_TRUE(iAny::compare(iAny(iResourceID(uuid)), iAny(iResourceID(uuid))));

    // two empty values are equal
    IAUX_EXPECT_TRUE(iAny::compare(iAny(), iAny()));
    IAUX_EXPECT_FALSE(iAny::compare(iAny(), iAny(int32(0))));
}
