/*
  s100_uart_card.cpp: uart card on s-100 
*/

#pragma once

#include <cstdint>
#include <queue>
#include <mutex>


#include "../s100/s100_card.hpp"

namespace altair::s100 {

// UART card profiles: MITS 88-SIO (active-low single status, ports 0x00/0x01)
// or functional MITS 88-2SIO (MC6850-style status/control, ports 0x10/0x11).
class UARTCard : public IOCard {
public:
    explicit UARTCard(bool mits88SIO = false, std::uint8_t basePort = 0x00) noexcept
        : mits88SIO_(mits88SIO), basePort_(basePort) {}


    UARTCard(const UARTCard&) = delete;
    UARTCard& operator=(const UARTCard&) = delete;

    // IOCard interface
    [[nodiscard]] bool selectsIO(std::uint8_t port) const noexcept override;

    [[nodiscard]] std::uint8_t input(std::uint8_t port) override;

    void output(std::uint8_t port, std::uint8_t value) override;

    // S100Card interface
    void reset() override;

    // Data flow: external -> machine
    void receiveByte(std::uint8_t byte);

    // Data flow: machine -> external
    [[nodiscard]] bool transmittedByte(std::uint8_t& byte);

    // Status queries
    [[nodiscard]] bool hasReceivedData() const noexcept;
    [[nodiscard]] bool hasTransmittedData() const noexcept;

private:
    // Port 0x50: Status register (read-only)
    //   bit 0: RX data ready
    //   bit 1: TX ready
    [[nodiscard]] std::uint8_t readStatus() const;

    // Port 0x51: Data register (read/write)
    [[nodiscard]] std::uint8_t readData();
    void writeData(std::uint8_t value);

    bool mits88SIO_{false};
    std::uint8_t basePort_{0x00};
    mutable std::mutex mutex_;
    std::queue<std::uint8_t> rxBuffer_;  // Data from outside -> CPU
    std::queue<std::uint8_t> txBuffer_;  // Data from CPU -> outside
};

} // namespace altair::s100
