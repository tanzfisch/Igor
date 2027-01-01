#include <iaux/test/iaTest.h>

#include <igor/renderer/iRenderer.h>

int main(int argc, char** argv) {
    igor::iRenderer::setGPUResourcesEnabled(false);
    iaux::iaTest::initTests(argc, argv);
    return iaux::iaTest::runTests();
}