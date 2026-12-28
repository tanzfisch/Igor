#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/data/iaUUID.h>
using namespace iaux;

#include <sstream>
#include <unordered_map>

IAUX_TEST(UUIDTests, DefaultConstructorAndValidity)
{
    iaUUID id1;
    iaUUID id2;

    IAUX_EXPECT_TRUE(id1.isValid());
    IAUX_EXPECT_TRUE(id2.isValid());
    IAUX_EXPECT_NOT_EQUAL(static_cast<uint64>(id1), IGOR_INVALID_ID);
    IAUX_EXPECT_TRUE(id1 != id2);
}

IAUX_TEST(UUIDTests, InvalidAndReset)
{
    iaUUID invalid = iaUUID::getInvalid();
    IAUX_EXPECT_FALSE(invalid.isValid());
    IAUX_EXPECT_EQUAL(static_cast<uint64>(invalid), IGOR_INVALID_ID);

    iaUUID id(12345ULL);
    IAUX_EXPECT_TRUE(id.isValid());
    IAUX_EXPECT_EQUAL(static_cast<uint64>(id), 12345ULL);

    id.reset();
    IAUX_EXPECT_FALSE(id.isValid());
    IAUX_EXPECT_EQUAL(id, iaUUID::getInvalid());
}

IAUX_TEST(UUIDTests, Marked)
{
    iaUUID marked = iaUUID::getMarked();
    IAUX_EXPECT_TRUE(marked.isValid());
    IAUX_EXPECT_EQUAL(static_cast<uint64>(marked) & 0xFFFF000000000000ULL, 0x1337000000000000ULL);
}

IAUX_TEST(UUIDTests, CopyAssignmentAndComparison)
{
    iaUUID a(0xDEADBEEFCAFEBABEULL);
    iaUUID copy(a);
    IAUX_EXPECT_TRUE(a == copy);
    IAUX_EXPECT_FALSE(a != copy);

    iaUUID b;
    b = a;
    IAUX_EXPECT_TRUE(b == a);

    b = 0x123456789ABCDEF0ULL;
    IAUX_EXPECT_EQUAL(static_cast<uint64>(b), 0x123456789ABCDEF0ULL);
    IAUX_EXPECT_TRUE(b != a);

    // Self-assignment
    b = b;
    IAUX_EXPECT_EQUAL(static_cast<uint64>(b), 0x123456789ABCDEF0ULL);
}

IAUX_TEST(UUIDTests, StringAndIsUUID)
{
    IAUX_EXPECT_TRUE(iaUUID::isUUID(L"0x0000000000000001"));
    IAUX_EXPECT_TRUE(iaUUID::isUUID(L"0XDEADBEEFCAFEBABE"));
    IAUX_EXPECT_TRUE(iaUUID::isUUID(L"deadbeef"));
    IAUX_EXPECT_FALSE(iaUUID::isUUID(L""));
    IAUX_EXPECT_FALSE(iaUUID::isUUID(L"not_a_uuid"));
    IAUX_EXPECT_FALSE(iaUUID::isUUID(L"0x12345678901234567")); // 17 hex digits

    // Full 18-char 0x-prefixed hex round-trip
    iaUUID orig(0x0123456789abcdefULL);
    iaString str = orig.toString();
    IAUX_EXPECT_EQUAL(str, L"0x0123456789abcdef");

    iaUUID parsed(str);
    IAUX_EXPECT_EQUAL(parsed, orig);

    // Raw hex without 0x prefix
    iaUUID rawHex(iaString(L"ff"));
    IAUX_EXPECT_EQUAL(static_cast<uint64>(rawHex), 255ULL);

    // Non-UUID string hashes deterministically
    iaUUID hashed1(iaString(L"my_asset_name"));
    iaUUID hashed2(iaString(L"my_asset_name"));
    iaUUID hashed3(iaString(L"other_asset_name"));
    IAUX_EXPECT_TRUE(hashed1.isValid());
    IAUX_EXPECT_EQUAL(hashed1, hashed2);
    IAUX_EXPECT_TRUE(hashed1 != hashed3);
}

IAUX_TEST(UUIDTests, StreamAndUnorderedMap)
{
    iaUUID id1(0x000000000000000aULL);
    iaUUID id2(0x000000000000000bULL);

    std::wstringstream ss;
    ss << id1;
    IAUX_EXPECT_EQUAL(ss.str(), std::wstring(L"0x000000000000000a"));

    std::wstringstream ssVec;
    std::vector<iaUUID> vec = {id1, id2};
    ssVec << vec;
    IAUX_EXPECT_EQUAL(ssVec.str(), std::wstring(L"0x000000000000000a,0x000000000000000b"));

    std::unordered_map<iaUUID, int> map;
    map[id1] = 10;
    map[id2] = 20;
    IAUX_EXPECT_EQUAL(map[id1], 10);
    IAUX_EXPECT_EQUAL(map[id2], 20);
}

IAUX_TEST(UUIDTests, ShortPrefixedHexStrings)
{
    IAUX_EXPECT_TRUE(iaUUID::isUUID(L"0x1"));
    IAUX_EXPECT_TRUE(iaUUID::isUUID(L"0Xff"));
    IAUX_EXPECT_FALSE(iaUUID::isUUID(L"0x"));

    IAUX_EXPECT_EQUAL(static_cast<uint64>(iaUUID(iaString(L"0x1"))), 1ULL);
    IAUX_EXPECT_EQUAL(static_cast<uint64>(iaUUID(iaString(L"0Xff"))), 255ULL);
    IAUX_EXPECT_EQUAL(static_cast<uint64>(iaUUID(iaString(L"0xdeadbeef"))), 0xdeadbeefULL);
    IAUX_EXPECT_EQUAL(static_cast<uint64>(iaUUID(iaString(L"0x123456789ABCDEF"))), 0x123456789ABCDEFULL);
    IAUX_EXPECT_EQUAL(static_cast<uint64>(iaUUID(iaString(L"0xFFFFFFFFFFFFFFFF"))), 0xFFFFFFFFFFFFFFFFULL);
    IAUX_EXPECT_EQUAL(static_cast<uint64>(iaUUID(iaString(L"0XDEADBEEFCAFEBABE"))), 0xDEADBEEFCAFEBABEULL);
    IAUX_EXPECT_EQUAL(static_cast<uint64>(iaUUID(iaString(L"0123456789ABCDEF"))), 0x0123456789ABCDEFULL);
    IAUX_EXPECT_EQUAL(static_cast<uint64>(iaUUID(iaString(L"0"))), 0ULL);
}

IAUX_TEST(UUIDTests, ConstInequality)
{
    const iaUUID a(10ULL);
    const iaUUID same(10ULL);
    const iaUUID b(11ULL);

    IAUX_EXPECT_FALSE(a != same);
    IAUX_EXPECT_TRUE(a != b);
    IAUX_EXPECT_TRUE(b != a);
}
