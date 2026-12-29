#include <iaux/test/iaTest.h>

#include <igor/entities/components/iCameraComponent.h>
#include <igor/entities/components/iCircleComponent.h>
#include <igor/entities/components/iComponentMap.h>
#include <igor/entities/components/iGlobalBoundaryComponent.h>
#include <igor/entities/components/iLightComponent.h>
#include <igor/entities/components/iSphereComponent.h>
#include <igor/entities/components/iSpriteRenderComponent.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/components/iUserDataComponent.h>
#include <igor/entities/components/iVelocityComponent.h>
#include <igor/entities/iEntitySystemModule.h>
#include <igor/system/iTimer.h>

using namespace igor;

IAUX_TEST(ComponentTests, BaseState)
{
    iCircleComponent circle(1.0);
    IAUX_EXPECT_TRUE(circle.getState() == iEntityComponentState::Unloaded);
    IAUX_EXPECT_TRUE(circle.getID().isValid());
    IAUX_EXPECT_EQUAL(circle.getVersion(), 0);

    iCircleComponent other(1.0);
    IAUX_EXPECT_TRUE(circle.getID() != other.getID());

    circle.increaseVersion();
    circle.increaseVersion();
    IAUX_EXPECT_EQUAL(circle.getVersion(), 2);

    IAUX_EXPECT_EQUAL(iCircleComponent::getTypeName(), "igor_circle_component");
    iEntityComponentPtr instance = iCircleComponent::createInstance();
    IAUX_EXPECT_TRUE(instance != nullptr);
    delete instance;
}

IAUX_TEST(ComponentTests, Circle)
{
    iCircleComponent circle(2.5, iaVector2d(1.0, -1.0));
    IAUX_EXPECT_EQUAL(circle.getRadius(), 2.5);
    IAUX_EXPECT_EQUAL(circle.getOffset()._x, 1.0);
    IAUX_EXPECT_EQUAL(circle.getOffset()._y, -1.0);

    circle.setRadius(4.0);
    IAUX_EXPECT_EQUAL(circle.getRadius(), 4.0);
    IAUX_EXPECT_EQUAL(circle.getVersion(), 1);

    circle.setOffset(iaVector2d(3.0, 4.0));
    IAUX_EXPECT_EQUAL(circle.getOffset()._x, 3.0);
    IAUX_EXPECT_EQUAL(circle.getOffset()._y, 4.0);
    IAUX_EXPECT_EQUAL(circle.getVersion(), 2);

    IAUX_EXPECT_FALSE(circle.getInfo().empty());

    iCircleComponent defaultOffset(1.0);
    IAUX_EXPECT_EQUAL(defaultOffset.getOffset()._x, 0.0);
    IAUX_EXPECT_EQUAL(defaultOffset.getOffset()._y, 0.0);

    iCircleComponent defaultCircle;
    IAUX_EXPECT_EQUAL(defaultCircle.getRadius(), 0.0);
    IAUX_EXPECT_EQUAL(defaultCircle.getOffset()._x, 0.0);
    IAUX_EXPECT_EQUAL(defaultCircle.getOffset()._y, 0.0);
}

IAUX_TEST(ComponentTests, Sphere)
{
    iSphereComponent sphere(2.5, iaVector3d(1.0, -1.0, 2.0));
    IAUX_EXPECT_EQUAL(sphere.getRadius(), 2.5);
    IAUX_EXPECT_EQUAL(sphere.getOffset()._x, 1.0);
    IAUX_EXPECT_EQUAL(sphere.getOffset()._y, -1.0);
    IAUX_EXPECT_EQUAL(sphere.getOffset()._z, 2.0);

    sphere.setRadius(4.0);
    IAUX_EXPECT_EQUAL(sphere.getRadius(), 4.0);
    sphere.setOffset(iaVector3d(3.0, 4.0, 5.0));
    IAUX_EXPECT_EQUAL(sphere.getOffset()._z, 5.0);
    IAUX_EXPECT_EQUAL(sphere.getVersion(), 2);
    IAUX_EXPECT_EQUAL(iSphereComponent::getTypeName(), "igor_sphere_component");
    IAUX_EXPECT_FALSE(sphere.getInfo().empty());

    iSphereComponent defaultOffset(1.0);
    IAUX_EXPECT_EQUAL(defaultOffset.getOffset()._z, 0.0);

    iSphereComponent defaultSphere;
    IAUX_EXPECT_EQUAL(defaultSphere.getRadius(), 0.0);
    IAUX_EXPECT_EQUAL(defaultSphere.getOffset()._x, 0.0);
    IAUX_EXPECT_EQUAL(defaultSphere.getOffset()._y, 0.0);
    IAUX_EXPECT_EQUAL(defaultSphere.getOffset()._z, 0.0);
}

