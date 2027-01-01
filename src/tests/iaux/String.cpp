#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <sstream>
#include <iaux/data/iaString.h>
using namespace iaux;

#include <unordered_map>
#include <clocale>
#include <string>

IAUX_TEST(StringTests, Initial)
{
    iaString string;

    IAUX_EXPECT_EQUAL(string.isEmpty(), true);
    IAUX_EXPECT_EQUAL(string.getLength(), 0);
}

IAUX_TEST(StringTests, SingleChar)
{
    iaString string('!');

    IAUX_EXPECT_EQUAL(string.isEmpty(), false);
    IAUX_EXPECT_EQUAL(string.getLength(), 1);
    IAUX_EXPECT_EQUAL(string, '!');
}

IAUX_TEST(StringTests, SingleWChar)
{
    iaString string(L'!');

    IAUX_EXPECT_EQUAL(string.isEmpty(), false);
    IAUX_EXPECT_EQUAL(string.getLength(), 1);
    IAUX_EXPECT_EQUAL(string, L'!');
}

IAUX_TEST(StringTests, Assignment)
{
    iaString string(L"FooBar");
    iaString string2 = string;
    iaString string3(string);

    IAUX_EXPECT_EQUAL(string.isEmpty(), false);
    IAUX_EXPECT_EQUAL(string.getLength(), 6);
    IAUX_EXPECT_EQUAL(string, L"FooBar");
    IAUX_EXPECT_EQUAL(string2, L"FooBar");
    IAUX_EXPECT_EQUAL(string3, L"FooBar");
    IAUX_EXPECT_EQUAL(string2, string);
}

IAUX_TEST(StringTests, ToLower)
{
    iaString string = iaString::toLower(L"FooBar!124");

    IAUX_EXPECT_EQUAL(string.isEmpty(), false);
    IAUX_EXPECT_EQUAL(string.getLength(), 10);
    IAUX_EXPECT_EQUAL(string, L"foobar!124");
}

IAUX_TEST(StringTests, ToUpper)
{
    iaString string = iaString::toUpper(L"FooBar!124");

    IAUX_EXPECT_EQUAL(string.isEmpty(), false);
    IAUX_EXPECT_EQUAL(string.getLength(), 10);
    IAUX_EXPECT_EQUAL(string, L"FOOBAR!124");
}

IAUX_TEST(StringTests, getData)
{
    iaString string(L"FooBar!124こん");
    std::wstring value2(string.getData());
    std::wstring value1 = L"FooBar!124こん";

    IAUX_EXPECT_EQUAL(value1, value2);
}

IAUX_TEST(StringTests, IndexOperator)
{
    iaString string(L"FooBar!124こん");

    string[2] = 'z';
    string[5] = 'Z';

    IAUX_EXPECT_EQUAL(string, L"FozBaZ!124こん");
    IAUX_EXPECT_EQUAL(string[10], L'こ');
}

IAUX_TEST(StringTests, SizeOperator)
{
    iaString string1(L"abc");
    iaString string2(L"def");

    IAUX_EXPECT_TRUE(string1 < string2);
    IAUX_EXPECT_FALSE(string1 > string2);
}

IAUX_TEST(StringTests, FooBar)
{
    iaString string("FooBar");

    IAUX_EXPECT_EQUAL(string.isEmpty(), false);
    IAUX_EXPECT_EQUAL(string.getLength(), 6);
    IAUX_EXPECT_EQUAL(string, "FooBar");
}

IAUX_TEST(StringTests, ToFloat)
{
    IAUX_EXPECT_EQUAL(iaString::toFloat(iaString(L"1.234")), 1.234);
    IAUX_EXPECT_EQUAL(iaString::toFloat(iaString(L"-11.234")), -11.234);
}

IAUX_TEST(StringTests, ToInt)
{
    IAUX_EXPECT_EQUAL(iaString::toInt(L"100"), 100);
    IAUX_EXPECT_EQUAL(iaString::toInt(L"-344"), -344);
}

