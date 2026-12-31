#include <iaux/test/iaTest.h>

#include <igor/ui/actions/context/iEntityActionContext.h>

using namespace igor;

IAUX_TEST(EntityActionContextTests, SceneAndEntities)
{
    const iEntitySceneID sceneID;
    const iEntityID a;
    const iEntityID b;
    const iEntityID c;

    iEntityActionContext context(sceneID, {a, b, c});

    IAUX_EXPECT_TRUE(context.getSceneID() == sceneID);
    IAUX_EXPECT_EQUAL(context.getEntities().size(), 3);
    IAUX_EXPECT_TRUE(context.getEntities()[0] == a);
    IAUX_EXPECT_TRUE(context.getEntities()[1] == b);
    IAUX_EXPECT_TRUE(context.getEntities()[2] == c);
}

IAUX_TEST(EntityActionContextTests, EmptyEntityList)
{
    const iEntitySceneID sceneID;
    iEntityActionContext context(sceneID, {});

    IAUX_EXPECT_TRUE(context.getSceneID() == sceneID);
    IAUX_EXPECT_TRUE(context.getEntities().empty());

    iActionContext *base = &context;
    IAUX_EXPECT_TRUE(base != nullptr);
}
