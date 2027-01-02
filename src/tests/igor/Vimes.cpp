// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <iaux/test/iaTest.h>

#include <vimes/iVimes.h>

#include <igor/resources/mesh/iMeshBuilder.h>
using namespace igor;

#include <cmath>
#include <vector>

namespace
{
    iMeshPtr buildCubeMesh(float32 halfSize,
                           const iaVector3f &offset = iaVector3f(0.0f, 0.0f, 0.0f),
                           bool flipFirstTri = false,
                           bool omitTopFace = false,
                           bool flipFirstNormal = false,
                           bool mirrorUVs = false,
                           bool mirrorOnlyFirstFaceUVs = false,
                           bool addNonManifoldFin = false,
                           bool addDegenerateTri = false)
    {
        iMeshBuilder mb;
        mb.setKeepRawData(true);
        mb.setJoinVertices(false);

        struct FaceDef
        {
            iaVector3f _v[4];
            iaVector3f _n;
        };

        const float32 s = halfSize;
        const FaceDef faces[6] = {
            {{iaVector3f(-s, -s, s), iaVector3f(s, -s, s), iaVector3f(s, s, s), iaVector3f(-s, s, s)}, iaVector3f(0, 0, 1)},
            {{iaVector3f(s, -s, -s), iaVector3f(-s, -s, -s), iaVector3f(-s, s, -s), iaVector3f(s, s, -s)}, iaVector3f(0, 0, -1)},
            {{iaVector3f(s, -s, s), iaVector3f(s, -s, -s), iaVector3f(s, s, -s), iaVector3f(s, s, s)}, iaVector3f(1, 0, 0)},
            {{iaVector3f(-s, -s, -s), iaVector3f(-s, -s, s), iaVector3f(-s, s, s), iaVector3f(-s, s, -s)}, iaVector3f(-1, 0, 0)},
            {{iaVector3f(-s, s, s), iaVector3f(s, s, s), iaVector3f(s, s, -s), iaVector3f(-s, s, -s)}, iaVector3f(0, 1, 0)},
            {{iaVector3f(-s, -s, -s), iaVector3f(s, -s, -s), iaVector3f(s, -s, s), iaVector3f(-s, -s, s)}, iaVector3f(0, -1, 0)}};

        const iaVector2f normalUV[4] = {
            iaVector2f(0.0f, 1.0f),
            iaVector2f(1.0f, 1.0f),
            iaVector2f(1.0f, 0.0f),
            iaVector2f(0.0f, 0.0f)};

        const iaVector2f mirroredUV[4] = {
            iaVector2f(1.0f, 1.0f),
            iaVector2f(0.0f, 1.0f),
            iaVector2f(0.0f, 0.0f),
            iaVector2f(1.0f, 0.0f)};

        const int faceCount = omitTopFace ? 5 : 6;
        for (int f = 0; f < faceCount; ++f)
        {
            if (omitTopFace && f == 4)
            {
                continue;
            }
            const bool useMirror = mirrorUVs || (mirrorOnlyFirstFaceUVs && f == 0);
            const iaVector2f *uvs = useMirror ? mirroredUV : normalUV;

            uint32 idx[4];
            for (int k = 0; k < 4; ++k)
            {
                idx[k] = mb.addVertex(faces[f]._v[k] + offset);
                iaVector3f n = faces[f]._n;
                if (flipFirstNormal && f == 0 && k == 0)
                {
                    n = n * -1.0f;
                }
                mb.setNormal(idx[k], n);
                mb.setTexCoord(idx[k], uvs[k], 0);
            }

            if (flipFirstTri && f == 0)
            {
                mb.addTriangle(idx[0], idx[2], idx[1], 0);
            }
            else
            {
                mb.addTriangle(idx[0], idx[1], idx[2], 0);
            }
            mb.addTriangle(idx[0], idx[2], idx[3], 0);
        }

        if (addNonManifoldFin)
        {
            uint32 a = mb.addVertex(iaVector3f(-s, -s, s) + offset);
            uint32 b = mb.addVertex(iaVector3f(s, -s, s) + offset);
            uint32 c = mb.addVertex(iaVector3f(0.0f, -s * 2.0f, s * 2.0f) + offset);
            mb.setNormal(a, iaVector3f(0, 0, 1));
            mb.setNormal(b, iaVector3f(0, 0, 1));
            mb.setNormal(c, iaVector3f(0, 0, 1));
            mb.setTexCoord(a, iaVector2f(0, 1), 0);
            mb.setTexCoord(b, iaVector2f(1, 1), 0);
            mb.setTexCoord(c, iaVector2f(0.5f, 0), 0);
            mb.addTriangle(a, b, c, 0);
        }

        if (addDegenerateTri)
        {
            uint32 a = mb.addVertex(iaVector3f(0, 0, 0) + offset);
            uint32 b = mb.addVertex(iaVector3f(0.1f, 0, 0) + offset);
            uint32 c = mb.addVertex(iaVector3f(0.2f, 0, 0) + offset);
            mb.setNormal(a, iaVector3f(0, 1, 0));
            mb.setNormal(b, iaVector3f(0, 1, 0));
            mb.setNormal(c, iaVector3f(0, 1, 0));
            mb.setTexCoord(a, iaVector2f(0, 1), 0);
            mb.setTexCoord(b, iaVector2f(0.5f, 1), 0);
            mb.setTexCoord(c, iaVector2f(1, 1), 0);
            mb.addTriangle(a, b, c, 0);
        }

        return mb.createMesh();
    }

