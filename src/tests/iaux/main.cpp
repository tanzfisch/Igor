#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

int main(int argc, char** argv) {
    iaux::startup();
    iaux::iaTest::initTests(argc, argv);
    int result = iaux::iaTest::runTests();
    iaux::shutdown();
    return result;
}
