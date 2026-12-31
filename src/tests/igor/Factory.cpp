#include <iaux/test/iaTest.h>

#include <igor/resources/iFactory.h>

using namespace igor;

namespace
{
    class FactoryTestFactory : public iFactory
    {
    public:
        FactoryTestFactory(const iaString &type, const std::vector<iaString> &supportedExtensions)
            : iFactory(type, supportedExtensions)
        {
        }

    protected:
        iResourcePtr createResource(const iParameters &parameters) override
        {
            return nullptr;
        }

        bool loadResource(iResourcePtr resource) override
        {
            return false;
        }

        void unloadResource(iResourcePtr resource) override
        {
        }
    };
} // namespace

IAUX_TEST(FactoryTests, TypeAndSupportedExtensions)
{
    FactoryTestFactory factory("texture", {"png", "jpg", "tga"});

    IAUX_EXPECT_EQUAL(factory.getType(), "texture");
    IAUX_EXPECT_EQUAL(factory.getSupportedExtensions().size(), 3);
    IAUX_EXPECT_EQUAL(factory.getSupportedExtensions()[0], "png");
    IAUX_EXPECT_EQUAL(factory.getSupportedExtensions()[1], "jpg");
    IAUX_EXPECT_EQUAL(factory.getSupportedExtensions()[2], "tga");
}

IAUX_TEST(FactoryTests, NoSupportedExtensions)
{
    FactoryTestFactory factory("custom", {});

    IAUX_EXPECT_EQUAL(factory.getType(), "custom");
    IAUX_EXPECT_TRUE(factory.getSupportedExtensions().empty());
}
