#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/address.hpp>
#include <boost/asio/ip/tcp.hpp>

#include <mach/AppOptions.hpp>

#include <mach/detail/di/Container.hpp>
#include <mach/detail/middleware/MiddlewarePipeline.hpp>

#include "adapter/inbound/BeastRequestAdapter.hpp"
#include "adapter/outbound/BeastResponseAdapter.hpp"
#include "application/Runtime.hpp"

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

        void run();
        void stop();

    private:
        void stop_all_io_contexts();

        AppOptions m_appOptions;

        boost::asio::ip::tcp::endpoint m_endpoint;
        std::vector<std::unique_ptr<net::io_context>> m_io_contexts;
        std::shared_ptr<BeastListener> m_listener;

        application::Runtime m_runtime;
        detail::http::adapter::BeastRequestAdapter m_requestAdapter;
        detail::http::adapter::BeastResponseAdapter m_responseAdapter;

        const mach::Logger& m_logger;
    };
}
