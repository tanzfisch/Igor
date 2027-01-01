#include <iaux/test/iaTest.h>

#include <igor/renderer/iRenderStateSet.h>
#include <igor/renderer/buffers/iBufferLayout.h>
#include <igor/resources/mesh/iMeshBuffers.h>

#include <igor/renderer/iRenderer.h>
#include <igor/renderer/shaders/iShaderProgram.h>
#include <igor/renderer/buffers/iVertexArray.h>
#include <igor/resources/mesh/iMesh.h>
#include <igor/resources/shader/iShader.h>

using namespace igor;

IAUX_TEST(RenderStateSetTests, DefaultsAndSetGet)
{
    iRenderStateSet states;
    IAUX_EXPECT_TRUE(states.getRenderState(iRenderState::DepthTest) == iRenderStateValue::On);
    IAUX_EXPECT_TRUE(states.getRenderState(iRenderState::DepthMask) == iRenderStateValue::On);
    IAUX_EXPECT_TRUE(states.getRenderState(iRenderState::Blend) == iRenderStateValue::Off);
    IAUX_EXPECT_TRUE(states.getRenderState(iRenderState::CullFace) == iRenderStateValue::On);
    IAUX_EXPECT_TRUE(states.getRenderState(iRenderState::Wireframe) == iRenderStateValue::Off);
    IAUX_EXPECT_TRUE(states.getRenderState(iRenderState::DepthFunc) == iRenderStateValue::Less);
    IAUX_EXPECT_TRUE(states.getRenderState(iRenderState::CullFaceFunc) == iRenderStateValue::Back);
    IAUX_EXPECT_TRUE(states.getRenderState(iRenderState::Instanced) == iRenderStateValue::Off);
    IAUX_EXPECT_TRUE(states.getRenderState(iRenderState::InstancedFunc) == iRenderStateValue::PositionOrientationInstancing);

    states.setRenderState(iRenderState::Blend, iRenderStateValue::On);
    IAUX_EXPECT_TRUE(states.getRenderState(iRenderState::Blend) == iRenderStateValue::On);
    // other states are not affected
    IAUX_EXPECT_TRUE(states.getRenderState(iRenderState::DepthTest) == iRenderStateValue::On);

    states.setRenderState(iRenderState::DepthFunc, iRenderStateValue::LessOrEqual);
    IAUX_EXPECT_TRUE(states.getRenderState(iRenderState::DepthFunc) == iRenderStateValue::LessOrEqual);

    states.setRenderState(iRenderState::CullFaceFunc, iRenderStateValue::Front);
    IAUX_EXPECT_TRUE(states.getRenderState(iRenderState::CullFaceFunc) == iRenderStateValue::Front);

    states.setRenderState(iRenderState::Wireframe, iRenderStateValue::On);
    IAUX_EXPECT_TRUE(states.getRenderState(iRenderState::Wireframe) == iRenderStateValue::On);

    states.setRenderState(iRenderState::DepthMask, iRenderStateValue::Off);
    IAUX_EXPECT_TRUE(states.getRenderState(iRenderState::DepthMask) == iRenderStateValue::Off);

    states.setRenderState(iRenderState::DepthTest, iRenderStateValue::Off);
    IAUX_EXPECT_TRUE(states.getRenderState(iRenderState::DepthTest) == iRenderStateValue::Off);

    states.setRenderState(iRenderState::CullFace, iRenderStateValue::Off);
    IAUX_EXPECT_TRUE(states.getRenderState(iRenderState::CullFace) == iRenderStateValue::Off);

    states.setRenderState(iRenderState::Instanced, iRenderStateValue::On);
    IAUX_EXPECT_TRUE(states.getRenderState(iRenderState::Instanced) == iRenderStateValue::On);
}

