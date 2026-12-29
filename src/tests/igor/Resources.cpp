#include <iaux/test/iaTest.h>

#include <igor/igor.h>
#include <igor/resources/animation/iAnimation.h>
#include <igor/resources/animation/iClip.h>
#include <igor/resources/config/iConfig.h>
#include <igor/resources/iResourceManager.h>
#include <igor/resources/sprite/iSprite.h>

#include <cstdio>
using namespace igor;

// creates the modules needed to create resources, without starting the whole engine
static void ensureResourceModules()
{
    if (!iConfig::isInstantiated())
    {
        iConfig::createInstance();
    }
    if (!iResourceManager::isInstantiated())
    {
        iResourceManager::createInstance();
    }
}

static iAnimationPtr loadAnimation(float64 start, float64 stop)
{
    iaKeyFrameGraphVector3d translate;
    translate.setValue(start, iaVector3d(0.0, 0.0, 0.0));
    translate.setValue(stop, iaVector3d(10.0, 0.0, 0.0));

    iParameters parameters({{IGOR_RESOURCE_PARAM_TYPE, IGOR_RESOURCE_ANIMATION},
                            {IGOR_RESOURCE_PARAM_GENERATE, true},
                            {"translateAnimation", translate}});
    return iResourceManager::getInstance().loadResource<iAnimation>(parameters);
}

IAUX_TEST(ResourceTests, Animation)
{
    ensureResourceModules();

    iAnimationPtr animation = loadAnimation(1.0, 3.0);
    IAUX_EXPECT_TRUE(animation != nullptr);
    if (animation == nullptr)
    {
        return;
    }

    IAUX_EXPECT_TRUE(animation->isProcessed());
    IAUX_EXPECT_TRUE(animation->isValid());
    IAUX_EXPECT_EQUAL(animation->getType(), IGOR_RESOURCE_ANIMATION);
    IAUX_EXPECT_TRUE(animation->getID().isValid());
    IAUX_EXPECT_TRUE(animation->getParameters().hasParameter("translateAnimation"));

    IAUX_EXPECT_TRUE(animation->hasTranslateAnimation());
    IAUX_EXPECT_FALSE(animation->hasRotateAnimation());
    IAUX_EXPECT_FALSE(animation->hasScaleAnimation());
    IAUX_EXPECT_FALSE(animation->hasFrameIndexAnimation());

    IAUX_EXPECT_NEAR(animation->getTranslate(1.0)._x, 0.0, 1e-9);
    IAUX_EXPECT_NEAR(animation->getTranslate(2.0)._x, 5.0, 1e-9);
    IAUX_EXPECT_NEAR(animation->getTranslate(3.0)._x, 10.0, 1e-9);

    IAUX_EXPECT_NEAR(animation->getStart().getSeconds(), 1.0, 1e-9);
    IAUX_EXPECT_NEAR(animation->getStop().getSeconds(), 3.0, 1e-9);

    IAUX_EXPECT_FALSE(animation->getInfo().isEmpty());
    IAUX_EXPECT_TRUE(animation->getSource().isEmpty());
    IAUX_EXPECT_TRUE(animation->getCacheMode() == iResourceCacheMode::Cache || animation->getCacheMode() == iResourceCacheMode::Free);

    // lookup by id
    IAUX_EXPECT_TRUE(iResourceManager::getInstance().getResource(animation->getID()) == animation);
}

IAUX_TEST(ResourceTests, ExtractID)
{
    ensureResourceModules();

    iResourceID id;
    const iResourceID given;
    iParameters withID({{"id", given}});
    IAUX_EXPECT_TRUE(iResource::extractID(withID, id));
    IAUX_EXPECT_TRUE(id == given);

    iParameters generated({{IGOR_RESOURCE_PARAM_GENERATE, true}});
    IAUX_EXPECT_TRUE(iResource::extractID(generated, id));

    iParameters nothing;
    IAUX_EXPECT_FALSE(iResource::extractID(nothing, id));

    iParameters withSource({{IGOR_RESOURCE_PARAM_SOURCE, iaString("some/file.png")}});
    IAUX_EXPECT_TRUE(iResource::extractID(withSource, id));
    IAUX_EXPECT_TRUE(id.isValid());

    // same source gives the same id
    iResourceID again;
    IAUX_EXPECT_TRUE(iResource::extractID(withSource, again));
    IAUX_EXPECT_TRUE(id == again);
}

