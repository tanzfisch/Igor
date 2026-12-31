#include <iaux/test/iaTest.h>

#include <igor/entities/components/iCircleComponent.h>
#include <igor/entities/components/iSphereComponent.h>
#include <igor/entities/components/iVelocityComponent.h>
#include <igor/entities/iEntitySystemModule.h>
#include <igor/entities/iEntityView.h>
#include <igor/system/iTimer.h>

using namespace igor;

namespace
{
    // flushQueues is private, explicit instantiation lets us take its address
    struct EntityViewTestFlushQueues
    {
        typedef void (iEntityScene::*type)();
        friend type getEntityViewTestAccess(EntityViewTestFlushQueues);
    };

    template <typename Tag, typename Tag::type Member>
    struct EntityViewTestAccess
    {
        friend typename Tag::type getEntityViewTestAccess(Tag)
        {
            return Member;
        }
    };

    template struct EntityViewTestAccess<EntityViewTestFlushQueues, &iEntityScene::flushQueues>;
}

IAUX_TEST(EntityViewTests, Name)
{
    iEntityView unnamed;
    IAUX_EXPECT_TRUE(unnamed.getName().isEmpty());

    iEntityView named("circles");
    IAUX_EXPECT_EQUAL(named.getName(), "circles");
}

IAUX_TEST(EntityViewTests, EmptyViewHasNoEntities)
{
    iEntityView view("empty");
    IAUX_EXPECT_TRUE(view.getEntities().empty());
    IAUX_EXPECT_TRUE(view.getInactiveEntities().empty());
}

IAUX_TEST(EntityViewTests, Compatibility)
{
    const bool createdTimer = !iTimer::isInstantiated();
    if (createdTimer)
    {
        iTimer::createInstance();
    }
    const bool createdModule = !iEntitySystemModule::isInstantiated();
    if (createdModule)
    {
        iEntitySystemModule::createInstance();
    }

    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("entity_view_test", iEntitySceneID::getInvalid(), false);

    iEntityPtr circle = scene->createEntity("circle");
    circle->addComponent(new iCircleComponent(1.0));

    iEntityPtr circleAndVelocity = scene->createEntity("circleAndVelocity");
    circleAndVelocity->addComponent(new iCircleComponent(1.0));
    circleAndVelocity->addComponent(new iVelocityComponent());

    iEntityPtr sphere = scene->createEntity("sphere");
    sphere->addComponent(new iSphereComponent(1.0));

    iEntityView view("circles");
    view.registerType<iCircleComponent>();

    // component masks only update once the scene processes its queue
    (scene->*getEntityViewTestAccess(EntityViewTestFlushQueues()))();

    IAUX_EXPECT_TRUE(view.checkCompatibility(circle));
    IAUX_EXPECT_TRUE(view.checkCompatibility(circleAndVelocity));
    IAUX_EXPECT_FALSE(view.checkCompatibility(sphere));

    iEntityView both("circles with velocity");
    both.registerType<iCircleComponent>();
    both.registerType<iVelocityComponent>();

    IAUX_EXPECT_FALSE(both.checkCompatibility(circle));
    IAUX_EXPECT_TRUE(both.checkCompatibility(circleAndVelocity));
    IAUX_EXPECT_FALSE(both.checkCompatibility(sphere));

    iEntitySystemModule::getInstance().destroyScene(scene->getID());

    if (createdModule)
    {
        iEntitySystemModule::destroyInstance();
    }
    if (createdTimer)
    {
        iTimer::destroyInstance();
    }
}
