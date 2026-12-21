#pragma once

#include "ConnectionDistributor.hpp"

#include <atomic>
#include <memory>
#include <vector>

namespace mach::detail::server
{
    class RoundRobinDistributor final : public ConnectionDistributor {
    
    public:
        explicit RoundRobinDistributor(
            std::vector<std::unique_ptr<boost::asio::io_context>>& io_contexts);

        boost::asio::io_context& select_worker() override;

    private:
        std::vector<std::unique_ptr<boost::asio::io_context>>& m_io_contexts;
        std::atomic_size_t m_next_worker{0};
    };
}
