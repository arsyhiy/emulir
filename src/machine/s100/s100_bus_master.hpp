
#pragma once

#include <cstdint>

namespace altair::s100 {

class S100Bus;

// Components capable of initiating bus cycles.
class BusMaster {
public:
    virtual ~BusMaster() = default;

    // Called when the master is granted bus ownership.
    virtual void executeBusCycle(S100Bus& bus) = 0;

    // Indicates whether the master currently requests the bus.
    [[nodiscard]]
    virtual bool requestsBus() const noexcept = 0;

    // Called when bus ownership is granted.
    virtual void onBusGranted() {}

    // Called when bus ownership is released.
    virtual void onBusReleased() {}
};

} // namespace altair::s100