IAUX_TEST(BufferLayoutTests, Entries)
{
    iBufferLayoutEntry entry;
    // default entry is uninitialized apart from what the default constructor does

    iBufferLayoutEntry position(iShaderDataType::Float3);
    IAUX_EXPECT_TRUE(position._type == iShaderDataType::Float3);
    IAUX_EXPECT_EQUAL(position._size, 12);
    IAUX_EXPECT_EQUAL(position._offset, 0);
    IAUX_EXPECT_FALSE(position._normalized);
    IAUX_EXPECT_EQUAL(position.getComponentCount(), 3);

    iBufferLayoutEntry color(iShaderDataType::Float4, true);
    IAUX_EXPECT_TRUE(color._normalized);
    IAUX_EXPECT_EQUAL(color._size, 16);
    IAUX_EXPECT_EQUAL(color.getComponentCount(), 4);

    IAUX_EXPECT_EQUAL(iBufferLayoutEntry(iShaderDataType::Float).getComponentCount(), 1);
    IAUX_EXPECT_EQUAL(iBufferLayoutEntry(iShaderDataType::Float2).getComponentCount(), 2);
    IAUX_EXPECT_EQUAL(iBufferLayoutEntry(iShaderDataType::Float2)._size, 8);
    IAUX_EXPECT_EQUAL(iBufferLayoutEntry(iShaderDataType::Int)._size, 4);
    IAUX_EXPECT_EQUAL(iBufferLayoutEntry(iShaderDataType::Int2)._size, 8);
    IAUX_EXPECT_EQUAL(iBufferLayoutEntry(iShaderDataType::Int3)._size, 12);
    IAUX_EXPECT_EQUAL(iBufferLayoutEntry(iShaderDataType::Int4)._size, 16);
    IAUX_EXPECT_EQUAL(iBufferLayoutEntry(iShaderDataType::Int3).getComponentCount(), 3);
    IAUX_EXPECT_EQUAL(iBufferLayoutEntry(iShaderDataType::Boolean)._size, 1);
    IAUX_EXPECT_EQUAL(iBufferLayoutEntry(iShaderDataType::Boolean).getComponentCount(), 1);
    IAUX_EXPECT_EQUAL(iBufferLayoutEntry(iShaderDataType::Matrix3x3)._size, 36);
    IAUX_EXPECT_EQUAL(iBufferLayoutEntry(iShaderDataType::Matrix3x3).getComponentCount(), 3);
    IAUX_EXPECT_EQUAL(iBufferLayoutEntry(iShaderDataType::Matrix4x4)._size, 64);
    IAUX_EXPECT_EQUAL(iBufferLayoutEntry(iShaderDataType::Matrix4x4).getComponentCount(), 4);
}

IAUX_TEST(BufferLayoutTests, Layout)
{
    iBufferLayout empty;
    IAUX_EXPECT_EQUAL(empty.getStride(), 0);
    IAUX_EXPECT_TRUE(empty.getElements().empty());

    iBufferLayout layout;
    layout.addElement(iBufferLayoutEntry(iShaderDataType::Float3));
    IAUX_EXPECT_EQUAL(layout.getStride(), 12);
    layout.addElement(iBufferLayoutEntry(iShaderDataType::Float2));
    layout.addElement(iBufferLayoutEntry(iShaderDataType::Float4));
    IAUX_EXPECT_EQUAL(layout.getStride(), 12 + 8 + 16);

    const auto &elements = layout.getElements();
    IAUX_EXPECT_EQUAL(elements.size(), 3);
    IAUX_EXPECT_EQUAL(elements[0]._offset, 0);
    IAUX_EXPECT_EQUAL(elements[1]._offset, 12);
    IAUX_EXPECT_EQUAL(elements[2]._offset, 20);
    IAUX_EXPECT_TRUE(elements[1]._type == iShaderDataType::Float2);

    iBufferLayout fromVector({iBufferLayoutEntry(iShaderDataType::Float3), iBufferLayoutEntry(iShaderDataType::Int)});
    IAUX_EXPECT_EQUAL(fromVector.getStride(), 16);
    IAUX_EXPECT_EQUAL(fromVector.getElements().size(), 2);
    IAUX_EXPECT_EQUAL(fromVector.getElements()[1]._offset, 12);
}

IAUX_TEST(MeshBuffersTests, DefaultsAndSetters)
{
    iMeshBuffers buffers;
    IAUX_EXPECT_EQUAL(iMeshBuffers::INVALID_BUFFER_ID, 0);
    IAUX_EXPECT_EQUAL(buffers.getVertexArrayObject(), 0);
    IAUX_EXPECT_EQUAL(buffers.getIndexBufferObject(), 0);
    IAUX_EXPECT_EQUAL(buffers.getVertexBufferObject(), 0);
    IAUX_EXPECT_EQUAL(buffers.getIndexesCount(), 0);
    IAUX_EXPECT_EQUAL(buffers.getVertexCount(), 0);
    IAUX_EXPECT_EQUAL(buffers.getTrianglesCount(), 0);
    IAUX_EXPECT_FALSE(buffers.isReady());

    buffers.setVertexArrayObject(1);
    buffers.setIndexBufferObject(2);
    buffers.setVertexBufferObject(3);
    buffers.setIndexesCount(6);
    buffers.setVertexCount(4);
    buffers.setTrianglesCount(2);
    buffers.setReady();

    IAUX_EXPECT_EQUAL(buffers.getVertexArrayObject(), 1);
    IAUX_EXPECT_EQUAL(buffers.getIndexBufferObject(), 2);
    IAUX_EXPECT_EQUAL(buffers.getVertexBufferObject(), 3);
    IAUX_EXPECT_EQUAL(buffers.getIndexesCount(), 6);
    IAUX_EXPECT_EQUAL(buffers.getVertexCount(), 4);
    IAUX_EXPECT_EQUAL(buffers.getTrianglesCount(), 2);
    IAUX_EXPECT_TRUE(buffers.isReady());

    buffers.setReady(false);
    IAUX_EXPECT_FALSE(buffers.isReady());
}