    iMeshPtr buildTorusMesh(float32 majorRadius, float32 minorRadius, uint32 majorSegs, uint32 minorSegs, bool flipOneFace = false)
    {
        iMeshBuilder mb;
        mb.setKeepRawData(true);
        mb.setJoinVertices(false);

        const float64 twoPi = 2.0 * M_PI;
        std::vector<uint32> verts(majorSegs * minorSegs);

        for (uint32 i = 0; i < majorSegs; ++i)
        {
            const float64 u = twoPi * static_cast<float64>(i) / majorSegs;
            const float64 cu = std::cos(u);
            const float64 su = std::sin(u);

            for (uint32 j = 0; j < minorSegs; ++j)
            {
                const float64 v = twoPi * static_cast<float64>(j) / minorSegs;
                const float64 cv = std::cos(v);
                const float64 sv = std::sin(v);

                const float64 r = majorRadius + minorRadius * cv;
                const iaVector3f pos(static_cast<float32>(r * cu),
                                     static_cast<float32>(minorRadius * sv),
                                     static_cast<float32>(r * su));
                const iaVector3f norm(static_cast<float32>(cv * cu),
                                      static_cast<float32>(sv),
                                      static_cast<float32>(cv * su));

                const uint32 idx = mb.addVertex(pos);
                mb.setNormal(idx, norm);
                verts[i * minorSegs + j] = idx;
            }
        }

        bool flipped = false;
        for (uint32 i = 0; i < majorSegs; ++i)
        {
            const uint32 ni = (i + 1) % majorSegs;
            for (uint32 j = 0; j < minorSegs; ++j)
            {
                const uint32 nj = (j + 1) % minorSegs;
                const uint32 v00 = verts[i * minorSegs + j];
                const uint32 v10 = verts[ni * minorSegs + j];
                const uint32 v11 = verts[ni * minorSegs + nj];
                const uint32 v01 = verts[i * minorSegs + nj];

                if (flipOneFace && !flipped)
                {
                    mb.addTriangle(v00, v10, v11, 0);
                    flipped = true;
                }
                else
                {
                    mb.addTriangle(v00, v11, v10, 0);
                }
                mb.addTriangle(v00, v01, v11, 0);
            }
        }

        return mb.createMesh();
    }

