
#include "hardware/bus/bus.hpp"
#include "hardware/devices/uart.hpp"

#include "hardware/devices/uart_card.hpp"
#include <cassert>
#include <array>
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

    assert(bus.s100Backplane().cardInSlot(0) != nullptr);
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

    class ConflictingCard final : public homecomputer::s100::Card {
    public:
        bool selectsIO(std::uint8_t port) const noexcept override { return port == 0x50; }
        std::uint8_t input(std::uint8_t) override { return 0; }
        void output(std::uint8_t, std::uint8_t) override {}
    } conflict;
    assert(bus.s100Backplane().install(2, conflict));
    bool conflictDetected = false;
    try {
        static_cast<void>(bus.input(0x50));
    } catch (const std::logic_error&) {
        conflictDetected = true;
    }
    assert(conflictDetected);

    class MemoryCard final : public homecomputer::s100::Card {
    public:
        explicit MemoryCard(std::uint16_t address) : address_(address) {}
        bool selectsIO(std::uint8_t) const noexcept override { return false; }
        std::uint8_t input(std::uint8_t) override { return 0xFF; }
        void output(std::uint8_t, std::uint8_t) override {}
        bool selectsMemory(std::uint16_t address) const noexcept override {
            return address == address_;
        }
        std::uint8_t readMemory(std::uint16_t) override { return value; }
        void writeMemory(std::uint16_t, std::uint8_t byte) override { value = byte; }
        std::uint8_t value{0xA5};
    private:
        std::uint16_t address_;
    };

    homecomputer::s100::Backplane memoryBackplane;
    MemoryCard memoryCard(0x1234);
    assert(memoryBackplane.install(0, memoryCard));
    assert(memoryBackplane.readMemory(0x1234) == 0xA5);
    assert(memoryBackplane.readMemory(0x1235) == 0xFF);
    memoryBackplane.writeMemory(0x1234, 0x5A);
    assert(memoryBackplane.readMemory(0x1234) == 0x5A);

    MemoryCard overlappingMemoryCard(0x1234);
    assert(memoryBackplane.install(1, overlappingMemoryCard));
    bool memoryConflictDetected = false;
    try {
        static_cast<void>(memoryBackplane.readMemory(0x1234));
    } catch (const std::logic_error&) {
        memoryConflictDetected = true;
    }
    assert(memoryConflictDetected);

    std::array<std::uint8_t, 256> ramStorage{};
    homecomputer::s100::RAMCard sizedRAM(ramStorage.data(), 0x0000, ramStorage.size());
    assert(sizedRAM.selectsMemory(0x0000));
    assert(sizedRAM.selectsMemory(0x00FF));
    assert(!sizedRAM.selectsMemory(0x0100));
    sizedRAM.writeMemory(0x00FF, 0xC3);
    assert(sizedRAM.readMemory(0x00FF) == 0xC3);
    homecomputer::Bus altairBus(homecomputer::Bus::Profile::Altair8800Base);
    assert(altairBus.profile() == homecomputer::Bus::Profile::Altair8800Base);
    assert(altairBus.s100Backplane().cardInSlot(0) == nullptr);
    assert(altairBus.s100Backplane().cardInSlot(1) != nullptr);
    assert(altairBus.memoryWritable(0x0000));
    assert(altairBus.memoryWritable(0x00FF));
    assert(!altairBus.memoryWritable(0x0100));
    assert(altairBus.read(0x0100) == 0xFF);
    altairBus.write(0x0000, 0x76);
    altairBus.write(0x00FF, 0xC3);
    altairBus.write(0x0100, 0x5A);
    assert(altairBus.read(0x0000) == 0x76);
    assert(altairBus.read(0x00FF) == 0xC3);
    assert(altairBus.read(0x0100) == 0xFF);
    assert(altairBus.input(0x50) == 0xFF);

    homecomputer::Bus homeBus;
    assert(homeBus.profile() == homecomputer::Bus::Profile::HomeComputer);
    assert(homeBus.s100Backplane().cardInSlot(0) != nullptr);
    assert(!homeBus.memoryWritable(0x2FFF));
    assert(homeBus.memoryWritable(0x3000));


    std::cout << "Bus + UART tests passed!\n";

    return 0;
}