IAUX_TEST(StringTests, ToUInt)
{
    IAUX_EXPECT_EQUAL(iaString::toUInt(iaString(L"100")), 100);
    IAUX_EXPECT_EQUAL(iaString::toUInt(iaString(L"00344")), 344);

    IAUX_EXPECT_EQUAL(iaString::toUInt(L"0110", 2), 6);
    IAUX_EXPECT_EQUAL(iaString::toUInt(L"0144", 8), 100);

    IAUX_EXPECT_EQUAL(iaString::toUInt(L"9E78", 16), 40568);
    IAUX_EXPECT_EQUAL(iaString::toUInt(L"00FFff", 16), 65535);
    IAUX_EXPECT_EQUAL(iaString::toUInt(L"e75297ed09818a4c", 16), 16668552215174154828ULL);
    
}

IAUX_TEST(StringTests, ToString)
{
    IAUX_EXPECT_EQUAL(iaString::toString(100), L"100");
    IAUX_EXPECT_EQUAL(iaString::toString(100, 2), L"1100100");
    IAUX_EXPECT_EQUAL(iaString::toString(100, 8), L"144");
    IAUX_EXPECT_EQUAL(iaString::toString(100, 16), L"64");
    IAUX_EXPECT_EQUAL(iaString::toString(-100), L"-100");
    IAUX_EXPECT_EQUAL(iaString::toString(-10.23), L"-10.23");
    IAUX_EXPECT_EQUAL(iaString::toString(-10.234567, 3), L"-10.235");
}

IAUX_TEST(StringTests, Match)
{
    IAUX_EXPECT_EQUAL(iaString::matchRegex("FooBar", ""), false);
    IAUX_EXPECT_EQUAL(iaString::matchRegex("FooBar", "FooBar"), true);
    IAUX_EXPECT_EQUAL(iaString::matchRegex("FooBar", "BarFoo"), false);

    IAUX_EXPECT_EQUAL(iaString::matchRegex("FooBar", "(Foo)(.*)"), true);

    IAUX_EXPECT_EQUAL(iaString::matchRegex("FooBar.ompf.back", "(.*)(.ompf.)(.*)"), true);
    IAUX_EXPECT_EQUAL(iaString::matchRegex("FooBar.ompf.back", "(.*)(.ompf)"), false);
    IAUX_EXPECT_EQUAL(iaString::matchRegex("FooBar.ompf", "(.*)(.ompf)"), true);
    IAUX_EXPECT_EQUAL(iaString::matchRegex("crate.ompf", "(.*)(rate.ompf)"), true);
    IAUX_EXPECT_EQUAL(iaString::matchRegex("igor/cat.ompf", "(.*)(rate.ompf)"), false);
    IAUX_EXPECT_EQUAL(iaString::matchRegex("cat.ompf", "(cat.)(.*)"), true);
}

IAUX_TEST(StringTests, Search)
{
    std::vector<iaString> matches;
    iaString::searchRegex(L"foo foobar frubar fuo bar", L"foo", matches);
    IAUX_EXPECT_EQUAL(matches.size(), 2);
}

IAUX_TEST(StringTests, Replace)
{
    iaString dst;
    iaString::replaceRegex("This is foobar.", "foobar", "great", dst);
    IAUX_EXPECT_EQUAL(dst, L"This is great.");
}

IAUX_TEST(StringTests, STDContainer)
{
    std::map<iaString, iaString> map;

    map["foo1"] = "bar1";
    map["foo2"] = "bar2";
    map["foo3"] = "bar3";
    map["foo4"] = "bar4";

    IAUX_EXPECT_EQUAL(map["foo1"], "bar1");
    IAUX_EXPECT_EQUAL(map["foo2"], "bar2");
    IAUX_EXPECT_EQUAL(map["foo3"], "bar3");
    IAUX_EXPECT_EQUAL(map["foo4"], "bar4");

    std::unordered_map<iaString, iaString> unorderedMap;

    unorderedMap["foo1"] = "bar1";
    unorderedMap["foo2"] = "bar2";
    unorderedMap["foo3"] = "bar3";
    unorderedMap["foo4"] = "bar4";

    IAUX_EXPECT_EQUAL(unorderedMap["foo1"], "bar1");
    IAUX_EXPECT_EQUAL(unorderedMap["foo2"], "bar2");
    IAUX_EXPECT_EQUAL(unorderedMap["foo3"], "bar3");
    IAUX_EXPECT_EQUAL(unorderedMap["foo4"], "bar4");
}

