#pragma once

#include <boost/asio/io_context.hpp>

namespace mach::detail::server
{
    class ConnectionDistributor {
    
    public:
        virtual ~ConnectionDistributor() = default;

        virtual boost::asio::io_context& select_worker() = 0;
    };
}
