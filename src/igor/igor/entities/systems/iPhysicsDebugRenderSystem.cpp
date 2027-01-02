// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/entities/systems/iPhysicsDebugRenderSystem.h>

#include <igor/entities/components/iCharacterControllerComponent.h>
#include <igor/entities/components/iPhysicsBodyComponent.h>
#include <igor/entities/components/iTransformComponent.h>
#include <igor/renderer/iRenderEngine.h>
#include <igor/renderer/iRenderer.h>

#include <algorithm>
#include <cmath>

namespace igor
{
    namespace
    {
        /*! number of segments of a full circle in the character controller wireframe
         */
        const int32 capsuleSegments = 16;

        /*! appends a circle around the y axis

        \param center center of the circle
        \param radius radius of the circle
        \param[out] lines receives the line segments
        */
        void appendCircle(const iaVector3d &center, float64 radius, std::vector<iPhysicsDebugLine> &lines)
        {
            for (int32 i = 0; i < capsuleSegments; ++i)
            {
                const float64 a0 = 2.0 * M_PI * i / capsuleSegments;
                const float64 a1 = 2.0 * M_PI * (i + 1) / capsuleSegments;
                iPhysicsDebugLine line;
                line._start = center + iaVector3d(std::cos(a0) * radius, 0.0, std::sin(a0) * radius);
                line._end = center + iaVector3d(std::cos(a1) * radius, 0.0, std::sin(a1) * radius);
                lines.push_back(line);
            }
        }

        /*! appends a quarter arc of a hemisphere in a vertical plane

        \param center center of the hemisphere
        \param radius radius of the hemisphere
        \param direction horizontal unit direction the arc starts in
        \param upSign 1 for the upper hemisphere, -1 for the lower hemisphere
        \param[out] lines receives the line segments
        */
        void appendHemisphereArc(const iaVector3d &center, float64 radius, const iaVector3d &direction, float64 upSign, std::vector<iPhysicsDebugLine> &lines)
        {
            const int32 segments = capsuleSegments / 4;
            for (int32 i = 0; i < segments; ++i)
            {
                const float64 a0 = 0.5 * M_PI * i / segments;
                const float64 a1 = 0.5 * M_PI * (i + 1) / segments;
                iPhysicsDebugLine line;
                line._start = center + direction * (std::cos(a0) * radius) + iaVector3d(0.0, upSign * std::sin(a0) * radius, 0.0);
                line._end = center + direction * (std::cos(a1) * radius) + iaVector3d(0.0, upSign * std::sin(a1) * radius, 0.0);
                lines.push_back(line);
            }
        }

        /*! appends the wireframe of an upright capsule

        \param center center of the capsule
        \param radius capsule radius
        \param height capsule height from tip to tip
        \param[out] lines receives the line segments
        */
        void appendCapsule(const iaVector3d &center, float64 radius, float64 height, std::vector<iPhysicsDebugLine> &lines)
        {
            const float64 halfCylinder = std::max(0.0, height * 0.5 - radius);
            const iaVector3d top = center + iaVector3d(0.0, halfCylinder, 0.0);
            const iaVector3d bottom = center - iaVector3d(0.0, halfCylinder, 0.0);

            appendCircle(top, radius, lines);
            if (halfCylinder > 0.0)
            {
                appendCircle(bottom, radius, lines);

                const iaVector3d directions[4] = {iaVector3d(1.0, 0.0, 0.0), iaVector3d(-1.0, 0.0, 0.0), iaVector3d(0.0, 0.0, 1.0), iaVector3d(0.0, 0.0, -1.0)};
                for (const auto &direction : directions)
                {
                    iPhysicsDebugLine line;
                    line._start = top + direction * radius;
                    line._end = bottom + direction * radius;
                    lines.push_back(line);
                }
            }

            const iaVector3d directions[4] = {iaVector3d(1.0, 0.0, 0.0), iaVector3d(-1.0, 0.0, 0.0), iaVector3d(0.0, 0.0, 1.0), iaVector3d(0.0, 0.0, -1.0)};
            for (const auto &direction : directions)
            {
                appendHemisphereArc(top, radius, direction, 1.0, lines);
                appendHemisphereArc(bottom, radius, direction, -1.0, lines);
            }
        }