IAUX_TEST(StringTests, UTF8Trivial)
{
    iaString string(L"abc123()");

    IAUX_EXPECT_EQUAL(string.getUTF8Size(), 8);
    IAUX_EXPECT_EQUAL(string.getLength(), 8);

    char utf8[8];
    int result = string.getUTF8(utf8, 8);
    IAUX_EXPECT_EQUAL(result, 8);

    iaString string2;
    string2.setUTF8(utf8, 8);

    IAUX_EXPECT_EQUAL(std::wstring(string.getData()), std::wstring(string2.getData()));
    IAUX_EXPECT_EQUAL(string2.getLength(), 8);
}

// we need to switch to full UTF-8 support so we don't have to deal with the wchar differences on windows and linux
/*IAUX_TEST(StringTests, UTF8NonTrivial)
{
    iaString string(L"FooBar!124こん");

    IAUX_EXPECT_EQUAL(string.getUTF8Size(), 16);
    IAUX_EXPECT_EQUAL(string.getLength(), 12);

    char utf8[16];
    int result = string.getUTF8(utf8, 16);
    IAUX_EXPECT_EQUAL(result, 16);

    iaString string2;
    string2.setUTF8(utf8, 16);

    IAUX_EXPECT_EQUAL(std::wstring(string.getData()), std::wstring(string2.getData()));
    IAUX_EXPECT_EQUAL(string.getLength(), 12);
}*/

IAUX_TEST(StringTests, WildcardsToRegEx)
{
    IAUX_EXPECT_EQUAL(iaString::wildcardToRegex("*"), ".*");
    IAUX_EXPECT_EQUAL(iaString::wildcardToRegex("*.foo"), ".*.foo");
    IAUX_EXPECT_EQUAL(iaString::wildcardToRegex("*bar.*"), ".*bar..*");
}

IAUX_TEST(StringTests, WildcardsToRegExMatches)
{
    IAUX_EXPECT_TRUE(iaString::matchRegex("any", iaString::wildcardToRegex("*")));
    IAUX_EXPECT_TRUE(iaString::matchRegex("any.bar.foo", iaString::wildcardToRegex("*.foo")));
    IAUX_EXPECT_TRUE(iaString::matchRegex("anybar.foo", iaString::wildcardToRegex("*bar.*")));
    IAUX_EXPECT_TRUE(iaString::matchRegex("any_.bar.foo", iaString::wildcardToRegex("*bar.*")));
    IAUX_EXPECT_TRUE(iaString::matchRegex("lolNAbar.foo", iaString::wildcardToRegex("lol??bar.f*")));
}

IAUX_TEST(StringTests, ConstructorsWithLengthAndCount)
{
    iaString subC("HelloWorld", 5);
    IAUX_EXPECT_EQUAL(subC, L"Hello");
    IAUX_EXPECT_EQUAL(subC.getLength(), 5);

    iaString subW(L"HelloWorld", 5);
    IAUX_EXPECT_EQUAL(subW, L"Hello");

    iaString repC('x', 4);
    IAUX_EXPECT_EQUAL(repC, L"xxxx");

    iaString repW(L'!', 3);
    IAUX_EXPECT_EQUAL(repW, L"!!!");

    iaString repZero('a', 0);
    IAUX_EXPECT_TRUE(repZero.isEmpty());
}

