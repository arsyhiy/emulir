
#include "hardware/bus/bus.hpp"
#include "hardware/devices/uart.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>

int main()
{
    homecomputer::Bus bus;
    homecomputer::UART uart;

    // Подключаем только UART.
    bus.connect(
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        &uart
    );

    // ----------------------------------------
    // 1. Начальное состояние
    // ----------------------------------------

    assert(bus.input(0x50) == 0x02);

    // ----------------------------------------
    // 2. Terminal -> UART -> Bus -> CPU
    // ----------------------------------------

    uart.receiveByte('A');
    uart.receiveByte('B');

    assert(bus.input(0x50) == 0x03);

    assert(bus.input(0x51) == 'A');
    assert(bus.input(0x51) == 'B');

    assert(bus.input(0x50) == 0x02);

    // ----------------------------------------
    // 3. CPU -> Bus -> UART -> Terminal
    // ----------------------------------------

    bus.output(0x51, 'X');
    bus.output(0x51, 'Y');

    std::uint8_t value = 0;

    assert(uart.readTransmitted(value));
    assert(value == 'X');

    assert(uart.readTransmitted(value));
    assert(value == 'Y');

    assert(!uart.readTransmitted(value));

    // ----------------------------------------
    // 4. Проверка Status
    // ----------------------------------------

    uart.receiveByte('Z');

    assert(bus.input(0x50) == 0x03);
    assert(bus.input(0x51) == 'Z');
    assert(bus.input(0x50) == 0x02);

    std::cout << "Bus + UART tests passed!\n";

    return 0;
}