IAUX_TEST(ComponentTests, Velocity)
{
    iVelocityComponent velocity;
    IAUX_EXPECT_EQUAL(velocity.getVelocity()._x, 0.0);
    IAUX_EXPECT_EQUAL(velocity.getAngularVelocity()._z, 0.0);

    iVelocityComponent moving(iaVector3d(1.0, 2.0, 3.0), iaVector3d(4.0, 5.0, 6.0));
    IAUX_EXPECT_EQUAL(moving.getVelocity()._y, 2.0);
    IAUX_EXPECT_EQUAL(moving.getAngularVelocity()._z, 6.0);

    moving.setVelocity(iaVector3d(-1.0, 0.0, 0.0));
    IAUX_EXPECT_EQUAL(moving.getVelocity()._x, -1.0);
    moving.setAngularVelocity(iaVector3d(0.0, -2.0, 0.0));
    IAUX_EXPECT_EQUAL(moving.getAngularVelocity()._y, -2.0);
    IAUX_EXPECT_EQUAL(moving.getVersion(), 2);
    IAUX_EXPECT_EQUAL(iVelocityComponent::getTypeName(), "igor_velocity_component");
    IAUX_EXPECT_EQUAL(moving.getInfo().size(), 2);
}

IAUX_TEST(ComponentTests, GlobalBoundary)
{
    iGlobalBoundaryComponent boundary;
    IAUX_EXPECT_TRUE(boundary.getType() == iGlobalBoundaryType::Normal);

    iGlobalBoundaryComponent repeat(iGlobalBoundaryType::Repeat);
    IAUX_EXPECT_TRUE(repeat.getType() == iGlobalBoundaryType::Repeat);

    repeat.setType(iGlobalBoundaryType::None);
    IAUX_EXPECT_TRUE(repeat.getType() == iGlobalBoundaryType::None);
    IAUX_EXPECT_EQUAL(repeat.getVersion(), 1);
    IAUX_EXPECT_EQUAL(iGlobalBoundaryComponent::getTypeName(), "igor_global_boundary_component");
    IAUX_EXPECT_FALSE(repeat.getInfo().empty());

    iEntityComponentPtr instance = iGlobalBoundaryComponent::createInstance();
    IAUX_EXPECT_TRUE(static_cast<iGlobalBoundaryComponent *>(instance)->getType() == iGlobalBoundaryType::Normal);
    delete instance;
}

IAUX_TEST(ComponentTests, Light)
{
    iLightComponent light;
    IAUX_EXPECT_TRUE(light.getType() == iLightType::Directional);
    IAUX_EXPECT_NEAR(light.getAmbient()._r, 0.7f, 1e-6);
    IAUX_EXPECT_NEAR(light.getDiffuse()._g, 0.9f, 1e-6);
    IAUX_EXPECT_NEAR(light.getSpecular()._b, 1.0f, 1e-6);

    light.setAmbient(iaColor3f(0.1f, 0.2f, 0.3f));
    IAUX_EXPECT_NEAR(light.getAmbient()._r, 0.1f, 1e-6);
    IAUX_EXPECT_NEAR(light.getAmbient()._b, 0.3f, 1e-6);

    light.setDiffuse(0.4f, 0.5f, 0.6f);
    IAUX_EXPECT_NEAR(light.getDiffuse()._g, 0.5f, 1e-6);

    light.setSpecular(iaColor3f(0.7f, 0.8f, 0.9f));
    IAUX_EXPECT_NEAR(light.getSpecular()._r, 0.7f, 1e-6);
    light.setSpecular(0.0f, 0.0f, 0.0f);
    IAUX_EXPECT_NEAR(light.getSpecular()._r, 0.0f, 1e-6);
    light.setAmbient(0.2f, 0.2f, 0.2f);
    IAUX_EXPECT_NEAR(light.getAmbient()._g, 0.2f, 1e-6);
    light.setDiffuse(iaColor3f(1.0f, 0.0f, 0.0f));
    IAUX_EXPECT_NEAR(light.getDiffuse()._r, 1.0f, 1e-6);

    // getters return references, so they can be modified directly
    light.getAmbient()._r = 0.9f;
    IAUX_EXPECT_NEAR(light.getAmbient()._r, 0.9f, 1e-6);

    light.setType(iLightType::Point);
    IAUX_EXPECT_TRUE(light.getType() == iLightType::Point);
    IAUX_EXPECT_EQUAL(light.getVersion(), 7);
    IAUX_EXPECT_EQUAL(iLightComponent::getTypeName(), "igor_light_component");
    IAUX_EXPECT_FALSE(light.getInfo().empty());
}