IAUX_TEST(StringTests, UTF8CharConstructor)
{
    const char *text = "Number of lowest-LOD blocks streamed around the observer along X, Y and Z, at least 1 per axis. Y can be small for mostly flat worlds. The cost grows with X × Y × Z.";
    const wchar_t *expected = L"Number of lowest-LOD blocks streamed around the observer along X, Y and Z, at least 1 per axis. Y can be small for mostly flat worlds. The cost grows with X × Y × Z.";

    for (int i = 0; i < 20; ++i)
    {
        iaString string(text);
        IAUX_EXPECT_EQUAL(string.getLength(), static_cast<int64>(std::wstring(expected).size()));
        IAUX_EXPECT_EQUAL(std::wstring(string.getData()), std::wstring(expected));
    }

    iaString unicode("ä€xyz");
    IAUX_EXPECT_EQUAL(unicode.getLength(), 5);
    IAUX_EXPECT_EQUAL(std::wstring(unicode.getData()), std::wstring(L"ä€xyz"));

    iaString assigned;
    assigned = "Grüße";
    IAUX_EXPECT_EQUAL(assigned.getLength(), 5);
    IAUX_EXPECT_EQUAL(std::wstring(assigned.getData()), std::wstring(L"Grüße"));
}

IAUX_TEST(StringTests, UTF8CharConstructorWithLength)
{
    const char *text = "x × y ← z";
    const int64 prefix = 5;

    iaString substring(text, prefix);
    IAUX_EXPECT_EQUAL(substring.getLength(), 4);
    IAUX_EXPECT_EQUAL(std::wstring(substring.getData()), std::wstring(L"x × "));

    iaString full(text, static_cast<int64>(std::string(text).size()));
    IAUX_EXPECT_EQUAL(full.getLength(), 9);
    IAUX_EXPECT_EQUAL(std::wstring(full.getData()), std::wstring(L"x × y ← z"));
}

IAUX_TEST(StringTests, UTF8CharConstructorIndependentOfLocale)
{
    const std::string previous = setlocale(LC_CTYPE, nullptr);

    for (const char *locale : {"C", "en_NZ.UTF-8"})
    {
        if (setlocale(LC_CTYPE, locale) != nullptr)
        {
            iaString string("Schön €");
            IAUX_EXPECT_EQUAL(string.getLength(), 7);
            IAUX_EXPECT_EQUAL(std::wstring(string.getData()), std::wstring(L"Schön €"));
        }
    }

    setlocale(LC_CTYPE, previous.c_str());
}

IAUX_TEST(StringTests, UTF8CharRoundTrip)
{
    const char *text = "Grüße × 日本";
    iaString string(text);
    char buffer[64] = {};
    int64 written = string.getData(buffer, sizeof(buffer));

    IAUX_EXPECT_TRUE(std::string(buffer) == std::string(text));
    IAUX_EXPECT_EQUAL(written, static_cast<int64>(std::string(text).size() + 1));

    char small[4] = {};
    iaString unicode("ab×");
    written = unicode.getData(small, sizeof(small));
    IAUX_EXPECT_TRUE(std::string(small) == "ab");
    IAUX_EXPECT_EQUAL(written, 3);
}

IAUX_TEST(StringTests, AssignmentOperatorsAndSelfAssign)
{
    iaString s;
    s = iaString(L"Alpha");
    IAUX_EXPECT_EQUAL(s, L"Alpha");

    s = s; // self-assignment
    IAUX_EXPECT_EQUAL(s, L"Alpha");

    s = L"Beta";
    IAUX_EXPECT_EQUAL(s, L"Beta");

    s = "Gamma";
    IAUX_EXPECT_EQUAL(s, L"Gamma");

    s = L'Z';
    IAUX_EXPECT_EQUAL(s, L"Z");

    s = 'q';
    IAUX_EXPECT_EQUAL(s, L"q");
}

IAUX_TEST(StringTests, ConcatenationAndClear)
{
    iaString a(L"Hello");
    iaString b(L" World");
    iaString c = a + b;
    IAUX_EXPECT_EQUAL(c, L"Hello World");

    iaString d = a + L'!';
    IAUX_EXPECT_EQUAL(d, L"Hello!");

    a += b;
    IAUX_EXPECT_EQUAL(a, L"Hello World");
    a += L'!';
    IAUX_EXPECT_EQUAL(a, L"Hello World!");

    // Concatenating empty string
    iaString empty;
    IAUX_EXPECT_EQUAL(a + empty, L"Hello World!");
    IAUX_EXPECT_EQUAL(empty + a, L"Hello World!");

    IAUX_EXPECT_EQUAL(a.getSize(), (a.getLength() + 1) * static_cast<int64>(sizeof(wchar_t)));
    a.clear();
    IAUX_EXPECT_TRUE(a.isEmpty());
    IAUX_EXPECT_EQUAL(a.getLength(), 0);
}

