#include <iaux/test/iaTest.h>

#include <igor/entities/components/iVoxelTerrainComponent.h>
#include <igor/entities/iEntitySystemModule.h>
#include <igor/system/iTimer.h>

#include "../../tools/mica/src/outliner/WriteProtection.h"

using namespace igor;

namespace
{
    struct WriteProtectionTestFixture
    {
        WriteProtectionTestFixture()
        {
            _createdTimer = !iTimer::isInstantiated();
            if (_createdTimer)
            {
                iTimer::createInstance();
            }
            _createdModule = !iEntitySystemModule::isInstantiated();
            if (_createdModule)
            {
                iEntitySystemModule::createInstance();
            }
            _scene = iEntitySystemModule::getInstance().createScene("write_protection_test", iEntitySceneID::getInvalid(), false);
        }

        ~WriteProtectionTestFixture()
        {
            iEntitySystemModule::getInstance().destroyScene(_scene->getID());
            if (_createdModule)
            {
                iEntitySystemModule::destroyInstance();
            }
            if (_createdTimer)
            {
                iTimer::destroyInstance();
            }
        }

        bool _createdTimer = false;
        bool _createdModule = false;
        iEntityScenePtr _scene = nullptr;
    };

    struct WriteProtectionTestBlocks
    {
        typedef std::unordered_map<uint64, std::unique_ptr<iVoxelBlock>> iVoxelTerrainComponent::*type;
        friend type getWriteProtectionTestAccess(WriteProtectionTestBlocks);
    };

    template <typename Tag, typename Tag::type Member>
    struct WriteProtectionTestAccess
    {
        friend typename Tag::type getWriteProtectionTestAccess(Tag)
        {
            return Member;
        }
    };

    template struct WriteProtectionTestAccess<WriteProtectionTestBlocks, &iVoxelTerrainComponent::_voxelBlocksMap>;
}

IAUX_TEST(WriteProtectionTests, ToggleIsPerScene)
{
    WriteProtectionTestFixture fixture;
    WriteProtection protection;

    iEntityPtr entity = fixture._scene->createEntity("entity");
    iEntityScenePtr other = iEntitySystemModule::getInstance().createScene("write_protection_other", iEntitySceneID::getInvalid(), false);
    iEntityPtr copy = other->createEntity("entity", entity->getID());

    IAUX_EXPECT_FALSE(protection.isWriteProtected(entity));
    IAUX_EXPECT_TRUE(protection.toggle(entity));
    IAUX_EXPECT_TRUE(protection.isDirectlyWriteProtected(entity));
    IAUX_EXPECT_TRUE(protection.isWriteProtected(fixture._scene->getID(), entity->getID()));
    IAUX_EXPECT_FALSE(protection.isWriteProtected(copy));

    IAUX_EXPECT_TRUE(protection.toggle(entity));
    IAUX_EXPECT_FALSE(protection.isWriteProtected(entity));
    IAUX_EXPECT_FALSE(protection.toggle(nullptr));

    protection.setWriteProtected(entity, true);
    protection.clear();
    IAUX_EXPECT_FALSE(protection.isWriteProtected(entity));

    iEntitySystemModule::getInstance().destroyScene(other->getID());
}

IAUX_TEST(WriteProtectionTests, ProtectionIsInheritedByChildren)
{
    WriteProtectionTestFixture fixture;
    WriteProtection protection;

    iEntityPtr parent = fixture._scene->createEntity("parent");
    iEntityPtr child = fixture._scene->createEntity("child");
    iEntityPtr inactive = fixture._scene->createEntity("inactive");
    child->setParent(parent);
    inactive->setParent(parent);
    inactive->setActive(false);

    protection.setWriteProtected(parent, true);
    IAUX_EXPECT_TRUE(protection.isWriteProtected(child));
    IAUX_EXPECT_FALSE(protection.isDirectlyWriteProtected(child));
    IAUX_EXPECT_TRUE(protection.isInheritedWriteProtected(child));
    IAUX_EXPECT_TRUE(protection.isWriteProtected(inactive));

    IAUX_EXPECT_FALSE(protection.toggle(child));
    IAUX_EXPECT_TRUE(protection.isWriteProtected(child));

    protection.setWriteProtected(child, true);
    protection.setWriteProtected(parent, false);
    IAUX_EXPECT_TRUE(protection.isWriteProtected(child));
    IAUX_EXPECT_FALSE(protection.isWriteProtected(inactive));

    IAUX_EXPECT_TRUE(protection.isSubtreeWriteProtected(parent));

    child->setParent(fixture._scene->getRootEntity());
    protection.setWriteProtected(parent, true);
    protection.setWriteProtected(child, false);
    IAUX_EXPECT_FALSE(protection.isWriteProtected(child));
}

IAUX_TEST(WriteProtectionTests, TerrainBlocksAreAlwaysWriteProtected)
{
    WriteProtectionTestFixture fixture;
    WriteProtection protection;

    iEntityPtr terrainEntity = fixture._scene->createEntity("terrain");
    iVoxelTerrainComponent *terrain = terrainEntity->addComponent(new iVoxelTerrainComponent());
    iEntityPtr block = fixture._scene->createEntity("block");
    block->setParent(terrainEntity);
    iEntityPtr other = fixture._scene->createEntity("other");
    other->setParent(terrainEntity);
    iEntityPtr child = fixture._scene->createEntity("child");
    child->setParent(block);

    auto &blocks = terrain->*getWriteProtectionTestAccess(WriteProtectionTestBlocks());
    auto voxelBlock = std::make_unique<iVoxelBlock>();
    voxelBlock->_entityID = block->getID();
    blocks[987654321] = std::move(voxelBlock);

    IAUX_EXPECT_TRUE(protection.isAutomaticallyWriteProtected(block));
    IAUX_EXPECT_TRUE(protection.isWriteProtected(block));
    IAUX_EXPECT_TRUE(protection.isWriteProtected(child));
    IAUX_EXPECT_FALSE(protection.isWriteProtected(other));
    IAUX_EXPECT_FALSE(protection.isWriteProtected(terrainEntity));

    IAUX_EXPECT_FALSE(protection.setWriteProtected(block, false));
    IAUX_EXPECT_FALSE(protection.toggle(block));
    protection.clear();
    IAUX_EXPECT_TRUE(protection.isWriteProtected(block));

    blocks.erase(987654321);
    IAUX_EXPECT_FALSE(protection.isWriteProtected(block));
}
