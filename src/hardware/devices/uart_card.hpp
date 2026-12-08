#pragma once

#include "hardware/bus/s100_backplane.hpp"
#include "hardware/devices/uart.hpp"

namespace homecomputer::s100 {

// Compatibility card preserving the project's existing 0x50/0x51 UART map.
class UARTCard final : public Card {
public:
    UARTCard() = default;
    void attach(UART& uart) noexcept { uart_ = &uart; }

    [[nodiscard]] bool selectsIO(std::uint8_t port) const noexcept override;
    [[nodiscard]] std::uint8_t input(std::uint8_t port) override;
    void output(std::uint8_t port, std::uint8_t value) override;
    void reset() override;

private:
    UART* uart_{nullptr};
};

} // namespace homecomputer::s100
