
#pragma once

#include "s100_bus_master.hpp"

#include "s100_card.hpp"

#include <cstddef>
#include <vector>

namespace altair::s100 {

class S100Bus;

class BusArbiter {
public:
    enum class Priority {
        Low = 0,
        Normal = 1,
        High = 2,
        Critical = 3
    };

    struct Request {
        BusMaster* master{nullptr};
        Priority priority{Priority::Normal};
        std::size_t sequence{0};
    };

    // Register a bus master.
    [[nodiscard]] bool registerMaster(
        BusMaster& master,
        Priority priority = Priority::Normal
    );

    // Remove a registered bus master.
    void unregisterMaster(BusMaster& master);

    // Request bus ownership.
    void requestBus(BusMaster& master);

    // Cancel a pending request.
    void cancelRequest(BusMaster& master);

    // Select and grant the next master.
    [[nodiscard]] BusMaster* arbitrate();

    // Release current bus ownership.
    void releaseBus();

    [[nodiscard]] BusMaster* activeMaster() const noexcept;

    [[nodiscard]] bool hasRequests() const noexcept;

    void reset();

private:
    [[nodiscard]] Request* selectNextRequest() noexcept;

private:
    std::vector<Request> requests_;

    BusMaster* activeMaster_{nullptr};

    std::size_t nextSequence_{0};
};

} // namespace altair::s100
