#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/data/iaIDGenerator.h>
using namespace iaux;

#include <thread>
#include <vector>
#include <set>
#include <mutex>

IAUX_TEST(IDGeneratorTests, GenerateSomeIDs)
{
    iaIDGenerator64 idGenerator;

    IAUX_EXPECT_EQUAL(idGenerator.getNextID(), 1);
    IAUX_EXPECT_EQUAL(idGenerator.getNextID(), 2);
    IAUX_EXPECT_EQUAL(idGenerator.getNextID(), 3);
}

IAUX_TEST(IDGeneratorTests, Generate32BitAndIndependent)
{
    iaIDGenerator32 genA;
    iaIDGenerator32 genB;

    IAUX_EXPECT_NOT_EQUAL(genA.getNextID(), IGOR_INVALID_ID);
    IAUX_EXPECT_EQUAL(genA.getNextID(), 2);
    IAUX_EXPECT_EQUAL(genB.getNextID(), 1);
    IAUX_EXPECT_EQUAL(genB.getNextID(), 2);
}

IAUX_TEST(IDGeneratorTests, ThreadSafety)
{
    iaIDGenerator64 gen;
    constexpr int threadCount = 4;
    constexpr int perThread = 1000;

    std::vector<std::vector<iaID64>> results(threadCount);
    std::vector<std::thread> threads;

    for (int t = 0; t < threadCount; ++t)
    {
        threads.emplace_back([&gen, &results, t]() {
            results[t].reserve(perThread);
            for (int i = 0; i < perThread; ++i)
            {
                results[t].push_back(gen.getNextID());
            }
        });
    }

    for (auto &th : threads)
    {
        th.join();
    }

    std::set<iaID64> uniqueIDs;
    for (const auto &vec : results)
    {
        for (iaID64 id : vec)
        {
            IAUX_EXPECT_NOT_EQUAL(id, IGOR_INVALID_ID);
            uniqueIDs.insert(id);
        }
    }

    IAUX_EXPECT_EQUAL(uniqueIDs.size(), static_cast<size_t>(threadCount * perThread));
    IAUX_EXPECT_EQUAL(*uniqueIDs.begin(), 1ULL);
    IAUX_EXPECT_EQUAL(*uniqueIDs.rbegin(), static_cast<iaID64>(threadCount * perThread));
}
