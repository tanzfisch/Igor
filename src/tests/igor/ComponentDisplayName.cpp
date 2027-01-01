#include <iaux/test/iaTest.h>

#include <igor/entities/iEntitySystemModule.h>
#include <igor/system/iTimer.h>

#include <algorithm>
#include <vector>

using namespace igor;

IAUX_TEST(ComponentDisplayNameTests, RegisteredComponentsHaveUniqueDisplayNames)
{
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

    const auto &componentTypes = iEntitySystemModule::getInstance().getRegisteredComponentTypes();
    IAUX_EXPECT_FALSE(componentTypes.empty());

    std::vector<iaString> displayNames;
    for (const auto &componentType : componentTypes)
    {
        const iaString &displayName = componentType.second._displayName;
        IAUX_EXPECT_FALSE(displayName.isEmpty());
        IAUX_EXPECT_NOT_EQUAL(displayName, componentType.second._typeName);
        IAUX_EXPECT_TRUE(std::find(displayNames.begin(), displayNames.end(), displayName) == displayNames.end());
        displayNames.push_back(displayName);
    }

    if (createdModule)
    {
        iEntitySystemModule::destroyInstance();
    }

    if (createdTimer)
    {
        iTimer::destroyInstance();
    }
}
