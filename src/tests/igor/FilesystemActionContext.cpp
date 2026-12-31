#include <iaux/test/iaTest.h>

#include <igor/ui/actions/context/iFilesystemActionContext.h>

using namespace igor;

IAUX_TEST(FilesystemActionContextTests, Path)
{
    iFilesystemActionContext context("/home/martin/dev/Igor");
    IAUX_EXPECT_EQUAL(context.getPath(), "/home/martin/dev/Igor");

    iFilesystemActionContext empty("");
    IAUX_EXPECT_TRUE(empty.getPath().isEmpty());
}

IAUX_TEST(FilesystemActionContextTests, IsActionContext)
{
    iFilesystemActionContext context("assets/textures");
    iActionContext *base = &context;
    IAUX_EXPECT_TRUE(base != nullptr);

    const iFilesystemActionContext &constContext = context;
    IAUX_EXPECT_EQUAL(constContext.getPath(), "assets/textures");
}
