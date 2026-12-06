

#include "hardware/devices/uart.hpp"

#include <mutex>

namespace homecomputer {

void UART::writeData(std::uint8_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    tx_buffer_.push(value);
}

bool UART::readData(std::uint8_t& value)
{
    std::lock_guard<std::mutex> lock(mutex_);

    if (rx_buffer_.empty()) {
        return false;
    }

    value = rx_buffer_.front();
    rx_buffer_.pop();

    return true;
}

void UART::receiveByte(std::uint8_t value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    rx_buffer_.push(value);
}

bool UART::readTransmitted(std::uint8_t& value)
{
    std::lock_guard<std::mutex> lock(mutex_);

    if (tx_buffer_.empty()) {
        return false;
    }

    value = tx_buffer_.front();
    tx_buffer_.pop();

    return true;
}

std::uint8_t UART::status() const noexcept
{
    std::lock_guard<std::mutex> lock(mutex_);

    std::uint8_t result = 0;

    if (!rx_buffer_.empty()) {
        result |= 0x01;
    }

    // TX always ready.
    result |= 0x02;

    return result;
}

void UART::reset()
{
    std::lock_guard<std::mutex> lock(mutex_);

    rx_buffer_ = {};
    tx_buffer_ = {};
}

}

// #include "hardware/devices/uart.hpp"
// 
// #include <mutex>
// 
// namespace homecomputer {
// 
// void UART::writeData(std::uint8_t value)
// {
//     std::lock_guard<std::mutex> lock(mutex_);
//     tx_buffer_.push(value);
// }
// 
// bool UART::readData(std::uint8_t& value)
// {
//     std::lock_guard<std::mutex> lock(mutex_);
// 
//     if (rx_buffer_.empty()) {
//         return false;
//     }
// 
//     value = rx_buffer_.front();
//     rx_buffer_.pop();
// 
//     return true;
// }
// 
// void UART::receiveByte(std::uint8_t value)
// {
//     std::lock_guard<std::mutex> lock(mutex_);
//     rx_buffer_.push(value);
// }
// 
// bool UART::readTransmitted(std::uint8_t& value)
// {
//     std::lock_guard<std::mutex> lock(mutex_);
// 
//     if (tx_buffer_.empty()) {
//         return false;
//     }
// 
//     value = tx_buffer_.front();
//     tx_buffer_.pop();
// 
//     return true;
// }
// 
// std::uint8_t UART::status() const noexcept
// {
//     std::lock_guard<std::mutex> lock(mutex_);
// 
//     std::uint8_t result = 0;
// 
//     if (!rx_buffer_.empty()) {
//         result |= 0x01;
//     }
// 
//     // TX always ready.
//     result |= 0x02;
// 
//     return result;
// }
// 
// void UART::reset()
// {
//     std::lock_guard<std::mutex> lock(mutex_);
// 
//     rx_buffer_ = {};
//     tx_buffer_ = {};
// }
// 
// }

// #include "hardware/devices/uart.hpp"
// 
// namespace homecomputer {
// 
// void UART::writeData(std::uint8_t value)
// {
//     tx_buffer_.push(value);
// }
// 
// bool UART::readData(std::uint8_t& value)
// {
//     if (rx_buffer_.empty()) {
//         return false;
//     }
// 
//     value = rx_buffer_.front();
//     rx_buffer_.pop();
// 
//     return true;
// }
// 
// void UART::receiveByte(std::uint8_t value)
// {
//     rx_buffer_.push(value);
// }
// 
// bool UART::readTransmitted(std::uint8_t& value)
// {
//     if (tx_buffer_.empty()) {
//         return false;
//     }
// 
//     value = tx_buffer_.front();
//     tx_buffer_.pop();
// 
//     return true;
// }
// 
// std::uint8_t UART::status() const noexcept
// {
//     std::uint8_t result = 0;
// 
//     if (!rx_buffer_.empty()) {
//         result |= 0x01;
//     }
// 
//     // В этой упрощённой модели TX всегда готов.
//     result |= 0x02;
// 
//     return result;
// }
// 
// void UART::reset()
// {
//     rx_buffer_ = {};
//     tx_buffer_ = {};
// }
// 
// }
