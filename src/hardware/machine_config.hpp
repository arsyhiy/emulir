
#pragma once

#include <cstddef>
#include <cstdint>

namespace altair {

struct MachineConfig {
    std::size_t slotCount{8};
    std::uint64_t clockFrequency{2'000'000};

    std::size_t ramSlot{0};
    std::uint16_t ramBase{0x0000};
    std::size_t ramSize{256};

    bool installUART{true};
    std::size_t uartSlot{1};
    bool frontPanel{true};
};

} // namespace altair
