#pragma once

#include "hardware/cards/s100_uart_card.hpp"

#include <atomic>

namespace terminal {

class SerialBridge {
public:
    explicit SerialBridge(altair::s100::UARTCard& uart) noexcept;
    void run(const std::atomic<bool>& stopRequested);

private:
    altair::s100::UARTCard& uart_;
};

} // namespace terminal