IAUX_TEST(StringTests, EqualityAndHash)
{
    iaString s1(L"Test");
    iaString s2(L"Test");
    iaString s3(L"Other");

    IAUX_EXPECT_TRUE(s1 == s2);
    IAUX_EXPECT_FALSE(s1 != s2);
    IAUX_EXPECT_TRUE(s1 != s3);
    IAUX_EXPECT_TRUE(s1 == L"Test");
    IAUX_EXPECT_TRUE(s1 == "Test");
    IAUX_EXPECT_EQUAL(s1.getHashValue(), s2.getHashValue());
    IAUX_EXPECT_NOT_EQUAL(s1.getHashValue(), s3.getHashValue());
}

IAUX_TEST(StringTests, SubStringInsertRemove)
{
    iaString s(L"Hello World");
    IAUX_EXPECT_EQUAL(s.getSubString(0, 5), L"Hello");
    IAUX_EXPECT_EQUAL(s.getSubString(6), L"World");
    IAUX_EXPECT_EQUAL(s.getSubString(0, 0), L"");

    iaString ins(L"HelloWorld");
    ins.insert(L" ", 5);
    IAUX_EXPECT_EQUAL(ins, L"Hello World");
    ins.insert(L">>", 0);
    IAUX_EXPECT_EQUAL(ins, L">>Hello World");
    ins.insert(L"<<", ins.getLength());
    IAUX_EXPECT_EQUAL(ins, L">>Hello World<<");

    ins.remove(0, 2);
    IAUX_EXPECT_EQUAL(ins, L"Hello World<<");
    ins.remove(11, 2);
    IAUX_EXPECT_EQUAL(ins, L"Hello World");
    ins.remove(5, 6);
    IAUX_EXPECT_EQUAL(ins, L"Hello");
}

IAUX_TEST(StringTests, Split)
{
    std::vector<iaString> tokens;
    iaString csv(L"a,b,,c,");

    csv.split(',', tokens, iaStringSplitMode::Normal);
    IAUX_EXPECT_EQUAL(tokens.size(), static_cast<size_t>(3));
    IAUX_EXPECT_EQUAL(tokens[0], L"a");
    IAUX_EXPECT_EQUAL(tokens[1], L"b");
    IAUX_EXPECT_EQUAL(tokens[2], L"c");

    tokens.clear();
    csv.split(L',', tokens, iaStringSplitMode::RetriveAllEmpties);
    IAUX_EXPECT_EQUAL(tokens.size(), static_cast<size_t>(4));
    IAUX_EXPECT_EQUAL(tokens[0], L"a");
    IAUX_EXPECT_EQUAL(tokens[1], L"b");
    IAUX_EXPECT_EQUAL(tokens[2], L"");
    IAUX_EXPECT_EQUAL(tokens[3], L"c");

    tokens.clear();
    iaString multi(L"one;two:three");
    multi.split(iaString(L";:"), tokens);
    IAUX_EXPECT_EQUAL(tokens.size(), static_cast<size_t>(3));
    IAUX_EXPECT_EQUAL(tokens[0], L"one");
    IAUX_EXPECT_EQUAL(tokens[1], L"two");
    IAUX_EXPECT_EQUAL(tokens[2], L"three");

    tokens.clear();
    iaString empty;
    empty.split(',', tokens);
    IAUX_EXPECT_EQUAL(tokens.size(), static_cast<size_t>(0));
}

