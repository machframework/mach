#include "RoundRobinDistributor.hpp"

namespace mach::detail::server
{
    RoundRobinDistributor::RoundRobinDistributor(std::size_t worker_count)
        : m_worker_count(worker_count) {}

    std::size_t RoundRobinDistributor::select_worker() {
        return m_next_worker++ % m_worker_count;
    }
}
