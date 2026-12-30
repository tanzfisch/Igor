#include <iaux/test/iaTest.h>

#include <igor/resources/mesh/iMeshBuilder.h>

using namespace igor;

IAUX_TEST(MeshBuilderTests, JoinedVertexKeepsAccumulatedNormal)
{
    iMeshBuilder builder;
    uint32 a = builder.addVertex(iaVector3f(0, 0, 0));
    uint32 b = builder.addVertex(iaVector3f(1, 0, 0));
    uint32 c = builder.addVertex(iaVector3f(0, 0, 1));
    builder.addTriangle(a, b, c);

    builder.accumulateNormal(a, iaVector3f(0, 2, 0));

    uint32 joined = builder.addVertex(iaVector3f(0, 0, 0));
    IAUX_EXPECT_EQUAL(joined, a);
    IAUX_EXPECT_EQUAL(builder.getVertexCount(), 3);
    IAUX_EXPECT_EQUAL(builder.getNormals().size(), 3);
    if (builder.getNormals().size() != 3)
    {
        return;
    }

    IAUX_EXPECT_NEAR(builder.getNormals()[a]._x, 0.0f, 1e-6);
    IAUX_EXPECT_NEAR(builder.getNormals()[a]._y, 2.0f, 1e-6);
    IAUX_EXPECT_NEAR(builder.getNormals()[a]._z, 0.0f, 1e-6);

    builder.accumulateNormal(joined, iaVector3f(0, 1, 1));
    IAUX_EXPECT_NEAR(builder.getNormals()[a]._x, 0.0f, 1e-6);
    IAUX_EXPECT_NEAR(builder.getNormals()[a]._y, 3.0f, 1e-6);
    IAUX_EXPECT_NEAR(builder.getNormals()[a]._z, 1.0f, 1e-6);

    builder.setNormal(b, iaVector3f(0, 0, -1));
    uint32 joinedB = builder.addVertex(iaVector3f(1, 0, 0));
    IAUX_EXPECT_EQUAL(joinedB, b);
    IAUX_EXPECT_NEAR(builder.getNormals()[b]._x, 0.0f, 1e-6);
    IAUX_EXPECT_NEAR(builder.getNormals()[b]._y, 0.0f, 1e-6);
    IAUX_EXPECT_NEAR(builder.getNormals()[b]._z, -1.0f, 1e-6);
}

IAUX_TEST(MeshBuilderTests, NewVertexAddsZeroNormal)
{
    for (int join = 0; join < 2; ++join)
    {
        iMeshBuilder builder;
        builder.setJoinVertices(join == 1);
        uint32 a = builder.addVertex(iaVector3f(0, 0, 0));
        uint32 b = builder.addVertex(iaVector3f(1, 0, 0));
        IAUX_EXPECT_FALSE(builder.hasNormals());

        builder.setNormal(a, iaVector3f(0, 1, 0));
        builder.setNormal(b, iaVector3f(0, 1, 0));

        uint32 c = builder.addVertex(iaVector3f(0, 0, 1));
        IAUX_EXPECT_EQUAL(builder.getNormals().size(), builder.getVertexCount());
        if (builder.getNormals().size() != 3)
        {
            return;
        }

        IAUX_EXPECT_NEAR(builder.getNormals()[c]._x, 0.0f, 1e-6);
        IAUX_EXPECT_NEAR(builder.getNormals()[c]._y, 0.0f, 1e-6);
        IAUX_EXPECT_NEAR(builder.getNormals()[c]._z, 0.0f, 1e-6);

        builder.normalizeNormals();
        IAUX_EXPECT_NEAR(builder.getNormals()[c]._x, 0.0f, 1e-6);
        IAUX_EXPECT_NEAR(builder.getNormals()[c]._y, 0.0f, 1e-6);
        IAUX_EXPECT_NEAR(builder.getNormals()[c]._z, 0.0f, 1e-6);

        // a vertex added without a normal must not stop calcNormals (#441)
        builder.addTriangle(a, b, c);
        IAUX_EXPECT_TRUE(builder.calcNormals());
    }
}
