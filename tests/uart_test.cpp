#include "hardware/devices/uart.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>

int main()
{
    homecomputer::UART uart;

    std::uint8_t value = 0;

    // ------------------------------------------------
    // 1. Проверка начального состояния
    // ------------------------------------------------

    assert(uart.status() == 0x02);

    // RX пуст, TX готов.

    // ------------------------------------------------
    // 2. Terminal -> UART -> CPU
    // ------------------------------------------------

    uart.receiveByte('A');
    uart.receiveByte('B');
    uart.receiveByte('C');

    assert(uart.status() == 0x03);

    assert(uart.readData(value));
    assert(value == 'A');

    assert(uart.readData(value));
    assert(value == 'B');

    assert(uart.readData(value));
    assert(value == 'C');

    assert(!uart.readData(value));

    assert(uart.status() == 0x02);

    // ------------------------------------------------
    // 3. CPU -> UART -> Terminal
    // ------------------------------------------------

    uart.writeData('X');
    uart.writeData('Y');
    uart.writeData('Z');

    assert(uart.readTransmitted(value));
    assert(value == 'X');

    assert(uart.readTransmitted(value));
    assert(value == 'Y');

    assert(uart.readTransmitted(value));
    assert(value == 'Z');

    assert(!uart.readTransmitted(value));

    // ------------------------------------------------
    // 4. Проверка reset()
    // ------------------------------------------------

    uart.receiveByte('R');
    uart.writeData('T');

    uart.reset();

    assert(uart.status() == 0x02);
    assert(!uart.readData(value));
    assert(!uart.readTransmitted(value));

    std::cout << "UART tests passed!\n";

    return 0;
}