IAUX_TEST(SpriteTests, CreateEmptySprite)
{
    ensureResourceModules();

    iSpritePtr sprite = iResourceManager::getInstance().createResource<iSprite>();
    IAUX_EXPECT_TRUE(sprite != nullptr);
    if (sprite == nullptr)
    {
        return;
    }

    IAUX_EXPECT_EQUAL(sprite->getType(), IGOR_RESOURCE_SPRITE);
    IAUX_EXPECT_TRUE(sprite->isValid());
    IAUX_EXPECT_TRUE(sprite->isProcessed());

    // a new sprite has one default frame covering the whole texture
    IAUX_EXPECT_EQUAL(sprite->getFrameCount(), 1);
    if (sprite->getFrameCount() > 0)
    {
        const iSprite::iFrame &frame = sprite->getFrame(0);
        IAUX_EXPECT_EQUAL(frame._rect._x, 0.0f);
        IAUX_EXPECT_EQUAL(frame._rect._y, 0.0f);
        IAUX_EXPECT_EQUAL(frame._rect._width, 1.0f);
        IAUX_EXPECT_EQUAL(frame._rect._height, 1.0f);
        IAUX_EXPECT_EQUAL(frame._pivot._x, 0.5f);
        IAUX_EXPECT_EQUAL(frame._pivot._y, 0.5f);
        IAUX_EXPECT_FALSE(frame._pixel);
    }

    IAUX_EXPECT_TRUE(sprite->getTexture() == nullptr);
    sprite->setTexture(nullptr);
    IAUX_EXPECT_TRUE(sprite->getTexture() == nullptr);

    // Note: getFrame() with an index out of range triggers con_assert (iSprite.cpp:61). Not tested.
}

IAUX_TEST(ClipTests, DefaultsAndFlags)
{
    iClipPtr clip = iClip::createClip();
    IAUX_EXPECT_TRUE(clip != nullptr);
    IAUX_EXPECT_TRUE(clip->getAnimations().empty());
    IAUX_EXPECT_TRUE(clip->isLooped());
    IAUX_EXPECT_FALSE(clip->hasRandomStart());
    IAUX_EXPECT_TRUE(clip->getEasingFunction() == iaEasing::iaEasingFunction::Linear);

    clip->setLooped(false);
    IAUX_EXPECT_FALSE(clip->isLooped());
    clip->setRandomStart(true);
    IAUX_EXPECT_TRUE(clip->hasRandomStart());
    clip->setEasingFunction(iaEasing::iaEasingFunction::InQuad);
    IAUX_EXPECT_TRUE(clip->getEasingFunction() == iaEasing::iaEasingFunction::InQuad);

    iClipPtr custom = iClip::createClip({}, false, true, iaEasing::iaEasingFunction::OutCubic);
    IAUX_EXPECT_FALSE(custom->isLooped());
    IAUX_EXPECT_TRUE(custom->hasRandomStart());
    IAUX_EXPECT_TRUE(custom->getEasingFunction() == iaEasing::iaEasingFunction::OutCubic);
}

