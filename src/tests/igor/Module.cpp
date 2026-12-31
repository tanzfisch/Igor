#include <iaux/test/iaTest.h>

#include <igor/resources/module/iModule.h>

using namespace igor;

namespace
{
    class ModuleTestModule : public iModule<ModuleTestModule>
    {
        friend class iModule<ModuleTestModule>;

    private:
        ModuleTestModule() = default;
        ~ModuleTestModule() = default;
    };
} // namespace

IAUX_TEST(ModuleTests, CreateAndDestroy)
{
    IAUX_EXPECT_FALSE(ModuleTestModule::isInstantiated());

    ModuleTestModule::createInstance();
    IAUX_EXPECT_TRUE(ModuleTestModule::isInstantiated());

    ModuleTestModule &instance = ModuleTestModule::getInstance();
    IAUX_EXPECT_TRUE(&instance == &ModuleTestModule::getInstance());

    ModuleTestModule::destroyInstance();
    IAUX_EXPECT_FALSE(ModuleTestModule::isInstantiated());
}

IAUX_TEST(ModuleTests, Recreate)
{
    IAUX_EXPECT_FALSE(ModuleTestModule::isInstantiated());

    ModuleTestModule::createInstance();
    ModuleTestModule *first = &ModuleTestModule::getInstance();
    ModuleTestModule::destroyInstance();

    IAUX_EXPECT_FALSE(ModuleTestModule::isInstantiated());

    ModuleTestModule::createInstance();
    IAUX_EXPECT_TRUE(ModuleTestModule::isInstantiated());
    ModuleTestModule::destroyInstance();

    IAUX_EXPECT_TRUE(first != nullptr);
    IAUX_EXPECT_FALSE(ModuleTestModule::isInstantiated());
}
