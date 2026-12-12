#include "machine/cards/s100_uart_card.hpp"
#include "machine/s100/s100_bus.hpp"

#include <cassert>
#include <cstdint>

int main() {
    altair::s100::S100Bus bus;
    auto sio = std::make_unique<altair::s100::UARTCard>(true);
    auto* uart = sio.get();
    assert(bus.installCard(0, std::move(sio)));

    bus.setSenseSwitches(0x00);
    assert(bus.input(0xFF) == 0x00);
    assert((bus.input(0x00) & 0x80) == 0x00); // TX ready is active low.
    assert((bus.input(0x00) & 0x01) == 0x01); // No RX character.

    uart->receiveByte(0xC1);
    assert((bus.input(0x00) & 0x01) == 0x00); // RX ready is active low.
    assert(bus.input(0x01) == 0x41); // 7-bit serial data.
    assert((bus.input(0x00) & 0x01) == 0x01);
    bus.output(0x01, 0xC2);
    std::uint8_t transmitted = 0;
    assert(uart->transmittedByte(transmitted));
    assert(transmitted == 0x42);

    assert(!uart->selectsIO(0x50));

    auto sio2 = std::make_unique<altair::s100::UARTCard>(false, 0x10);
    auto* uart2 = sio2.get();
    assert(bus.installCard(1, std::move(sio2)));
    assert(uart2->selectsIO(0x10));
    uart2->receiveByte(0x41);
    assert((bus.input(0x10) & 0x03) == 0x03);
    assert(bus.input(0x11) == 0x41);
    assert((bus.input(0x10) & 0x03) == 0x02);
    bus.output(0x10, 0x03); // MC6850 master reset on the status/control port.
    assert((bus.input(0x10) & 0x03) == 0x02);
    return 0;
}
