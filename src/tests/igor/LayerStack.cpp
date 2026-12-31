#include <iaux/test/iaTest.h>

#include <igor/layers/iLayer.h>
#include <igor/layers/iLayerStack.h>

using namespace igor;

IAUX_TEST(LayerStackTests, EmptyStack)
{
    iLayerStack stack;
    IAUX_EXPECT_TRUE(stack.getStack().empty());
}

IAUX_TEST(LayerStackTests, AddLayers)
{
    iLayerStack stack;
    iLayer *a = new iLayer(nullptr, "a");
    iLayer *b = new iLayer(nullptr, "b");
    iLayer *c = new iLayer(nullptr, "c");

    stack.addLayer(a);
    stack.addLayer(b);
    stack.addLayer(c);

    IAUX_EXPECT_EQUAL(stack.getStack().size(), 3);
    IAUX_EXPECT_TRUE(stack.getStack()[0] == a);
    IAUX_EXPECT_TRUE(stack.getStack()[1] == b);
    IAUX_EXPECT_TRUE(stack.getStack()[2] == c);

    stack.clear();
    IAUX_EXPECT_TRUE(stack.getStack().empty());
}

IAUX_TEST(LayerStackTests, RemoveLayer)
{
    iLayerStack stack;
    iLayer *a = new iLayer(nullptr, "a");
    iLayer *b = new iLayer(nullptr, "b");
    iLayer *c = new iLayer(nullptr, "c");

    stack.addLayer(a);
    stack.addLayer(b);
    stack.addLayer(c);

    stack.removeLayer(b);
    IAUX_EXPECT_EQUAL(stack.getStack().size(), 2);
    IAUX_EXPECT_TRUE(stack.getStack()[0] == a);
    IAUX_EXPECT_TRUE(stack.getStack()[1] == c);

    // ownership is back with the caller
    IAUX_EXPECT_EQUAL(b->getName(), "b");
    delete b;

    stack.removeLayer(a);
    IAUX_EXPECT_EQUAL(stack.getStack().size(), 1);
    IAUX_EXPECT_TRUE(stack.getStack()[0] == c);
    delete a;

    stack.clear();
    IAUX_EXPECT_TRUE(stack.getStack().empty());
}

IAUX_TEST(LayerStackTests, ClearAndReuse)
{
    iLayerStack stack;
    stack.addLayer(new iLayer(nullptr, "a"));
    stack.addLayer(new iLayer(nullptr, "b"));
    stack.clear();
    IAUX_EXPECT_TRUE(stack.getStack().empty());

    iLayer *c = new iLayer(nullptr, "c");
    stack.addLayer(c);
    IAUX_EXPECT_EQUAL(stack.getStack().size(), 1);
    IAUX_EXPECT_TRUE(stack.getStack()[0] == c);

    stack.clear();
}
