#pragma once

#include <cstddef>

class ConnectionDistributor {

public:
    virtual ~ConnectionDistributor() = default;

    virtual std::size_t select_worker() = 0;
};
