#pragma once

#include "hardware/devices/uart.hpp"
#include "interfaces/serial/serial_device.hpp"

#include <cstdint>

namespace homecomputer {

class TerminalAdapter {
public:
    TerminalAdapter(UART& uart, SerialDevice& device)
        : uart_(uart), device_(device)
    {
    }

    void update()
    {
        std::uint8_t value = 0;

        while (device_.readByte(value)) {
            uart_.receiveByte(value);
        }

        while (uart_.readTransmitted(value)) {
            device_.receiveByte(value);
        }
    }

private:
    UART& uart_;
    SerialDevice& device_;
};

}
