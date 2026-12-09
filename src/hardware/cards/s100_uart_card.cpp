#include "s100_uart_card.hpp"
#include <mutex>

namespace altair::s100 {

bool UARTCard::selectsIO(std::uint8_t port) const noexcept {
    return port == 0x00 || port == 0x01;
}

std::uint8_t UARTCard::input(std::uint8_t port) {
    if (port == 0x00) {
        return readStatus();
    } else if (port == 0x01) {
        return readData();
    }
    return 0xFF;
}

void UARTCard::output(std::uint8_t port, std::uint8_t value) {
    if (port == 0x01) {
        writeData(value);
    }
    // Port 0x00 is read-only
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
    std::uint8_t status = 0x02;  // TX always ready
    if (!rxBuffer_.empty()) {
        status |= 0x01;  // RX data ready
    }
    return status;
}

std::uint8_t UARTCard::readData() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (rxBuffer_.empty()) {
        return 0xFF;
    }
    std::uint8_t byte = rxBuffer_.front();
    rxBuffer_.pop();
    return byte;
}

void UARTCard::writeData(std::uint8_t value) {
    std::lock_guard<std::mutex> lock(mutex_);
    txBuffer_.push(value);
}

} // namespace altair::s100
