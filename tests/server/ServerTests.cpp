
#include <catch2/catch_test_macros.hpp>

#include <mach/AppBuilder.hpp>
#include <mach/Context.hpp>

#include "support/BeastHttpClient.hpp"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <exception>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace
{
    using namespace std::chrono_literals;

    class ServerFixture {
    public:
        explicit ServerFixture(std::size_t threadCount)
            : app_(
                  mach::AppBuilder()
                      .port(0)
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
                try {
                    app_.run();
                } catch (...) {
                    runException_ = std::current_exception();
                }

                runReturned_.store(true, std::memory_order_release);
            });

            try {
                waitUntilReady();
            } catch (...) {
                stop();
                throw;
            }
        }

        ~ServerFixture() {
            stop();
        }

        ServerFixture(const ServerFixture&) = delete;
        ServerFixture& operator=(const ServerFixture&) = delete;

        void stop() {
            if (thread_.joinable()) {
                app_.stop();
                thread_.join();
            }
        }

        [[nodiscard]] bool runReturned() const noexcept {
            return runReturned_.load(std::memory_order_acquire);
        }

        void rethrowRunException() const {
            if (runException_) {
                std::rethrow_exception(runException_);
            }
        }

        [[nodiscard]] std::uint16_t port() const noexcept {
            return app_.port();
        }

    private:
        void waitUntilReady() {
            constexpr int attempts = 100;

            for (int i = 0; i < attempts; ++i) {
                if (runReturned()) {
                    rethrowRunException();
                    throw std::runtime_error("Mach server stopped before becoming ready");
                }

                const auto port = app_.port();
                if (port == 0) {
                    std::this_thread::sleep_for(10ms);
                    continue;
                }

                try {
                    testing::http::BeastHttpClient client("127.0.0.1", port);
                    const auto response = client.get("/health");

                    if (response.statusCode() == 200 && response.body() == "OK") {
                        return;
                    }
                } catch (...) {
                    std::this_thread::sleep_for(10ms);
                }
            }

            throw std::runtime_error("Mach test server failed to start");
        }

        mach::App app_;
        std::thread thread_;
        std::atomic<bool> runReturned_{false};
        std::exception_ptr runException_;
    };
}

TEST_CASE("Server handles requests with a single worker", "[server]") {
    ServerFixture server(1);

    REQUIRE(server.port() != 0);
    testing::http::BeastHttpClient client("127.0.0.1", server.port());

    const auto response = client.get("/health");

    REQUIRE(response.statusCode() == 200);
    REQUIRE(response.body() == "OK");
}

TEST_CASE("Server handles concurrent connections with a single worker", "[server]") {
    constexpr std::size_t clientCount = 8;
    constexpr std::size_t requestsPerClient = 25;

    ServerFixture server(1);

    std::atomic_size_t successfulRequests{0};
    std::atomic_size_t failedClients{0};

    std::vector<std::thread> clients;
    clients.reserve(clientCount);

    for (std::size_t i = 0; i < clientCount; ++i) {
        clients.emplace_back([&] {
            try {
                testing::http::BeastHttpClient client("127.0.0.1", server.port());

                for (std::size_t j = 0; j < requestsPerClient; ++j) {
                    const auto response = client.get("/health");

                    if (response.statusCode() == 200 && response.body() == "OK") {
                        successfulRequests.fetch_add(1, std::memory_order_relaxed);
                    }
                }
            } catch (...) {
                failedClients.fetch_add(1, std::memory_order_relaxed);
            }
        });
    }

    for (auto& client : clients) {
        client.join();
    }

    REQUIRE(failedClients.load() == 0);
    REQUIRE(successfulRequests.load() == clientCount * requestsPerClient);
}

TEST_CASE("Server handles requests with multiple workers", "[server]") {
    ServerFixture server(4);

    testing::http::BeastHttpClient client("127.0.0.1", server.port());

    const auto response = client.get("/worker");

    REQUIRE(response.statusCode() == 200);
    REQUIRE(response.body() == "Mach");
}

TEST_CASE("Server handles concurrent connections with multiple workers", "[server]") {
    constexpr std::size_t clientCount = 8;
    constexpr std::size_t requestsPerClient = 25;

    ServerFixture server(4);

    std::atomic_size_t successfulRequests{0};
    std::atomic_size_t failedClients{0};

    std::vector<std::thread> clients;
    clients.reserve(clientCount);

    for (std::size_t i = 0; i < clientCount; ++i) {
        clients.emplace_back([&] {
            try {
                testing::http::BeastHttpClient client("127.0.0.1", server.port());

                for (std::size_t j = 0; j < requestsPerClient; ++j) {
                    const auto response = client.get("/health");

                    if (response.statusCode() == 200 && response.body() == "OK") {
                        successfulRequests.fetch_add(1, std::memory_order_relaxed);
                    }
                }
            } catch (...) {
                failedClients.fetch_add(1, std::memory_order_relaxed);
            }
        });
    }

    for (auto& client : clients) {
        client.join();
    }

    REQUIRE(failedClients.load() == 0);
    REQUIRE(successfulRequests.load() == clientCount * requestsPerClient);
}

TEST_CASE("Server stops cleanly with multiple workers", "[server][lifecycle]") {
    ServerFixture server(4);

    server.stop();

    REQUIRE(server.runReturned());
    REQUIRE_NOTHROW(server.rethrowRunException());
}

TEST_CASE("Server stops cleanly while idle", "[server][lifecycle]") {
    ServerFixture server(4);

    // The readiness request has completed; no clients remain connected.
    server.stop();

    REQUIRE(server.runReturned());
    REQUIRE_NOTHROW(server.rethrowRunException());
}

TEST_CASE("Server stop can be called multiple times", "[server][lifecycle]") {
    ServerFixture server(4);

    REQUIRE_NOTHROW(server.stop());
    REQUIRE_NOTHROW(server.stop());

    REQUIRE(server.runReturned());
    REQUIRE_NOTHROW(server.rethrowRunException());
}


TEST_CASE("Server stops cleanly after concurrent request activity", "[server][lifecycle]") {
    constexpr std::size_t clientCount = 8;
    constexpr std::size_t requestsPerClient = 25;

    ServerFixture server(4);

    std::atomic_size_t successfulRequests{0};

    std::vector<std::thread> clients;
    clients.reserve(clientCount);

    for (std::size_t i = 0; i < clientCount; ++i) {
        clients.emplace_back([&] {
            try {
                testing::http::BeastHttpClient client("127.0.0.1", server.port());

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

    REQUIRE_NOTHROW(server.stop());
    REQUIRE(server.runReturned());
    REQUIRE_NOTHROW(server.rethrowRunException());
}


TEST_CASE("Server supports repeated start and stop cycles", "[server][lifecycle]") {
    constexpr std::size_t cycleCount = 3;

    for (std::size_t i = 0; i < cycleCount; ++i) {
        ServerFixture server(4);

        testing::http::BeastHttpClient client("127.0.0.1", server.port());

        const auto response = client.get("/health");

        REQUIRE(response.statusCode() == 200);
        REQUIRE(response.body() == "OK");

        REQUIRE_NOTHROW(server.stop());
        REQUIRE(server.runReturned());
        REQUIRE_NOTHROW(server.rethrowRunException());
    }
}