IAUX_TEST(StringTests, FindMethods)
{
    iaString s(L"abracadabra");

    IAUX_EXPECT_EQUAL(s.find(L"abra"), 0);
    IAUX_EXPECT_EQUAL(s.find(L"cad"), 4);
    IAUX_EXPECT_EQUAL(s.find(L"xyz"), iaString::INVALID_POSITION);

    IAUX_EXPECT_EQUAL(s.findFirstOf(L'a'), 0);
    IAUX_EXPECT_EQUAL(s.findFirstOf(L'a', 1), 3);
    IAUX_EXPECT_EQUAL(s.findFirstOf(L'z'), iaString::INVALID_POSITION);
    IAUX_EXPECT_EQUAL(s.findFirstOf(L"cd"), 4);
    IAUX_EXPECT_EQUAL(s.findFirstOf(iaString(L"dr"), 3), 6);

    IAUX_EXPECT_EQUAL(s.findFirstNotOf(L'a'), 1);
    IAUX_EXPECT_EQUAL(s.findFirstNotOf(L"ab"), 2);
    IAUX_EXPECT_EQUAL(iaString(L"aaa").findFirstNotOf(L'a'), iaString::INVALID_POSITION);

    IAUX_EXPECT_EQUAL(s.findLastOf(L'a'), 10);
    IAUX_EXPECT_EQUAL(s.findLastOf(L"cd"), 6);
    IAUX_EXPECT_EQUAL(s.findLastOf(L'z'), iaString::INVALID_POSITION);

    IAUX_EXPECT_EQUAL(s.findLastNotOf(L'a'), 9);
    IAUX_EXPECT_EQUAL(s.findLastNotOf(L"a"), 9);
    IAUX_EXPECT_EQUAL(s.findLastNotOf(L"ar"), 8);
    IAUX_EXPECT_EQUAL(s.findLastNotOf(L"abr"), 6);
    IAUX_EXPECT_EQUAL(iaString(L"aaa").findLastNotOf(L'a'), iaString::INVALID_POSITION);
    IAUX_EXPECT_EQUAL(iaString(L"aba").findLastNotOf(L"ab"), iaString::INVALID_POSITION);
}

IAUX_TEST(StringTests, ReverseTrimAlignSnakeCase)
{
    iaString rev(L"abcdef");
    rev.reverse();
    IAUX_EXPECT_EQUAL(rev, L"fedcba");

    iaString single(L"x");
    single.reverse();
    IAUX_EXPECT_EQUAL(single, L"x");

    iaString empty;
    empty.reverse();
    IAUX_EXPECT_TRUE(empty.isEmpty());

    IAUX_EXPECT_EQUAL(iaString::trimLeft(L"   \t\nhello  "), L"hello  ");
    IAUX_EXPECT_EQUAL(iaString::trimRight(L"  hello \t\n  "), L"  hello");
    IAUX_EXPECT_EQUAL(iaString::trim(L"  \t\nhello \r\n "), L"hello");
    IAUX_EXPECT_TRUE(iaString::trimLeft(L"   \t\n").isEmpty());
    IAUX_EXPECT_TRUE(iaString::trimRight(L"   \t\n").isEmpty());
    IAUX_EXPECT_TRUE(iaString::trim(L"   \t\n").isEmpty());
    IAUX_EXPECT_EQUAL(iaString::trimLeft(L"xxxabc", L"x"), L"abc");
    IAUX_EXPECT_EQUAL(iaString::trimRight(L"abcxxx", L"x"), L"abc");

    IAUX_EXPECT_EQUAL(iaString::align(L"hi", 5, iaString::Alignment::Left, L'.'), L"hi...");
    IAUX_EXPECT_EQUAL(iaString::align(L"hi", 5, iaString::Alignment::Right, L'.'), L"...hi");
    IAUX_EXPECT_EQUAL(iaString::align(L"hi", 6, iaString::Alignment::Center, L'.'), L"..hi..");
    IAUX_EXPECT_EQUAL(iaString::align(L"hello", 3, iaString::Alignment::Left), L"hello");

    IAUX_EXPECT_EQUAL(iaString(L"Hello World").toSnakeCase(), L"hello_world");
    IAUX_EXPECT_EQUAL(iaString(L"simple").toSnakeCase(), L"simple");
}

