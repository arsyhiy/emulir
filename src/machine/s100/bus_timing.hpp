
#pragma once

#include "s100_card.hpp"

#include <cstdint>

namespace altair::s100 {

struct BusTiming {
    std::uint64_t totalTicks{0};
    std::uint64_t totalCycles{0};

    std::uint32_t baseCycleTicks{4};

    void advance(std::uint32_t ticks) noexcept {
        totalTicks += ticks;
    }

    void completeCycle(
        std::uint32_t waitStates = 0
    ) noexcept {
        totalTicks += baseCycleTicks + waitStates;
        totalCycles++;
    }

    void reset() noexcept {
        totalTicks = 0;
        totalCycles = 0;
    }
};

} // namespace altair::s100
