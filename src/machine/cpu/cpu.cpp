#include "cpu.hpp"

namespace altair {

namespace {

std::uint8_t cpuReadByte(void* userdata, std::uint16_t address) {
    auto* bus = static_cast<s100::S100Bus*>(userdata);
    return bus->readMemory(address);
}

void cpuWriteByte(void* userdata, std::uint16_t address, std::uint8_t value) {
    auto* bus = static_cast<s100::S100Bus*>(userdata);
    bus->writeMemory(address, value);
}

std::uint8_t cpuPortIn(void* userdata, std::uint8_t port) {
    auto* bus = static_cast<s100::S100Bus*>(userdata);
    return bus->input(port);
}

void cpuPortOut(void* userdata, std::uint8_t port, std::uint8_t value) {
    auto* bus = static_cast<s100::S100Bus*>(userdata);
    bus->output(port, value);
}

} // namespace

CPU::CPU(s100::S100Bus& bus)
    : bus_(bus)
{
    reset();
}

void CPU::reset() {
    i8080_init(&cpu_);
    cpu_.read_byte = cpuReadByte;
    cpu_.write_byte = cpuWriteByte;
    cpu_.port_in = cpuPortIn;
    cpu_.port_out = cpuPortOut;
    cpu_.userdata = &bus_;
    cpu_.pc = 0x0000;
    cpu_.sp = 0x7F00;
}

void CPU::start(std::uint16_t address) {
    reset();
    cpu_.pc = address;
}

unsigned long CPU::step() {
    if (cpu_.halted) {
        return 0;
    }

    const unsigned long cyclesBefore = cpu_.cyc;
    i8080_step(&cpu_);
    return cpu_.cyc - cyclesBefore;
}

bool CPU::halted() const noexcept {
    return cpu_.halted;
}

s100::S100Bus& CPU::bus() noexcept {
    return bus_;
}

} // namespace altair