IAUX_TEST(ComponentTests, Camera)
{
    iCameraComponent camera;
    IAUX_EXPECT_TRUE(camera.getProjectionType() == iProjectionType::Perspective);
    IAUX_EXPECT_EQUAL(camera.getFieldOfView(), 45.0);
    IAUX_EXPECT_EQUAL(camera.getNearPlane(), 1.0);
    IAUX_EXPECT_EQUAL(camera.getFarPlane(), 10000.0);
    IAUX_EXPECT_TRUE(camera.isClearColorActive());
    IAUX_EXPECT_TRUE(camera.isClearDepthActive());
    IAUX_EXPECT_EQUAL(camera.getClearDepth(), 1.0f);
    IAUX_EXPECT_EQUAL(camera.getViewport()._width, 1.0);
    IAUX_EXPECT_EQUAL(camera.getViewport()._height, 1.0);
    IAUX_EXPECT_EQUAL(camera.getLeftOrtho(), -1.0);
    IAUX_EXPECT_EQUAL(camera.getRightOrtho(), 1.0);
    IAUX_EXPECT_EQUAL(camera.getBottomOrtho(), -1.0);
    IAUX_EXPECT_EQUAL(camera.getTopOrtho(), 1.0);

    camera.setViewportRelative(iaRectangled(0.1, 0.2, 0.3, 0.4));
    IAUX_EXPECT_EQUAL(camera.getViewport()._x, 0.1);
    IAUX_EXPECT_EQUAL(camera.getViewport()._y, 0.2);
    IAUX_EXPECT_EQUAL(camera.getViewport()._width, 0.3);
    IAUX_EXPECT_EQUAL(camera.getViewport()._height, 0.4);

    camera.setPerspective(60.0);
    IAUX_EXPECT_EQUAL(camera.getFieldOfView(), 60.0);
    IAUX_EXPECT_TRUE(camera.getProjectionType() == iProjectionType::Perspective);

    camera.setOrthogonal(-2.0f, 2.0f, -3.0f, 3.0f);
    IAUX_EXPECT_TRUE(camera.getProjectionType() == iProjectionType::Orthogonal);
    IAUX_EXPECT_EQUAL(camera.getLeftOrtho(), -2.0);
    IAUX_EXPECT_EQUAL(camera.getRightOrtho(), 2.0);
    IAUX_EXPECT_EQUAL(camera.getBottomOrtho(), -3.0);
    IAUX_EXPECT_EQUAL(camera.getTopOrtho(), 3.0);

    camera.setPerspective(90.0);
    IAUX_EXPECT_TRUE(camera.getProjectionType() == iProjectionType::Perspective);

    camera.setClipPlanes(0.5f, 500.0f);
    IAUX_EXPECT_EQUAL(camera.getNearPlane(), 0.5);
    IAUX_EXPECT_EQUAL(camera.getFarPlane(), 500.0);

    camera.setClearColorActive(false);
    IAUX_EXPECT_FALSE(camera.isClearColorActive());
    camera.setClearDepthActive(false);
    IAUX_EXPECT_FALSE(camera.isClearDepthActive());
    camera.setClearDepth(0.25f);
    IAUX_EXPECT_EQUAL(camera.getClearDepth(), 0.25f);

    camera.setClearColor(iaColor4f(0.1f, 0.2f, 0.3f, 0.4f));
    IAUX_EXPECT_NEAR(camera.getClearColor()._a, 0.4f, 1e-6);
    camera.setClearColor(0.5f, 0.6f, 0.7f, 0.8f);
    IAUX_EXPECT_NEAR(camera.getClearColor()._r, 0.5f, 1e-6);
    IAUX_EXPECT_NEAR(camera.getClearColor()._g, 0.6f, 1e-6);
    IAUX_EXPECT_NEAR(camera.getClearColor()._b, 0.7f, 1e-6);
    IAUX_EXPECT_NEAR(camera.getClearColor()._a, 0.8f, 1e-6);

    iaTransformd offset;
    offset._position.set(1.0, 2.0, 3.0);
    camera.setOffset(offset);
    IAUX_EXPECT_EQUAL(camera.getOffset()._position._y, 2.0);

    IAUX_EXPECT_EQUAL(iCameraComponent::getTypeName(), "igor_camera_component");
    IAUX_EXPECT_FALSE(camera.getInfo().empty());
}