IAUX_TEST(RenderResourceTests, ShaderProgramWithoutRendering)
{
    iShaderProgramPtr program = iShaderProgram::create();
    IAUX_EXPECT_FALSE(program->isValid());

    IAUX_EXPECT_TRUE(program->addSource("void main() { gl_Position = vec4(0.0); }", iShaderObjectType::Vertex, "vertex"));
    IAUX_EXPECT_TRUE(program->addSource("void main() {}", iShaderObjectType::Fragment, "fragment"));
    program->compile();

    IAUX_EXPECT_TRUE(program->isValid());
    IAUX_EXPECT_EQUAL(program->getShaderSources().size(), (size_t)2);
    if (program->getShaderSources().size() == 2)
    {
        IAUX_EXPECT_TRUE(program->getShaderSources()[0]._type == iShaderObjectType::Vertex);
        IAUX_EXPECT_TRUE(program->getShaderSources()[1]._type == iShaderObjectType::Fragment);
        IAUX_EXPECT_TRUE(program->getShaderSources()[0]._filename == iaux::iaString("vertex"));
    }

    iShaderProgramPtr empty = iShaderProgram::create();
    empty->compile();
    IAUX_EXPECT_FALSE(empty->isValid());

    program->hasUniformLocation("uniformValue");
}

IAUX_TEST(RenderResourceTests, MeshBuffersWithoutRendering)
{
    const uint32 indices[3] = {0, 1, 2};
    const float32 vertices[9] = {0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f};
    const iBufferLayout layout({iBufferLayoutEntry(iShaderDataType::Float3)});

    iMeshPtr mesh = iMesh::create();
    mesh->setIndexCount(3);
    mesh->setVertexCount(3);
    mesh->setData(indices, sizeof(indices), vertices, sizeof(vertices), layout, true);

    iVertexArrayPtr vertexArray = mesh->getVertexArray();
    IAUX_EXPECT_TRUE(vertexArray != nullptr);
    if (vertexArray != nullptr)
    {
        IAUX_EXPECT_EQUAL(vertexArray->getVertexCount(), 3u);
        IAUX_EXPECT_EQUAL(vertexArray->getIndexCount(), 3u);
    }
    IAUX_EXPECT_TRUE(mesh->hasRawData());

    iVertexBufferPtr vertexBuffer = iVertexBuffer::create(sizeof(vertices));
    vertexBuffer->setLayout(layout);
    vertexBuffer->setData(sizeof(vertices), vertices);
    IAUX_EXPECT_TRUE(vertexBuffer->isDynamic());
    IAUX_EXPECT_EQUAL(vertexBuffer->getBufferSize(), (uint32)sizeof(vertices));

    iIndexBufferPtr indexBuffer = iIndexBuffer::create(3);
    indexBuffer->setData(sizeof(indices), indices);
    IAUX_EXPECT_TRUE(indexBuffer->isDynamic());
    IAUX_EXPECT_EQUAL(indexBuffer->getIndexCount(), 3u);
}

IAUX_TEST(RenderResourceTests, RenderTargetsWithoutRendering)
{
    const bool createdRenderer = !iRenderer::isInstantiated();
    if (createdRenderer)
    {
        iRenderer::createInstance();
    }

    iRenderer &renderer = iRenderer::getInstance();
    const iRenderTargetID first = renderer.createRenderTarget(16, 16, iColorFormat::RGBA, iRenderTargetType::ToRenderBuffer, true);
    const iRenderTargetID second = renderer.createRenderTarget(16, 16, iColorFormat::RGBA, iRenderTargetType::ToRenderBuffer, false);

    IAUX_EXPECT_TRUE(first != DEFAULT_RENDER_TARGET);
    IAUX_EXPECT_TRUE(second != DEFAULT_RENDER_TARGET);
    IAUX_EXPECT_TRUE(first != second);

    renderer.destroyRenderTarget(first);
    renderer.destroyRenderTarget(second);

    if (createdRenderer)
    {
        iRenderer::destroyInstance();
    }
}
