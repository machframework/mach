#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include <boost/asio/executor_work_guard.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/address.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/signal_set.hpp>

#include <mach/AppOptions.hpp>

#include <mach/detail/di/Container.hpp>
#include <mach/detail/middleware/MiddlewarePipeline.hpp>

#include "adapter/inbound/BeastRequestAdapter.hpp"
#include "adapter/outbound/BeastResponseAdapter.hpp"
#include "application/Runtime.hpp"
#include "distributors/ConnectionDistributor.hpp"

namespace mach
{
    class Logger;
}

namespace mach::detail::server
{
    namespace net = boost::asio;

    class BeastListener;

    class Server {

    public:
        Server(
            AppOptions&& appOptions,
            di::Container container,
            middleware::MiddlewarePipeline middlewarePipeline,
            const mach::Logger& logger);

        ~Server() = default;

        std::string host() const noexcept;
        std::uint16_t port() const noexcept;
        std::size_t threadCount() const noexcept;

        void initialize();
        void run();
        void stop();

    private:
        void stop_all_io_contexts();

        AppOptions m_appOptions;

        boost::asio::ip::tcp::endpoint m_endpoint;
        std::vector<std::unique_ptr<net::io_context>> m_io_contexts;
        std::vector<net::executor_work_guard<net::io_context::executor_type>> m_work_guards;
        std::unique_ptr<ConnectionDistributor> m_connectionDistributor;
        std::shared_ptr<BeastListener> m_listener;
        std::unique_ptr<net::signal_set> m_signals;

        application::Runtime m_runtime;
        detail::http::adapter::BeastRequestAdapter m_requestAdapter;
        detail::http::adapter::BeastResponseAdapter m_responseAdapter;

        const mach::Logger& m_logger;
    };
}