IAUX_TEST(ClipTests, AnimationsAndTime)
{
    ensureResourceModules();

    iAnimationPtr a = loadAnimation(1.0, 3.0);
    iAnimationPtr b = loadAnimation(2.0, 5.0);
    IAUX_EXPECT_TRUE(a != nullptr && b != nullptr);
    if (a == nullptr || b == nullptr)
    {
        return;
    }

    iClipPtr clip = iClip::createClip({a});
    IAUX_EXPECT_EQUAL(clip->getAnimations().size(), 1);

    clip->addAnimation(b);
    IAUX_EXPECT_EQUAL(clip->getAnimations().size(), 2);

    // adding the same animation again is ignored
    clip->addAnimation(b);
    IAUX_EXPECT_EQUAL(clip->getAnimations().size(), 2);

    // clip spans from the earliest start to the latest stop
    IAUX_EXPECT_NEAR(clip->getStart().getSeconds(), 1.0, 1e-9);
    IAUX_EXPECT_NEAR(clip->getStop().getSeconds(), 5.0, 1e-9);
    IAUX_EXPECT_NEAR(clip->getDuration().getSeconds(), 4.0, 1e-9);

    const iaTime zero;
    IAUX_EXPECT_NEAR(clip->getNormalizedTime(zero, iaTime::fromSeconds(0.5)), 0.0, 1e-9);
    IAUX_EXPECT_NEAR(clip->getNormalizedTime(zero, iaTime::fromSeconds(1.0)), 0.0, 1e-9);
    IAUX_EXPECT_NEAR(clip->getNormalizedTime(zero, iaTime::fromSeconds(3.0)), 0.5, 1e-9);
    IAUX_EXPECT_NEAR(clip->getNormalizedTime(zero, iaTime::fromSeconds(5.0)), 1.0, 1e-9);
    IAUX_EXPECT_NEAR(clip->getNormalizedTime(zero, iaTime::fromSeconds(9.0)), 1.0, 1e-9);

    // start time offset
    IAUX_EXPECT_NEAR(clip->getNormalizedTime(iaTime::fromSeconds(10.0), iaTime::fromSeconds(13.0)), 0.5, 1e-9);

    // easing
    clip->setEasingFunction(iaEasing::iaEasingFunction::InQuad);
    IAUX_EXPECT_NEAR(clip->getNormalizedTime(zero, iaTime::fromSeconds(3.0)), 0.25, 1e-9);

    clip->removeAnimation(b);
    IAUX_EXPECT_EQUAL(clip->getAnimations().size(), 1);
    IAUX_EXPECT_NEAR(clip->getStop().getSeconds(), 3.0, 1e-9);
    IAUX_EXPECT_NEAR(clip->getDuration().getSeconds(), 2.0, 1e-9);

    clip->removeAnimation(b); // not in clip: does nothing
    IAUX_EXPECT_EQUAL(clip->getAnimations().size(), 1);

    // Note: addAnimation(nullptr) triggers con_assert (iClip.cpp). Not tested.
}

IAUX_TEST(ConfigTests, DefaultsAndSetGet)
{
    ensureResourceModules();
    iConfig &config = iConfig::getInstance();

    IAUX_EXPECT_TRUE(config.hasValue("igor.logLevel"));
    IAUX_EXPECT_FALSE(config.hasValue("igor.doesNotExist"));
    IAUX_EXPECT_EQUAL(config.getValue("igor.doesNotExist"), "");
    IAUX_EXPECT_EQUAL(config.getValueAsInt("igor.doesNotExist"), 0);
    IAUX_EXPECT_EQUAL(config.getValueAsFloat("igor.doesNotExist"), 0.0);
    IAUX_EXPECT_TRUE(config.getValueAsArray("igor.doesNotExist").empty());

    config.setValue("test.string", "hello");
    IAUX_EXPECT_TRUE(config.hasValue("test.string"));
    IAUX_EXPECT_EQUAL(config.getValue("test.string"), "hello");

    config.setValue("test.string", "changed");
    IAUX_EXPECT_EQUAL(config.getValue("test.string"), "changed");

    config.setValue("test.int", "-42");
    IAUX_EXPECT_EQUAL(config.getValueAsInt("test.int"), -42);

    config.setValue("test.float", "2.5");
    IAUX_EXPECT_NEAR(config.getValueAsFloat("test.float"), 2.5, 1e-12);

    config.setValue("test.array", std::vector<iaString>{"a", "b", "c"});
    const std::vector<iaString> array = config.getValueAsArray("test.array");
    IAUX_EXPECT_EQUAL(array.size(), 3);
    if (array.size() == 3)
    {
        IAUX_EXPECT_EQUAL(array[0], "a");
        IAUX_EXPECT_EQUAL(array[2], "c");
    }
    // getValue returns the first entry of an array
    IAUX_EXPECT_EQUAL(config.getValue("test.array"), "a");

    // a single value is an array of one
    IAUX_EXPECT_EQUAL(config.getValueAsArray("test.string").size(), 1);
}

IAUX_TEST(ConfigTests, WriteAndRead)
{
    ensureResourceModules();
    iConfig &config = iConfig::getInstance();

    config.setValue("test.write", "written");
    config.setValue("test.writeArray", std::vector<iaString>{"x", "y"});
    IAUX_EXPECT_TRUE(config.write("/tmp/igorTest_config.json"));

    config.setValue("test.write", "overwritten");
    config.read("/tmp/igorTest_config.json");
    IAUX_EXPECT_EQUAL(config.getValue("test.write"), "written");
    IAUX_EXPECT_EQUAL(config.getValueAsArray("test.writeArray").size(), 2);

    std::remove("/tmp/igorTest_config.json");
}
