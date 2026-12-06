


#pragma once

#include <cstdint>
#include <mutex>
#include <queue>

namespace homecomputer {

class UART {
public:
    // CPU -> UART TX
    void writeData(std::uint8_t value);

    // UART RX -> CPU
    bool readData(std::uint8_t& value);

    // Terminal -> UART RX
    void receiveByte(std::uint8_t value);

    // UART TX -> Terminal
    bool readTransmitted(std::uint8_t& value);

    std::uint8_t status() const noexcept;

    void reset();

private:
    mutable std::mutex mutex_;

    std::queue<std::uint8_t> rx_buffer_;
    std::queue<std::uint8_t> tx_buffer_;
};

}



// #pragma once
// 
// #include <cstdint>
// #include <mutex>
// #include <queue>
// 
// namespace homecomputer {
// 
// class UART {
// public:
//     // CPU -> UART TX
//     void writeData(std::uint8_t value);
// 
//     // UART RX -> CPU
//     bool readData(std::uint8_t& value);
// 
//     // Terminal -> UART RX
//     void receiveByte(std::uint8_t value);
// 
//     // UART TX -> Terminal
//     bool readTransmitted(std::uint8_t& value);
// 
//     std::uint8_t status() const noexcept;
// 
//     void reset();
// 
// private:
//     mutable std::mutex mutex_;
// 
//     std::queue<std::uint8_t> rx_buffer_;
//     std::queue<std::uint8_t> tx_buffer_;
// };
// 
// }

// #pragma once
// 
// #include <cstdint>
// #include <queue>
// 
// namespace homecomputer {
// 
// class UART {
// public:
//     // CPU -> UART
//     void writeData(std::uint8_t value);
// 
//     // UART -> CPU
//     bool readData(std::uint8_t& value);
// 
//     // Terminal -> UART RX
//     void receiveByte(std::uint8_t value);
// 
//     // UART TX -> Terminal
//     bool readTransmitted(std::uint8_t& value);
// 
//     std::uint8_t status() const noexcept;
// 
//     void reset();
// 
// private:
//     std::queue<std::uint8_t> rx_buffer_;
//     std::queue<std::uint8_t> tx_buffer_;
// };
// 
// }