IAUX_TEST(ComponentTests, SpriteRender)
{
    iSpriteRenderComponent sprite;
    IAUX_EXPECT_TRUE(sprite.getSprite() == nullptr);
    IAUX_EXPECT_EQUAL(sprite.getSize()._x, 1.0);
    IAUX_EXPECT_EQUAL(sprite.getSize()._y, 1.0);
    IAUX_EXPECT_NEAR(sprite.getColor()._a, 1.0f, 1e-6);
    IAUX_EXPECT_EQUAL(sprite.getZIndex(), 0);
    IAUX_EXPECT_TRUE(sprite.getRenderMode() == iSpriteRenderComponent::iRenderMode::Simple);
    IAUX_EXPECT_EQUAL(sprite.getFrameIndex(), 0);

    iSpriteRenderComponent custom(nullptr, iaVector2d(2.0, 3.0), iaColor4f(1.0f, 0.0f, 0.0f, 1.0f), 5, iSpriteRenderComponent::iRenderMode::Tiled);
    IAUX_EXPECT_EQUAL(custom.getSize()._x, 2.0);
    IAUX_EXPECT_EQUAL(custom.getSize()._y, 3.0);
    IAUX_EXPECT_NEAR(custom.getColor()._g, 0.0f, 1e-6);
    IAUX_EXPECT_EQUAL(custom.getZIndex(), 5);
    IAUX_EXPECT_TRUE(custom.getRenderMode() == iSpriteRenderComponent::iRenderMode::Tiled);

    custom.setSize(iaVector2d(4.0, 5.0));
    IAUX_EXPECT_EQUAL(custom.getSize()._y, 5.0);
    custom.setColor(iaColor4f(0.0f, 1.0f, 0.0f, 0.5f));
    IAUX_EXPECT_NEAR(custom.getColor()._g, 1.0f, 1e-6);
    IAUX_EXPECT_NEAR(custom.getColor()._a, 0.5f, 1e-6);
    custom.setZIndex(-2);
    IAUX_EXPECT_EQUAL(custom.getZIndex(), -2);
    custom.setRenderMode(iSpriteRenderComponent::iRenderMode::Simple);
    IAUX_EXPECT_TRUE(custom.getRenderMode() == iSpriteRenderComponent::iRenderMode::Simple);
    custom.setFrameIndex(3);
    IAUX_EXPECT_EQUAL(custom.getFrameIndex(), 3);
    custom.setSprite(nullptr);
    IAUX_EXPECT_TRUE(custom.getSprite() == nullptr);
    IAUX_EXPECT_EQUAL(custom.getVersion(), 6);

    IAUX_EXPECT_EQUAL(iSpriteRenderComponent::getTypeName(), "igor_sprite_render_component");
    IAUX_EXPECT_FALSE(custom.getInfo().empty());
}

IAUX_TEST(ComponentTests, UserData)
{
    iUserDataComponent userData;
    IAUX_EXPECT_FALSE(userData.hasValue("a"));
    IAUX_EXPECT_EQUAL(userData.getValue<int32>("a"), 0);
    IAUX_EXPECT_EQUAL(userData.getValue<int32>("a", 7), 7);

    userData.setValue("a", int32(5));
    userData.setValue("name", iaString("bob"));
    IAUX_EXPECT_TRUE(userData.hasValue("a"));
    IAUX_EXPECT_TRUE(userData.hasValue("name"));
    IAUX_EXPECT_EQUAL(userData.getValue<int32>("a"), 5);
    IAUX_EXPECT_EQUAL(userData.getValue<iaString>("name"), "bob");

    userData.getData().setParameter("b", float64(1.5));
    IAUX_EXPECT_EQUAL(userData.getValue<float64>("b"), 1.5);
    IAUX_EXPECT_EQUAL(userData.getData().getData().size(), 3);

    IAUX_EXPECT_EQUAL(iUserDataComponent::getTypeName(), "igor_user_data_component");
    IAUX_EXPECT_FALSE(userData.getInfo().empty());
}

