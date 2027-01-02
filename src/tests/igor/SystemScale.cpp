// Igor game engine
// (c) Copyright 2012-2026 by Martin A. Loga
// see copyright notice in corresponding header file

#include <iaux/test/iaTest.h>
#include <iaux/system/iaConsole.h>
#include <igor/ui/iWidgetManager.h>

#include <dlfcn.h>

using namespace igor;

struct _XDisplay;

namespace
{
    enum class ScaleTestMode
    {
        PassThrough,
        Missing,
        Custom
    };

    ScaleTestMode s_scaleTestMode = ScaleTestMode::PassThrough;
    int s_resourceReads = 0;
    char s_customResources[] = "Xft.dpi:\t144\n";

    template <typename Tag, typename Tag::type Member>
    struct ScaleTestAccess
    {
        friend typename Tag::type getScaleTestAccess(Tag)
        {
            return Member;
        }
    };

    struct ScaleTestErrors
    {
        typedef uint32 iaux::iaConsole::*type;
        friend type getScaleTestAccess(ScaleTestErrors);
    };

    template struct ScaleTestAccess<ScaleTestErrors, &iaux::iaConsole::_errors>;

    struct ScaleTestInstance
    {
        typedef iWidgetManager **type;
        friend type getScaleTestAccess(ScaleTestInstance);
    };

    template struct ScaleTestAccess<ScaleTestInstance, &igor::iModule<iWidgetManager>::_instance>;

    struct ScaleTestGetSystemScale
    {
        typedef float32 (iWidgetManager::*type)() const;
        friend type getScaleTestAccess(ScaleTestGetSystemScale);
    };

    template struct ScaleTestAccess<ScaleTestGetSystemScale, &iWidgetManager::getSystemScale>;

    struct ScaleTestManager
    {
        iWidgetManager *_previous;
        iWidgetManager *_manager;

        ScaleTestManager()
        {
            auto &instance = *getScaleTestAccess(ScaleTestInstance());
            _previous = instance;
            instance = nullptr;
            iWidgetManager::createInstance();
            _manager = &iWidgetManager::getInstance();
        }

        ~ScaleTestManager()
        {
            iWidgetManager::destroyInstance();
            *getScaleTestAccess(ScaleTestInstance()) = _previous;
        }

        float32 getSystemScale() const
        {
            return (_manager->*getScaleTestAccess(ScaleTestGetSystemScale()))();
        }
    };

    uint32 &consoleErrors()
    {
        return iaux::iaConsole::getInstance().*getScaleTestAccess(ScaleTestErrors());
    }

    struct ScaleTestGuard
    {
        explicit ScaleTestGuard(ScaleTestMode mode)
        {
            s_scaleTestMode = mode;
            s_resourceReads = 0;
        }

        ~ScaleTestGuard()
        {
            s_scaleTestMode = ScaleTestMode::PassThrough;
        }
    };
}

extern "C" __attribute__((visibility("default"))) char *XResourceManagerString(_XDisplay *display)
{
    typedef char *(*Function)(_XDisplay *);
    static Function original = reinterpret_cast<Function>(dlsym(RTLD_NEXT, "XResourceManagerString"));

    if (s_scaleTestMode != ScaleTestMode::PassThrough)
    {
        ++s_resourceReads;
        if (s_scaleTestMode == ScaleTestMode::Missing)
        {
            return nullptr;
        }
        return s_customResources;
    }
    return original(display);
}

IAUX_TEST(SystemScaleTests, MissingXResourcesUseDefaultScaleWithoutError)
{
    ScaleTestGuard guard(ScaleTestMode::Missing);
    ScaleTestManager manager;
    const uint32 errors = consoleErrors();

    for (int i = 0; i < 3; ++i)
    {
        IAUX_EXPECT_NEAR(manager.getSystemScale(), 1.0f, 1e-6);
    }

    IAUX_EXPECT_EQUAL(consoleErrors(), errors);
    IAUX_EXPECT_EQUAL(s_resourceReads, 1);
}

IAUX_TEST(SystemScaleTests, XResourcesDpiIsReadOnce)
{
    ScaleTestGuard guard(ScaleTestMode::Custom);
    ScaleTestManager manager;
    const uint32 errors = consoleErrors();

    IAUX_EXPECT_NEAR(manager.getSystemScale(), 1.5f, 1e-6);
    IAUX_EXPECT_NEAR(manager.getSystemScale(), 1.5f, 1e-6);
    IAUX_EXPECT_EQUAL(consoleErrors(), errors);
    IAUX_EXPECT_EQUAL(s_resourceReads, 1);
}
