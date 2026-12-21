
#include <catch2/catch_test_macros.hpp>

#include <boost/asio/io_context.hpp>

#include <algorithm>
#include <atomic>
#include <memory>
#include <stdexcept>
#include <thread>
#include <vector>

#include "server/distributors/RoundRobinDistributor.hpp"

namespace
{
    namespace net = boost::asio;

    using IoContexts = std::vector<std::unique_ptr<net::io_context>>;

    IoContexts createIoContexts(std::size_t count) {
        IoContexts contexts;
        contexts.reserve(count);

        for (std::size_t i = 0; i < count; ++i) {
            contexts.push_back(std::make_unique<net::io_context>());
        }

        return contexts;
    }
}

TEST_CASE(
    "RoundRobinDistributor distributes workers in round-robin order",
    "[server][distributor]") {
    auto contexts = createIoContexts(4);
    mach::detail::server::RoundRobinDistributor distributor(contexts);

    for (std::size_t i = 0; i < contexts.size(); ++i) {
        REQUIRE(&distributor.select_worker() == contexts[i].get());
    }
}

TEST_CASE("RoundRobinDistributor wraps around after the last worker", "[server][distributor]") {
    auto contexts = createIoContexts(3);
    mach::detail::server::RoundRobinDistributor distributor(contexts);

    // Complete two full cycles and verify the sequence.
    for (std::size_t i = 0; i < 2 * contexts.size(); ++i) {
        const auto expectedIndex = i % contexts.size();

        REQUIRE(&distributor.select_worker() == contexts[expectedIndex].get());
    }
}

TEST_CASE("RoundRobinDistributor supports a single worker", "[server][distributor]") {
    auto contexts = createIoContexts(1);
    mach::detail::server::RoundRobinDistributor distributor(contexts);

    for (std::size_t i = 0; i < 10; ++i) {
        REQUIRE(&distributor.select_worker() == contexts.front().get());
    }
}

TEST_CASE("RoundRobinDistributor rejects an empty worker collection", "[server][distributor]") {
    IoContexts contexts;

    REQUIRE_THROWS_AS(mach::detail::server::RoundRobinDistributor(contexts), std::invalid_argument);
}

TEST_CASE(
    "RoundRobinDistributor supports concurrent worker selection",
    "[server][distributor][thread-safety]") {
    constexpr std::size_t workerCount = 4;
    constexpr std::size_t threadCount = 8;
    constexpr std::size_t selectionsPerThread = 10'000;

    constexpr std::size_t totalExpectedSelections = threadCount * selectionsPerThread;

    auto contexts = createIoContexts(workerCount);
    mach::detail::server::RoundRobinDistributor distributor(contexts);

    std::vector<std::atomic<std::size_t>> workerSelections(workerCount);

    for (auto& count : workerSelections) {
        count.store(0, std::memory_order_relaxed);
    }

    std::atomic<bool> invalidSelection{false};

    std::vector<std::thread> threads;
    threads.reserve(threadCount);

    for (std::size_t i = 0; i < threadCount; ++i) {
        threads.emplace_back([&] {
            for (std::size_t j = 0; j < selectionsPerThread; ++j) {
                auto& selected = distributor.select_worker();

                const auto it = std::find_if(
                    contexts.begin(),
                    contexts.end(),
                    [&selected](const auto& context) {
                        return context.get() == &selected;
                    });

                if (it == contexts.end()) {
                    invalidSelection.store(true, std::memory_order_relaxed);
                    continue;
                }

                const auto workerIndex =
                    static_cast<std::size_t>(std::distance(contexts.begin(), it));

                workerSelections[workerIndex].fetch_add(1, std::memory_order_relaxed);
            }
        });
    }

    for (auto& thread : threads) {
        thread.join();
    }

    REQUIRE_FALSE(invalidSelection.load(std::memory_order_relaxed));

    const auto expectedSelectionsPerWorker = totalExpectedSelections / workerCount;

    for (const auto& count : workerSelections) {
        REQUIRE(count.load(std::memory_order_relaxed) == expectedSelectionsPerWorker);
    }
}
