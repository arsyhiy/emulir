
#pragma once

#include <cstdint>

namespace altair::s100 {

enum class BusCycleType {
    None,

    MemoryRead,
    MemoryWrite,

    IORead,
    IOWrite,

    InterruptAcknowledge,

    DMARead,
    DMAWrite
};

struct S100Signals {
    // Address and data lines
    std::uint16_t address{0};
    std::uint8_t data{0};

    // Bus cycle control
    bool memoryRead{false};
    bool memoryWrite{false};

    bool ioRead{false};
    bool ioWrite{false};

    bool interruptAcknowledge{false};

    // Arbitration
    bool hold{false};
    bool hlda{false};

    // Wait state
    bool wait{false};

    // Interrupt
    bool interruptRequest{false};

    // Reset
    bool reset{false};

    // Current operation
    BusCycleType cycle{BusCycleType::None};
};

} // namespace altair::s100
