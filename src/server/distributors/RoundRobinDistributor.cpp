#include "RoundRobinDistributor.hpp"

#include <stdexcept>

namespace mach::detail::server
{
    RoundRobinDistributor::RoundRobinDistributor(
        std::vector<std::unique_ptr<boost::asio::io_context>>& io_contexts)
        : m_io_contexts(io_contexts) {
        if (m_io_contexts.empty()) {
            throw std::invalid_argument("RoundRobinDistributor requires at least one io_context");
        }
    }

    boost::asio::io_context& RoundRobinDistributor::select_worker() {
        const auto index =
            m_next_worker.fetch_add(1, std::memory_order_relaxed) % m_io_contexts.size();

        return *m_io_contexts[index];
    }
}
