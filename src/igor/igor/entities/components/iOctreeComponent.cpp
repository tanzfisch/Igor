// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/components/iOctreeComponent.h>

#include <igor/data/iIntersection.h>
#include <igor/entities/components/iSphereComponent.h>
#include <igor/entities/components/iMeshRenderComponent.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/entities/iEntityScene.h>

namespace igor
{
    iOctreeComponent::iOctreeComponent()
    {
    }

    iEntityComponentPtr iOctreeComponent::createInstance()
    {
        return new iOctreeComponent();
    }

    const iaString &iOctreeComponent::getTypeName()
    {
        static const iaString name("igor_octree_component");
        return name;
    }

    const iaString &iOctreeComponent::getDisplayName()
    {
        static const iaString name("Octree");
        return name;
    }

    const iaString &iOctreeComponent::getCategory()
    {
        static const iaString category("Spatial");
        return category;
    }

    iOctreeComponent::iOctreeComponent(iOctreed::ObjectPtr object)
        : _object(object)
    {
    }

    iEntityComponentPtr iOctreeComponent::getCopy()
    {
        iOctreeComponent *component = new iOctreeComponent();
        return component;
    }

    bool iOctreeComponent::onLoad(iEntityPtr entity, bool &asyncLoad)
    {
        if (!entity->getScene()->hasOctree())
        {
            return false;
        }

        return true;
    }

    void iOctreeComponent::onActivate(iEntityPtr entity)
    {
        auto &octree = entity->getScene()->getOctree();
        iaSphered sphere(octree.getVolume().getCenter(), 0.0);

        auto transform = entity->getComponent<iTransformComponent>();
        if (transform != nullptr)
        {
            iaVector3d center = transform->getWorldPosition();
            float64 radius = 0.0;

            auto sphereComponent = entity->getComponent<iSphereComponent>();
            if (sphereComponent != nullptr)
            {
                center += sphereComponent->getOffset();
                radius = sphereComponent->getRadius();
            }
            else
            {
                auto meshComponent = entity->getComponent<iMeshRenderComponent>();
                if (meshComponent != nullptr && !meshComponent->getMeshReferences().empty())
                {
                    const iAABoxd bbox = meshComponent->getBoundingBox();
                    const iaVector3d &scale = transform->getWorldScale();
                    const float64 maxScale = std::max({std::abs(scale._x), std::abs(scale._y), std::abs(scale._z)});
                    center += transform->getWorldOrientation().rotate(bbox._center * scale);
                    radius = bbox._halfWidths.length() * maxScale;
                }
            }

            if (iIntersection::intersects(center, octree.getVolume()))
            {
                sphere._center = center;
                sphere._radius = radius;
            }
        }

        _object = std::make_shared<iOctreed::Object>(sphere, entity->getID());
        octree.insert(_object);
    }

    void iOctreeComponent::onDeactivate(iEntityPtr entity)
    {
        auto &octree = entity->getScene()->getOctree();
        octree.remove(_object);
    }

    std::vector<iaString> iOctreeComponent::getInfo() const
    {
        std::vector<iaString> result = iEntityComponent::getInfo();

        if(_object != nullptr)
        {
            result.push_back(iaString("object initialized"));
        }
        else
        {
            result.push_back(iaString("no object"));
        }

        return result;
    }
}