        /*! \returns debug color of a physics body

        \param body physics body component
        */
        iaColor4f bodyColor(const iPhysicsBodyComponent *body)
        {
            if (body->isKinematic())
            {
                return iaColor4f(0.2f, 0.9f, 1.0f, 1.0f);
            }
            if (body->getMass() > 0.0)
            {
                return iaColor4f(1.0f, 0.6f, 0.1f, 1.0f);
            }
            return iaColor4f(0.2f, 1.0f, 0.3f, 1.0f);
        }
    }

    iPhysicsDebugRenderSystem::iPhysicsDebugRenderSystem()
    {
        _bodyView = createView<iTransformComponent, iPhysicsBodyComponent>();
        _characterView = createView<iTransformComponent, iCharacterControllerComponent>();
    }

    iEntitySystemPtr iPhysicsDebugRenderSystem::createInstance()
    {
        return new iPhysicsDebugRenderSystem();
    }

    const iaString &iPhysicsDebugRenderSystem::getTypeName()
    {
        static const iaString typeName("igor_physics_debug_render_system");
        return typeName;
    }

    iEntitySystemStage iPhysicsDebugRenderSystem::getStage() const
    {
        return iEntitySystemStage::Render;
    }

    void iPhysicsDebugRenderSystem::appendDebugLines(std::vector<iPhysicsDebugLine> &lines) const
    {
        for (auto entity : _bodyView->getEntities())
        {
            auto body = entity->getComponent<iPhysicsBodyComponent>();
            if (body->isInitialized())
            {
                iPhysics::getInstance().getCollisionDebugLines(body->getBodyID(), lines);
            }
        }

        for (auto entity : _characterView->getEntities())
        {
            auto controller = entity->getComponent<iCharacterControllerComponent>();
            auto transform = entity->getComponent<iTransformComponent>();
            appendCapsule(transform->getWorldPosition(), controller->getRadius(), std::max(controller->getHeight(), 2.0 * controller->getRadius()), lines);
        }
    }

    void iPhysicsDebugRenderSystem::onUpdate(const iEntitySceneUpdateContext &context)
    {
        if (context._renderEngine == nullptr || !context._renderEngine->isPhysicsCollidersVisible())
        {
            return;
        }

        auto &renderer = iRenderer::getInstance();
        const iaMatrixd previousModelMatrix = renderer.getModelMatrix();
        iaMatrixd identity;
        renderer.setModelMatrix(identity);

        std::vector<iPhysicsDebugLine> lines;
        for (auto entity : _bodyView->getEntities())
        {
            auto body = entity->getComponent<iPhysicsBodyComponent>();
            if (!body->isInitialized())
            {
                continue;
            }

            lines.clear();
            if (iPhysics::getInstance().getCollisionDebugLines(body->getBodyID(), lines))
            {
                const iaColor4f color = bodyColor(body);
                for (const auto &line : lines)
                {
                    renderer.drawLine(line._start, line._end, color);
                }
            }
        }

        lines.clear();
        for (auto entity : _characterView->getEntities())
        {
            auto controller = entity->getComponent<iCharacterControllerComponent>();
            auto transform = entity->getComponent<iTransformComponent>();
            appendCapsule(transform->getWorldPosition(), controller->getRadius(), std::max(controller->getHeight(), 2.0 * controller->getRadius()), lines);
        }

        const iaColor4f characterColor(1.0f, 1.0f, 0.2f, 1.0f);
        for (const auto &line : lines)
        {
            renderer.drawLine(line._start, line._end, characterColor);
        }

        renderer.setModelMatrix(previousModelMatrix);
    }
}