    iMeshPtr buildTubeMesh(float32 radius, float32 height, uint32 segments, bool inward = false)
    {
        iMeshBuilder mb;
        mb.setKeepRawData(true);
        mb.setJoinVertices(false);

        const float64 twoPi = 2.0 * M_PI;
        std::vector<uint32> bottom(segments);
        std::vector<uint32> top(segments);

        for (uint32 i = 0; i < segments; ++i)
        {
            const float64 a = twoPi * static_cast<float64>(i) / segments;
            const float32 ca = static_cast<float32>(std::cos(a));
            const float32 sa = static_cast<float32>(std::sin(a));
            const iaVector3f n(ca, 0.0f, sa);

            bottom[i] = mb.addVertex(iaVector3f(radius * ca, -height * 0.5f, radius * sa));
            mb.setNormal(bottom[i], inward ? n * -1.0f : n);

            top[i] = mb.addVertex(iaVector3f(radius * ca, height * 0.5f, radius * sa));
            mb.setNormal(top[i], inward ? n * -1.0f : n);
        }

        for (uint32 i = 0; i < segments; ++i)
        {
            const uint32 ni = (i + 1) % segments;
            if (inward)
            {
                mb.addTriangle(bottom[i], bottom[ni], top[ni], 0);
                mb.addTriangle(bottom[i], top[ni], top[i], 0);
            }
            else
            {
                mb.addTriangle(bottom[i], top[ni], bottom[ni], 0);
                mb.addTriangle(bottom[i], top[i], top[ni], 0);
            }
        }

        return mb.createMesh();
    }

    iMeshPtr buildTwoCubesMesh(float32 halfSize, float32 gapMeters)
    {
        iMeshBuilder mb;
        mb.setKeepRawData(true);
        mb.setJoinVertices(false);

        auto addCube = [&](const iaVector3f &offset)
        {
            const float32 s = halfSize;
            struct FaceDef
            {
                iaVector3f _v[4];
                iaVector3f _n;
            };
            const FaceDef faces[6] = {
                {{iaVector3f(-s, -s, s), iaVector3f(s, -s, s), iaVector3f(s, s, s), iaVector3f(-s, s, s)}, iaVector3f(0, 0, 1)},
                {{iaVector3f(s, -s, -s), iaVector3f(-s, -s, -s), iaVector3f(-s, s, -s), iaVector3f(s, s, -s)}, iaVector3f(0, 0, -1)},
                {{iaVector3f(s, -s, s), iaVector3f(s, -s, -s), iaVector3f(s, s, -s), iaVector3f(s, s, s)}, iaVector3f(1, 0, 0)},
                {{iaVector3f(-s, -s, -s), iaVector3f(-s, -s, s), iaVector3f(-s, s, s), iaVector3f(-s, s, -s)}, iaVector3f(-1, 0, 0)},
                {{iaVector3f(-s, s, s), iaVector3f(s, s, s), iaVector3f(s, s, -s), iaVector3f(-s, s, -s)}, iaVector3f(0, 1, 0)},
                {{iaVector3f(-s, -s, -s), iaVector3f(s, -s, -s), iaVector3f(s, -s, s), iaVector3f(-s, -s, s)}, iaVector3f(0, -1, 0)}};

            for (int f = 0; f < 6; ++f)
            {
                uint32 idx[4];
                for (int k = 0; k < 4; ++k)
                {
                    idx[k] = mb.addVertex(faces[f]._v[k] + offset);
                    mb.setNormal(idx[k], faces[f]._n);
                }
                mb.addTriangle(idx[0], idx[1], idx[2], 0);
                mb.addTriangle(idx[0], idx[2], idx[3], 0);
            }
        };

        addCube(iaVector3f(0.0f, 0.0f, 0.0f));
        addCube(iaVector3f(halfSize * 2.0f + gapMeters, 0.0f, 0.0f));
        return mb.createMesh();
    }
}

IAUX_TEST(VimesTests, CleanCubePasses)
{
    iMeshPtr cube = buildCubeMesh(0.5f);
    iVimesReport report = iVimes::inspectMesh(cube, "clean_cube");

    IAUX_EXPECT_EQUAL(report._parts.size(), static_cast<size_t>(1));
    IAUX_EXPECT_EQUAL(report.getErrorCount(), 0U);
    IAUX_EXPECT_EQUAL(report.getWarningCount(), 0U);
    IAUX_EXPECT_TRUE(report.isClean(true));
}

