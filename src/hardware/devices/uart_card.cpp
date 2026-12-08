#include "hardware/devices/uart_card.hpp"

namespace homecomputer::s100 {

bool UARTCard::selectsIO(std::uint8_t port) const noexcept {
    return port == 0x50 || port == 0x51;
}

std::uint8_t UARTCard::input(std::uint8_t port) {
    if (!uart_) {
        return 0xFF;
    }
    if (port == 0x50) {
        return uart_->status();
    }
    std::uint8_t value = 0;
    return uart_->readData(value) ? value : 0x00;
}

void UARTCard::output(std::uint8_t port, std::uint8_t value) {
    if (uart_ && port == 0x51) {
        uart_->writeData(value);
    }
}

void UARTCard::reset() {
    if (uart_) {
        uart_->reset();
    }
}
} // namespace homecomputer::s100
