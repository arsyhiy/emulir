#include "s100_uart_card.hpp"
#include <mutex>

namespace altair::s100 {

bool UARTCard::selectsIO(std::uint8_t port) const noexcept {
    return port == basePort_ || port == static_cast<std::uint8_t>(basePort_ + 1);
}

std::uint8_t UARTCard::input(std::uint8_t port) {
    if (port == basePort_) {
        return readStatus();
    }
    if (port == static_cast<std::uint8_t>(basePort_ + 1)) {
        return readData();
    }
    return 0xFF;
}

void UARTCard::output(std::uint8_t port, std::uint8_t value) {
    if (port == static_cast<std::uint8_t>(basePort_ + 1)) {
        writeData(value);
    }
    // Status port is read-only.
}

void UARTCard::reset() {
    std::lock_guard<std::mutex> lock(mutex_);
    std::queue<std::uint8_t> empty;
    rxBuffer_.swap(empty);
    txBuffer_.swap(empty);
}

void UARTCard::receiveByte(std::uint8_t byte) {
    std::lock_guard<std::mutex> lock(mutex_);
    rxBuffer_.push(byte);
}

bool UARTCard::transmittedByte(std::uint8_t& byte) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (txBuffer_.empty()) {
        return false;
    }
    byte = txBuffer_.front();
    txBuffer_.pop();
    return true;
}

bool UARTCard::hasReceivedData() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return !rxBuffer_.empty();
}

bool UARTCard::hasTransmittedData() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return !txBuffer_.empty();
}

std::uint8_t UARTCard::readStatus() const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (mits88SIO_) {
        // MITS 88-SIO TX-ready is bit 7, active low; the transmitter is
        // immediately ready in this functional, baudless UART model.
        return static_cast<std::uint8_t>(rxBuffer_.empty() ? 0x01 : 0x00);
    }
    return static_cast<std::uint8_t>(
        (!rxBuffer_.empty() ? 0x01 : 0x00) | 0x02);
}

std::uint8_t UARTCard::readData() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (rxBuffer_.empty()) {
        return 0xFF;
    }
    std::uint8_t byte = rxBuffer_.front();
    rxBuffer_.pop();
    return mits88SIO_ ? static_cast<std::uint8_t>(byte & 0x7F) : byte;
}

void UARTCard::writeData(std::uint8_t value) {
    std::lock_guard<std::mutex> lock(mutex_);
    txBuffer_.push(mits88SIO_ ? static_cast<std::uint8_t>(value & 0x7F) : value);
}

} // namespace altair::s100
