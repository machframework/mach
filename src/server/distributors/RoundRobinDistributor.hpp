#pragma once

#include "ConnectionDistributor.hpp"

namespace mach::detail::server
{
    class RoundRobinDistributor final : public ConnectionDistributor {

    public:
        explicit RoundRobinDistributor(std::size_t worker_count);

        std::size_t select_worker() override;

    private:
        std::size_t m_worker_count;
        std::size_t m_next_worker = 0;
    };
}