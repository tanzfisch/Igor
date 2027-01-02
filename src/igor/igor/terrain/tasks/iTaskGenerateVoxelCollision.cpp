// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <igor/terrain/tasks/iTaskGenerateVoxelCollision.h>

#include <igor/physics/iPhysics.h>
#include <igor/physics/iPhysicsCollisionConfig.h>

#include <iaux/math/iaMatrix.h>
using namespace iaux;

#include <iaux/system/iaConsole.h>
using namespace iaux;

namespace igor
{

    iVoxelCollisionTaskData::~iVoxelCollisionTaskData()
    {
        if (_collisionConfigID != 0 && iPhysics::isInstantiated())
        {
            iPhysics::getInstance().releaseCollisionConfig(_collisionConfigID);
        }
        _collisionConfigID = 0;
    }

    iTaskGenerateVoxelCollision::iTaskGenerateVoxelCollision(std::shared_ptr<iVoxelCollisionTaskData> taskData, uint32 priority)
        : iTask(nullptr, priority, false),
          _taskData(std::move(taskData))
    {
    }

    void iTaskGenerateVoxelCollision::run()
    {
        con_assert(_taskData != nullptr, "zero pointer");
        if (_taskData == nullptr)
        {
            return;
        }

        if (iPhysics::isInstantiated() && _taskData->_mesh != nullptr && _taskData->_mesh->hasRawData())
        {
            iPhysicsCollisionConfig *config = iPhysics::getInstance().createCollisionConfig();
            config->addMesh(_taskData->_mesh, _taskData->_materialID, iaMatrixd());
            config->finalize(iPhysics::getInstance().getDefaultWorldID());
            _taskData->_collisionConfigID = config->getID();
        }

        _taskData->_finished.store(true, std::memory_order_release);
    }

} // namespace igor