IAUX_TEST(ComponentTests, Transform)
{
    iTransformComponent transform;
    IAUX_EXPECT_EQUAL(transform.getPosition()._x, 0.0);
    IAUX_EXPECT_EQUAL(transform.getScale()._x, 1.0);
    IAUX_EXPECT_EQUAL(transform.getScale()._y, 1.0);
    IAUX_EXPECT_EQUAL(transform.getScale()._z, 1.0);
    IAUX_EXPECT_TRUE(transform.getOrientation() == iaQuaterniond());

    iTransformComponent placed(iaVector3d(1.0, 2.0, 3.0));
    IAUX_EXPECT_EQUAL(placed.getPosition()._x, 1.0);
    IAUX_EXPECT_EQUAL(placed.getPosition()._y, 2.0);
    IAUX_EXPECT_EQUAL(placed.getPosition()._z, 3.0);
    IAUX_EXPECT_EQUAL(placed.getScale()._x, 1.0);
    IAUX_EXPECT_EQUAL(placed.getTransform()._position._z, 3.0);

    const iaQuaterniond rotation = iaQuaterniond::fromAxisAngle(iaVector3d(0.0, 0.0, 1.0), M_PI * 0.5);
    iTransformComponent rotated(iaVector3d(), rotation, iaVector3d(2.0, 2.0, 2.0));
    IAUX_EXPECT_TRUE(rotated.getOrientation() == rotation);
    IAUX_EXPECT_EQUAL(rotated.getScale()._y, 2.0);

    // euler angle ctor matches the quaternion built from the same angles
    const iaVector3d euler(0.1, 0.2, 0.3);
    iTransformComponent rotatedEuler(iaVector3d(1.0, 0.0, 0.0), euler, iaVector3d(3.0, 3.0, 3.0));
    IAUX_EXPECT_TRUE(rotatedEuler.getOrientation() == iaQuaterniond::fromEuler(euler));
    IAUX_EXPECT_EQUAL(rotatedEuler.getPosition()._x, 1.0);
    IAUX_EXPECT_EQUAL(rotatedEuler.getScale()._z, 3.0);

    iTransformComponent eulerDefaultScale(iaVector3d(), euler);
    IAUX_EXPECT_EQUAL(eulerDefaultScale.getScale()._x, 1.0);

    // world values are only computed by the transform system
    IAUX_EXPECT_EQUAL(placed.getWorldPosition()._x, 0.0);
    IAUX_EXPECT_EQUAL(iTransformComponent::getTypeName(), "igor_transform_component");
}

IAUX_TEST(ComponentTests, TransformSettersDetached)
{
    // a component that is not attached to an entity yet can still be modified
    iTransformComponent transform;
    IAUX_EXPECT_EQUAL(transform.getVersion(), 0);

    transform.setPosition(iaVector3d(1.0, 2.0, 3.0));
    IAUX_EXPECT_TRUE(transform.getPosition() == iaVector3d(1.0, 2.0, 3.0));
    IAUX_EXPECT_EQUAL(transform.getVersion(), 1);

    // same value does not change the version
    transform.setPosition(iaVector3d(1.0, 2.0, 3.0));
    IAUX_EXPECT_EQUAL(transform.getVersion(), 1);

    transform.translate(iaVector3d(1.0, 1.0, 1.0));
    IAUX_EXPECT_TRUE(transform.getPosition() == iaVector3d(2.0, 3.0, 4.0));
    IAUX_EXPECT_EQUAL(transform.getVersion(), 2);

    transform.setScale(iaVector3d(2.0, 3.0, 4.0));
    IAUX_EXPECT_TRUE(transform.getScale() == iaVector3d(2.0, 3.0, 4.0));
    IAUX_EXPECT_EQUAL(transform.getVersion(), 3);

    const iaQuaterniond quarterTurn = iaQuaterniond::fromAxisAngle(iaVector3d(0.0, 0.0, 1.0), M_PI * 0.5);
    transform.setOrientation(quarterTurn);
    IAUX_EXPECT_TRUE(transform.getOrientation() == quarterTurn);
    IAUX_EXPECT_EQUAL(transform.getVersion(), 4);

    // rotate accumulates
    transform.rotate(quarterTurn);
    const iaQuaterniond halfTurn = iaQuaterniond::fromAxisAngle(iaVector3d(0.0, 0.0, 1.0), M_PI);
    const iaVector3d rotated = transform.getOrientation().rotate(iaVector3d(1.0, 0.0, 0.0));
    const iaVector3d expected = halfTurn.rotate(iaVector3d(1.0, 0.0, 0.0));
    IAUX_EXPECT_NEAR(rotated._x, expected._x, 1e-12);
    IAUX_EXPECT_NEAR(rotated._y, expected._y, 1e-12);
    IAUX_EXPECT_NEAR(rotated._z, expected._z, 1e-12);
    IAUX_EXPECT_EQUAL(transform.getVersion(), 5);

    // euler versions match the quaternion versions
    const iaVector3d euler(0.1, 0.2, 0.3);
    transform.setOrientation(euler);
    IAUX_EXPECT_TRUE(transform.getOrientation() == iaQuaterniond::fromEuler(euler));

    iTransformComponent a;
    iTransformComponent b;
    a.rotate(euler);
    b.rotate(iaQuaterniond::fromEuler(euler));
    IAUX_EXPECT_TRUE(a.getOrientation() == b.getOrientation());

    // the local transform reflects all of the above
    IAUX_EXPECT_TRUE(transform.getTransform()._position == iaVector3d(2.0, 3.0, 4.0));
    IAUX_EXPECT_TRUE(transform.getTransform()._scale == iaVector3d(2.0, 3.0, 4.0));
}

