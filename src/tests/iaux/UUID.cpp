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
    IAUX_EXPECT_TRUE(iaUUID::isUUID(L"0000-0000-0000-0001"));
    IAUX_EXPECT_TRUE(iaUUID::isUUID(L"DEAD-BEEF-CAFE-BABE"));
    IAUX_EXPECT_TRUE(iaUUID::isUUID(L"dead-beef-cafe-babe"));
    IAUX_EXPECT_FALSE(iaUUID::isUUID(L""));
    IAUX_EXPECT_FALSE(iaUUID::isUUID(L"not_a_uuid"));
    IAUX_EXPECT_FALSE(iaUUID::isUUID(L"deadbeef"));
    IAUX_EXPECT_FALSE(iaUUID::isUUID(L"a"));
    IAUX_EXPECT_FALSE(iaUUID::isUUID(L"0x0123456789abcdef")); // old format is no longer supported
    IAUX_EXPECT_FALSE(iaUUID::isUUID(L"0123456789abcdef"));
    IAUX_EXPECT_FALSE(iaUUID::isUUID(L"0123-4567-89ab-cdef0"));
    IAUX_EXPECT_FALSE(iaUUID::isUUID(L"0123-4567-89ab-cde"));
    IAUX_EXPECT_FALSE(iaUUID::isUUID(L"0123-4567-89ab-cdeg"));
    IAUX_EXPECT_FALSE(iaUUID::isUUID(L"01234-567-89ab-cdef"));

    // round-trip
    iaUUID orig(0x0123456789abcdefULL);
    iaString str = orig.toString();
    IAUX_EXPECT_EQUAL(str, L"0123-4567-89ab-cdef");

    iaUUID parsed(str);
    IAUX_EXPECT_EQUAL(parsed, orig);

    // upper case input is accepted
    IAUX_EXPECT_EQUAL(static_cast<uint64>(iaUUID(iaString(L"DEAD-BEEF-CAFE-BABE"))), 0xDEADBEEFCAFEBABEULL);
    IAUX_EXPECT_EQUAL(static_cast<uint64>(iaUUID(iaString(L"ffff-ffff-ffff-ffff"))), 0xFFFFFFFFFFFFFFFFULL);
    IAUX_EXPECT_EQUAL(static_cast<uint64>(iaUUID(iaString(L"0000-0000-0000-0000"))), 0ULL);

    // leading zeros are written out
    IAUX_EXPECT_EQUAL(iaUUID(0x1ULL).toString(), L"0000-0000-0000-0001");
    IAUX_EXPECT_EQUAL(iaUUID(0xFFFFFFFFFFFFFFFFULL).toString(), L"ffff-ffff-ffff-ffff");

    // Non-UUID string hashes deterministically
    iaUUID hashed1(iaString(L"my_asset_name"));
    iaUUID hashed2(iaString(L"my_asset_name"));
    iaUUID hashed3(iaString(L"other_asset_name"));
    IAUX_EXPECT_TRUE(hashed1.isValid());
    IAUX_EXPECT_EQUAL(hashed1, hashed2);
    IAUX_EXPECT_TRUE(hashed1 != hashed3);

    // short hex like strings are names, not ids
    IAUX_EXPECT_EQUAL(static_cast<uint64>(iaUUID(iaString(L"a"))), static_cast<uint64>(iaString(L"a").getHashValue()));
}

IAUX_TEST(UUIDTests, StreamAndUnorderedMap)
{
    iaUUID id1(0x000000000000000aULL);
    iaUUID id2(0x000000000000000bULL);

    std::wstringstream ss;
    ss << id1;
    IAUX_EXPECT_EQUAL(ss.str(), std::wstring(L"0000-0000-0000-000a"));

    std::wstringstream ssVec;
    std::vector<iaUUID> vec = {id1, id2};
    ssVec << vec;
    IAUX_EXPECT_EQUAL(ssVec.str(), std::wstring(L"0000-0000-0000-000a,0000-0000-0000-000b"));

    std::unordered_map<iaUUID, int> map;
    map[id1] = 10;
    map[id2] = 20;
    IAUX_EXPECT_EQUAL(map[id1], 10);
    IAUX_EXPECT_EQUAL(map[id2], 20);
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