IAUX_TEST(VimesTests, CleanTorusPasses)
{
    iMeshPtr torus = buildTorusMesh(1.0f, 0.3f, 24, 16, false);
    iVimesReport report = iVimes::inspectMesh(torus, "clean_torus");

    IAUX_EXPECT_EQUAL(report.getErrorCount(), 0U);
    IAUX_EXPECT_EQUAL(report.getWarningCount(), 0U);
    IAUX_EXPECT_TRUE(report.isClean(true));
}

IAUX_TEST(VimesTests, CleanTubeHasNoInwardFaces)
{
    iMeshPtr tube = buildTubeMesh(0.5f, 2.0f, 24, false);
    iVimesReport report = iVimes::inspectMesh(tube, "clean_tube");

    IAUX_EXPECT_FALSE(report.hasFinding(iVimesCheckID::InwardFaces));
    IAUX_EXPECT_FALSE(report.hasFinding(iVimesCheckID::NormalWindingMismatch));
    IAUX_EXPECT_TRUE(report.hasFinding(iVimesCheckID::OpenEdges));
    IAUX_EXPECT_EQUAL(report.getErrorCount(), 0U);
}

IAUX_TEST(VimesTests, FlippedTriangleOnCubeDetected)
{
    iMeshPtr cube = buildCubeMesh(0.5f, iaVector3f(), true);
    iVimesReport report = iVimes::inspectMesh(cube, "flipped_cube");

    IAUX_EXPECT_TRUE(report.hasFinding(iVimesCheckID::InwardFaces));
    IAUX_EXPECT_TRUE(report.hasFinding(iVimesCheckID::NormalWindingMismatch));
    IAUX_EXPECT_FALSE(report.isClean());
}

IAUX_TEST(VimesTests, FlippedFaceOnTorusDetected)
{
    iMeshPtr torus = buildTorusMesh(1.0f, 0.3f, 24, 16, true);
    iVimesReport report = iVimes::inspectMesh(torus, "flipped_torus");

    IAUX_EXPECT_TRUE(report.hasFinding(iVimesCheckID::InwardFaces));
    IAUX_EXPECT_FALSE(report.isClean());
}

IAUX_TEST(VimesTests, InwardTubeDetected)
{
    iMeshPtr tube = buildTubeMesh(0.5f, 2.0f, 24, true);
    iVimesReport report = iVimes::inspectMesh(tube, "inward_tube");

    IAUX_EXPECT_TRUE(report.hasFinding(iVimesCheckID::InwardFaces));
    IAUX_EXPECT_FALSE(report.isClean());
}

IAUX_TEST(VimesTests, NormalWindingMismatchDetected)
{
    iMeshPtr cube = buildCubeMesh(0.5f, iaVector3f(), false, false, true);
    iVimesReport report = iVimes::inspectMesh(cube, "bad_normal_cube");

    IAUX_EXPECT_TRUE(report.hasFinding(iVimesCheckID::NormalWindingMismatch));
    IAUX_EXPECT_FALSE(report.hasFinding(iVimesCheckID::InwardFaces));
}

IAUX_TEST(VimesTests, OpenBoxDetected)
{
    iMeshPtr box = buildCubeMesh(0.5f, iaVector3f(), false, true);
    iVimesReport report = iVimes::inspectMesh(box, "open_box");

    IAUX_EXPECT_TRUE(report.hasFinding(iVimesCheckID::OpenEdges));
    IAUX_EXPECT_FALSE(report.isClean(true));
}

IAUX_TEST(VimesTests, NonManifoldEdgeDetected)
{
    iMeshPtr mesh = buildCubeMesh(0.5f, iaVector3f(), false, false, false, false, false, true);
    iVimesReport report = iVimes::inspectMesh(mesh, "non_manifold_cube");

    IAUX_EXPECT_TRUE(report.hasFinding(iVimesCheckID::NonManifoldEdges));
    IAUX_EXPECT_FALSE(report.isClean());
}

