#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/system/iaSystem.h>
using namespace iaux;

#if defined(__GNUC__) || defined(__clang__)
#define IAUX_TEST_NOINLINE __attribute__((noinline))
#elif defined(_MSC_VER)
#define IAUX_TEST_NOINLINE __declspec(noinline)
#else
#define IAUX_TEST_NOINLINE
#endif

namespace
{
    volatile int g_callStackSink = 0;

    IAUX_TEST_NOINLINE void callStackInner(std::vector<iaString> &stack)
    {
        getCallStack(stack);
        g_callStackSink += static_cast<int>(stack.size());
    }

    IAUX_TEST_NOINLINE void callStackOuter(std::vector<iaString> &stack)
    {
        callStackInner(stack);
        g_callStackSink += 1;
    }
}

IAUX_TEST(SystemTests, GetCallStack)
{
    std::vector<iaString> directStack;
    getCallStack(directStack);

    std::vector<iaString> nestedStack;
    callStackOuter(nestedStack);

    IAUX_EXPECT_FALSE(directStack.empty());
    IAUX_EXPECT_EQUAL(nestedStack.size(), directStack.size() + 2);

    for (const auto &frame : nestedStack)
    {
        IAUX_EXPECT_FALSE(frame.isEmpty());
    }

    // The shared caller frames below GetCallStack should match identically
    for (size_t i = 0; i < directStack.size(); ++i)
    {
        IAUX_EXPECT_EQUAL(nestedStack[i + 2], directStack[i]);
    }
}