IAUX_TEST(StringTests, ConversionsAndFormatting)
{
    IAUX_EXPECT_TRUE(iaString::toStdString(iaString(L"Hello")) == "Hello");
    IAUX_EXPECT_TRUE(iaString::toStdString(iaString()) == "");

    char buf[16] = {0};
    iaString ascii(L"Test123");
    int64 written = ascii.getData(buf, sizeof(buf));
    IAUX_EXPECT_EQUAL(written, 8);
    IAUX_EXPECT_TRUE(std::string(buf) == "Test123");

    IAUX_EXPECT_TRUE(iaString::toBool(L"true"));
    IAUX_EXPECT_TRUE(iaString::toBool(L"TRUE"));
    IAUX_EXPECT_TRUE(iaString::toBool(L"1"));
    IAUX_EXPECT_TRUE(iaString::toBool(L"on"));
    IAUX_EXPECT_FALSE(iaString::toBool(L"off"));
    IAUX_EXPECT_FALSE(iaString::toBool(L"false"));
    IAUX_EXPECT_FALSE(iaString::toBool(L"0"));
    IAUX_EXPECT_FALSE(iaString::toBool(L"invalid"));
    IAUX_EXPECT_FALSE(iaString::toBool(L""));

    // Units
    IAUX_EXPECT_EQUAL(iaString::toStringUnits(500), L"500");
    IAUX_EXPECT_EQUAL(iaString::toStringUnits(3000), L"3k");
    IAUX_EXPECT_EQUAL(iaString::toStringUnits(3000000), L"3M");
    IAUX_EXPECT_EQUAL(iaString::toStringUnits(3000000000LL), L"3G");
    IAUX_EXPECT_EQUAL(iaString::toStringUnits(3000000000000LL), L"3T");

    // Float32 / Float64 precision & zero
    IAUX_EXPECT_EQUAL(iaString::toString(0.0f), L"0");
    IAUX_EXPECT_EQUAL(iaString::toString(0.0), L"0");
    IAUX_EXPECT_EQUAL(iaString::toString(static_cast<uint64>(0)), L"0");
    IAUX_EXPECT_EQUAL(iaString::toString(static_cast<int32>(0)), L"0");
    IAUX_EXPECT_EQUAL(iaString::toString(static_cast<uint32>(255), 16), L"ff");

    // Round-trip high precision float64
    const float64 pi = 3.141592653589793;
    IAUX_EXPECT_NEAR(iaString::toFloat(iaString::toString(pi)), pi, 1e-14);

    // Vector toString / toVector
    iaVector2d v2;
    iaString::toVector(L"1.5, -2.5", v2);
    IAUX_EXPECT_NEAR(v2._x, 1.5, 0.000001);
    IAUX_EXPECT_NEAR(v2._y, -2.5, 0.000001);

    iaVector3d v3;
    iaString::toVector(L"1.0, 2.0, 3.0", v3);
    IAUX_EXPECT_NEAR(v3._x, 1.0, 0.000001);
    IAUX_EXPECT_NEAR(v3._y, 2.0, 0.000001);
    IAUX_EXPECT_NEAR(v3._z, 3.0, 0.000001);

    iaVector4d v4;
    iaString::toVector(L"1.0, 2.0, 3.0, 4.0", v4);
    IAUX_EXPECT_NEAR(v4._x, 1.0, 0.000001);
    IAUX_EXPECT_NEAR(v4._y, 2.0, 0.000001);
    IAUX_EXPECT_NEAR(v4._z, 3.0, 0.000001);
    IAUX_EXPECT_NEAR(v4._w, 4.0, 0.000001);

    IAUX_EXPECT_FALSE(iaString::toString(v2).isEmpty());
    IAUX_EXPECT_FALSE(iaString::toString(v3).isEmpty());
    IAUX_EXPECT_FALSE(iaString::toString(v4).isEmpty());
    IAUX_EXPECT_FALSE(iaString::toString(iaQuaterniond()).isEmpty());

    // Stream operators
    std::wstringstream ss;
    ss << iaString(L"abc");
    IAUX_EXPECT_EQUAL(ss.str(), std::wstring(L"abc"));

    std::wstringstream ssVec;
    std::vector<iaString> list = {L"a", L"b"};
    ssVec << list;
    IAUX_EXPECT_FALSE(ssVec.str().empty());
}
