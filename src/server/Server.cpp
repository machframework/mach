#include "Server.hpp"

#include <cstddef>
#include <exception>
#include <format>
#include <mutex>
#include <thread>
#include <vector>

#include <boost/asio/co_spawn.hpp>
#include <boost/asio/detached.hpp>

#include <mach/Logger.hpp>

#include "BeastListener.hpp"
#include "distributors/RoundRobinDistributor.hpp"

namespace mach::detail::server
{
    Server::Server(
        AppOptions&& appOptions,
        di::Container container,
        middleware::MiddlewarePipeline middlewarePipeline,
        const mach::Logger& logger)
        : m_appOptions(std::move(appOptions)), m_endpoint(
                                                   boost::asio::ip::make_address(m_appOptions.host),
                                                   static_cast<std::uint16_t>(m_appOptions.port)),
          m_runtime(m_appOptions, std::move(container), std::move(middlewarePipeline), logger),
          m_logger(logger) {}

    std::string Server::host() const noexcept {
        return m_appOptions.host;
    }

    std::uint16_t Server::port() const noexcept {
        return static_cast<std::uint16_t>(m_appOptions.port);
    }

    std::size_t Server::threadCount() const noexcept {
        return m_appOptions.threadCount;
    }

    void Server::initialize() {
        m_io_contexts.reserve(m_appOptions.threadCount);

        constexpr auto asioConfig =
            "scheduler.concurrency_hint=1\n"
            "reactor.preallocated_io_objects=32";

        for (std::size_t i = 0; i < m_appOptions.threadCount; ++i) {
            m_io_contexts.push_back(
                std::make_unique<net::io_context>(
                    net::config_from_string{asioConfig}));
        }

        m_work_guards.reserve(m_appOptions.threadCount);

        for (auto& ioc : m_io_contexts) {
            m_work_guards.emplace_back(net::make_work_guard(*ioc));
        }

        m_connectionDistributor = std::make_unique<RoundRobinDistributor>(m_io_contexts);

        m_listener = std::make_shared<BeastListener>(
            m_appOptions,
            m_endpoint,
            *m_io_contexts.front(),
            *m_connectionDistributor,
            m_runtime,
            m_requestAdapter,
            m_responseAdapter,
            m_logger);

        m_appOptions.port = m_listener->port();

        m_signals = std::make_unique<net::signal_set>(m_io_contexts[0]->get_executor(), SIGINT, SIGTERM);
        m_signals->async_wait([this](boost::system::error_code ec, int) {
            if (!ec) {
                stop();
            }
        });

        net::co_spawn(*m_io_contexts[0], m_listener->run(), net::detached);
    }

    void Server::run() {
        // Run the I/O service on the requested number of threads
        std::vector<std::thread> threads;
        threads.reserve(m_appOptions.threadCount - 1);

        m_logger.info(
            "Starting Mach server at http://{}:{} with {} threads",
            host(),
            port(),
            threadCount());

        std::mutex exceptionMutex;
        std::exception_ptr iocException = nullptr;

        auto runIoContext = [&](net::io_context& ioc) {
            try {
                ioc.run();
            } catch (...) {
                {
                    std::lock_guard lock(exceptionMutex);

                    if (!iocException) {
                        iocException = std::current_exception();
                    }
                }

                stop_all_io_contexts();
            }
        };

        for (std::size_t i = 1; i < m_appOptions.threadCount; ++i) {
            threads.emplace_back([&, ioc = m_io_contexts[i].get()] {
                runIoContext(*ioc);
            });
        }

        // Run main thread
        runIoContext(*m_io_contexts[0]);

        // Join threads
        for (auto& thread : threads) {
            if (thread.joinable()) {
                thread.join();
            }
        }

        if (iocException) {
            std::rethrow_exception(iocException);
        }
    }

    void Server::stop() {
        m_listener->stop();
        stop_all_io_contexts();
    }

    void Server::stop_all_io_contexts() {
        for (auto& ioc : m_io_contexts) {
            ioc->stop();
        }
    }
}
