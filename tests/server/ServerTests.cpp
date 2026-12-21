
#include <catch2/catch_test_macros.hpp>

#include <mach/AppBuilder.hpp>
#include <mach/Context.hpp>

#include "support/BeastHttpClient.hpp"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace
{
    class ServerFixture {
    public:
        ServerFixture(std::uint16_t port, std::size_t threadCount)
            : app_(
                  mach::AppBuilder()
                      .port(port)
                      .threadCount(threadCount)
                      .installTerminateHandler(false)
                      .build()) {
            app_.mapGet("/health", [](mach::Context& context) {
                context.response.body("OK");
            });

            app_.mapGet("/worker", [](mach::Context& context) {
                context.response.body("Mach");
            });

            thread_ = std::thread([this] {
                app_.run();
            });

            waitUntilReady();
        }

        ~ServerFixture() {
            app_.stop();

            if (thread_.joinable()) {
                thread_.join();
            }
        }

        ServerFixture(const ServerFixture&) = delete;
        ServerFixture& operator=(const ServerFixture&) = delete;

    private:
        void waitUntilReady() {
            constexpr int attempts = 100;

            testing::http::BeastHttpClient client("127.0.0.1", app_.port());

            for (int i = 0; i < attempts; ++i) {
                try {
                    const auto response = client.get("/health");

                    if (response.statusCode() == 200 && response.body() == "OK") {
                        return;
                    }
                } catch (...) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(10));
                }
            }

            throw std::runtime_error("Mach test server failed to start");
        }

        mach::App app_;
        std::thread thread_;
    };
}

TEST_CASE("Server handles requests with a single worker", "[server]") {
    ServerFixture server(3144, 1);

    testing::http::BeastHttpClient client("127.0.0.1", 3144);

    const auto response = client.get("/health");

    REQUIRE(response.statusCode() == 200);
    REQUIRE(response.body() == "OK");
}

TEST_CASE("Server handles requests with multiple workers", "[server]") {
    ServerFixture server(3145, 4);

    testing::http::BeastHttpClient client("127.0.0.1", 3145);

    const auto response = client.get("/worker");

    REQUIRE(response.statusCode() == 200);
    REQUIRE(response.body() == "Mach");
}

TEST_CASE("Server handles concurrent connections with multiple workers", "[server]") {
    constexpr std::size_t clientCount = 8;
    constexpr std::size_t requestsPerClient = 25;

    ServerFixture server(3146, 4);

    std::atomic_size_t successfulRequests{0};

    std::vector<std::thread> clients;
    clients.reserve(clientCount);

    for (std::size_t i = 0; i < clientCount; ++i) {
        clients.emplace_back([&] {
            try {
                testing::http::BeastHttpClient client("127.0.0.1", 3146);

                for (std::size_t j = 0; j < requestsPerClient; ++j) {
                    const auto response = client.get("/health");

                    if (response.statusCode() == 200 && response.body() == "OK") {
                        successfulRequests.fetch_add(1, std::memory_order_relaxed);
                    }
                }
            } catch (...) {
                // Failed requests are reflected in the final count.
            }
        });
    }

    for (auto& client : clients) {
        client.join();
    }

    REQUIRE(successfulRequests.load() == clientCount * requestsPerClient);
}