IAUX_TEST(VimesTests, DegenerateTriangleDetected)
{
    iMeshPtr mesh = buildCubeMesh(0.5f, iaVector3f(), false, false, false, false, false, false, true);
    iVimesReport report = iVimes::inspectMesh(mesh, "degenerate_cube");

    IAUX_EXPECT_TRUE(report.hasFinding(iVimesCheckID::DegenerateTriangles));
}

IAUX_TEST(VimesTests, FloatingPartThresholdAboveAndBelow)
{
    iMeshPtr pair10mm = buildTwoCubesMesh(0.5f, 0.010f);

    iVimesConfig strictCfg;
    strictCfg._floatingPartGapThresholdMm = 5.0;
    iVimesReport reportStrict = iVimes::inspectMesh(pair10mm, "floating_pair", strictCfg);
    IAUX_EXPECT_TRUE(reportStrict.hasFinding(iVimesCheckID::FloatingParts));

    iVimesConfig looseCfg;
    looseCfg._floatingPartGapThresholdMm = 15.0;
    iVimesReport reportLoose = iVimes::inspectMesh(pair10mm, "floating_pair", looseCfg);
    IAUX_EXPECT_FALSE(reportLoose.hasFinding(iVimesCheckID::FloatingParts));
    IAUX_EXPECT_TRUE(reportLoose.isClean(true));
}

IAUX_TEST(VimesTests, MirroredUVsDetected)
{
    iMeshPtr mirrored = buildCubeMesh(0.5f, iaVector3f(), false, false, false, true);
    iVimesReport reportAll = iVimes::inspectMesh(mirrored, "mirrored_cube");
    IAUX_EXPECT_TRUE(reportAll.hasFinding(iVimesCheckID::MirroredUVs));

    iMeshPtr mixed = buildCubeMesh(0.5f, iaVector3f(), false, false, false, false, true);
    iVimesConfig mixedCfg;
    mixedCfg._uvMirrorMode = iVimesUVMirrorMode::MixedOnly;
    iVimesReport reportMixed = iVimes::inspectMesh(mixed, "mixed_uv_cube", mixedCfg);
    IAUX_EXPECT_TRUE(reportMixed.hasFinding(iVimesCheckID::MirroredUVs));
}

IAUX_TEST(VimesTests, SidecarSuppressesAllowedExceptionsAndConfigParses)
{
    iMeshPtr box = buildCubeMesh(0.5f, iaVector3f(), false, true);

    iVimesSidecar sidecar;
    iaString err;
    const bool loadedSidecar = sidecar.loadFromJsonString(
        R"({"exceptions":[{"check":"open_edges","part":"decal_box","reason":"intentionally open"}]})",
        &err);
    IAUX_EXPECT_TRUE(loadedSidecar);

    iVimesReport report = iVimes::inspectMesh(box, "decal_box", iVimesConfig(), sidecar);
    IAUX_EXPECT_EQUAL(report.getWarningCount(), 0U);
    IAUX_EXPECT_EQUAL(report.getSuppressedCount(), 1U);
    IAUX_EXPECT_TRUE(report.isClean(true));

    iVimesConfig cfg;
    const bool loadedCfg = cfg.loadFromJsonString(
        R"({"failOnWarnings":true,"floatingPartGapThresholdMm":12.5,"checks":{"open_edges":{"enabled":false}}})",
        &err);
    IAUX_EXPECT_TRUE(loadedCfg);
    IAUX_EXPECT_TRUE(cfg._failOnWarnings);
    IAUX_EXPECT_FALSE(cfg.isCheckEnabled(iVimesCheckID::OpenEdges));

    const std::string jsonOut = report.toJson(true);
    IAUX_EXPECT_TRUE(jsonOut.find("\"clean\": true") != std::string::npos);
    const std::string textOut = report.formatText();
    IAUX_EXPECT_TRUE(textOut.find("SUPPRESSED") != std::string::npos);
}