IAUX_TEST(ComponentTests, TransformMarksHierarchyDirty)
{
    // the entity system needs the timer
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

    iEntityScenePtr scene = iEntitySystemModule::getInstance().createScene("transform_test", iEntitySceneID::getInvalid(), false);

    iEntityPtr parent = scene->createEntity("parent");
    iEntityPtr entity = scene->createEntity("entity");
    iEntityPtr child = scene->createEntity("child");
    entity->setParent(parent);
    child->setParent(entity);

    auto transform = entity->addComponent(new iTransformComponent(iaVector3d()));

    auto resetAll = [&]()
    {
        parent->resetDirtyHierarchy();
        entity->resetDirtyHierarchy();
        child->resetDirtyHierarchy();
    };

    auto allDirty = [&]()
    {
        return parent->isHierarchyDirty() && entity->isHierarchyDirty() && child->isHierarchyDirty();
    };

    resetAll();
    transform->setPosition(iaVector3d(1.0, 0.0, 0.0));
    IAUX_EXPECT_TRUE(allDirty());

    resetAll();
    transform->translate(iaVector3d(1.0, 0.0, 0.0));
    IAUX_EXPECT_TRUE(allDirty());

    resetAll();
    transform->setScale(iaVector3d(2.0, 2.0, 2.0));
    IAUX_EXPECT_TRUE(allDirty());

    resetAll();
    transform->setOrientation(iaVector3d(0.1, 0.0, 0.0));
    IAUX_EXPECT_TRUE(allDirty());

    resetAll();
    transform->rotate(iaVector3d(0.1, 0.0, 0.0));
    IAUX_EXPECT_TRUE(allDirty());

    // setting the same value again changes nothing and leaves the hierarchy clean
    resetAll();
    transform->setScale(iaVector3d(2.0, 2.0, 2.0));
    IAUX_EXPECT_FALSE(entity->isHierarchyDirty());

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

IAUX_TEST(ComponentMapTests, AddGetRemove)
{
    iComponentMap<int32> map;
    const iEntityID a;
    const iEntityID b;
    const iEntityID c;

    IAUX_EXPECT_TRUE(map.tryGet(a) == nullptr);

    int32 &added = map.add(a, 1);
    IAUX_EXPECT_EQUAL(added, 1);
    map.add(b, 2);

    IAUX_EXPECT_TRUE(map.tryGet(a) != nullptr);
    IAUX_EXPECT_EQUAL(*map.tryGet(a), 1);
    IAUX_EXPECT_EQUAL(map.get(b), 2);

    const iComponentMap<int32> &constMap = map;
    IAUX_EXPECT_EQUAL(constMap.get(a), 1);

    // add replaces existing
    map.add(a, 10);
    IAUX_EXPECT_EQUAL(map.get(a), 10);

    // modifying through the returned reference
    map.get(a) = 11;
    IAUX_EXPECT_EQUAL(map.get(a), 11);
    *map.tryGet(b) = 22;
    IAUX_EXPECT_EQUAL(map.get(b), 22);

    map.remove(a);
    IAUX_EXPECT_TRUE(map.tryGet(a) == nullptr);
    map.remove(c); // missing: does nothing
    IAUX_EXPECT_EQUAL(map.get(b), 22);

    map.clear();
    IAUX_EXPECT_TRUE(map.tryGet(b) == nullptr);

    // Note: get() of a missing entity triggers con_assert (iComponentMap.h). Not tested.
}
