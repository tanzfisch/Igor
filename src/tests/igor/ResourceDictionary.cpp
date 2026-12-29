#include <iaux/test/iaTest.h>

#include <igor/resources/iResourceDictionary.h>

#include <cstdio>
using namespace igor;

IAUX_TEST(ResourceDictionaryTests, AddAndLookup)
{
    iResourceDictionary dictionary;

    const iResourceID a = dictionary.addResource("textures/a.png", "a");
    const iResourceID b = dictionary.addResource("textures/b.png");
    IAUX_EXPECT_TRUE(a.isValid());
    IAUX_EXPECT_TRUE(b.isValid());
    IAUX_EXPECT_TRUE(a != b);

    IAUX_EXPECT_EQUAL(dictionary.getFilename(a), "textures/a.png");
    IAUX_EXPECT_EQUAL(dictionary.getFilename(b), "textures/b.png");
    IAUX_EXPECT_EQUAL(dictionary.getAlias(a), "a");
    IAUX_EXPECT_EQUAL(dictionary.getAlias(b), "");

    // "a" looks like hex, it must still be treated as an alias and not as an id
    IAUX_EXPECT_TRUE(dictionary.getResource("a") == a);
    IAUX_EXPECT_TRUE(dictionary.getResource("textures/a.png") == a);
    IAUX_EXPECT_TRUE(dictionary.getResource("textures/b.png") == b);
    IAUX_EXPECT_FALSE(dictionary.getResource("unknown").isValid());
    IAUX_EXPECT_FALSE(dictionary.getResource("").isValid());

    const iResourceID unknown;
    IAUX_EXPECT_EQUAL(dictionary.getFilename(unknown), "");
    IAUX_EXPECT_EQUAL(dictionary.getAlias(unknown), "");
}

IAUX_TEST(ResourceDictionaryTests, SetAliasAndRemove)
{
    iResourceDictionary dictionary;
    const iResourceID a = dictionary.addResource("textures/a.png", "a");
    const iResourceID b = dictionary.addResource("textures/b.png", "b");

    dictionary.setAlias(a, "alpha");
    IAUX_EXPECT_EQUAL(dictionary.getAlias(a), "alpha");
    IAUX_EXPECT_TRUE(dictionary.getResource("alpha") == a);
    IAUX_EXPECT_FALSE(dictionary.getResource("a").isValid());

    // alias already used by another resource: unchanged
    dictionary.setAlias(b, "alpha");
    IAUX_EXPECT_EQUAL(dictionary.getAlias(b), "b");
    IAUX_EXPECT_TRUE(dictionary.getResource("alpha") == a);

    // same alias again: unchanged
    dictionary.setAlias(a, "alpha");
    IAUX_EXPECT_EQUAL(dictionary.getAlias(a), "alpha");

    // clearing the alias
    dictionary.setAlias(a, "");
    IAUX_EXPECT_EQUAL(dictionary.getAlias(a), "");
    IAUX_EXPECT_FALSE(dictionary.getResource("alpha").isValid());

    dictionary.removeResource(b);
    IAUX_EXPECT_EQUAL(dictionary.getFilename(b), "");
    IAUX_EXPECT_FALSE(dictionary.getResource("b").isValid());
    IAUX_EXPECT_FALSE(dictionary.getResource("textures/b.png").isValid());
    IAUX_EXPECT_EQUAL(dictionary.getFilename(a), "textures/a.png");

    dictionary.removeResource(b); // already removed: does nothing
    dictionary.removeResource(iResourceID(IGOR_INVALID_ID));

    dictionary.clear();
    IAUX_EXPECT_EQUAL(dictionary.getFilename(a), "");
}

IAUX_TEST(ResourceDictionaryTests, WriteAndRead)
{
    const iaString filename = "/tmp/igorTest_resource_dictionary.json";

    iResourceDictionary dictionary;
    const iResourceID a = dictionary.addResource("textures/a.png", "a");
    const iResourceID b = dictionary.addResource("textures/b.png");
    IAUX_EXPECT_TRUE(dictionary.write(filename));

    iResourceDictionary loaded;
    IAUX_EXPECT_TRUE(loaded.read(filename));
    IAUX_EXPECT_EQUAL(loaded.getFilename(a), "textures/a.png");
    IAUX_EXPECT_EQUAL(loaded.getFilename(b), "textures/b.png");
    IAUX_EXPECT_EQUAL(loaded.getAlias(a), "a");
    IAUX_EXPECT_TRUE(loaded.getResource("a") == a);
    IAUX_EXPECT_TRUE(loaded.getResource("textures/b.png") == b);

    std::remove("/tmp/igorTest_resource_dictionary.json");

    // writing without a valid path fails
    IAUX_EXPECT_FALSE(dictionary.write("/nonexistent_dir_igor7/dict.json"));
}
