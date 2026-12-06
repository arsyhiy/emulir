// #include "hardware/cpu/cpu.hpp"
// #include "hardware/bus/bus.hpp"
// 
// namespace homecomputer {
// 
// namespace {
// 
// uint8_t cpu_read_byte(void* userdata, uint16_t address)
// {
//     auto* cpu = static_cast<CPU*>(userdata);
//     return cpu->getBus().read(address);
// }
// 
// void cpu_write_byte(void* userdata, uint16_t address, uint8_t value)
// {
//     auto* cpu = static_cast<CPU*>(userdata);
//     cpu->getBus().write(address, value);
// }
// 
// uint8_t cpu_port_in(void* userdata, uint8_t port)
// {
//     auto* cpu = static_cast<CPU*>(userdata);
//     return cpu->getBus().input(port);
// }
// 
// void cpu_port_out(void* userdata, uint8_t port, uint8_t value)
// {
//     auto* cpu = static_cast<CPU*>(userdata);
//     cpu->getBus().output(port, value);
// }
// 
// } // namespace
// 
// CPU::CPU(Bus& bus)
//     : bus_{bus}, cpu_{}
// {
//     cpu_.read_byte = cpu_read_byte;
//     cpu_.write_byte = cpu_write_byte;
//     cpu_.port_in = cpu_port_in;
//     cpu_.port_out = cpu_port_out;
//     cpu_.userdata = this;
// }
// 
// void CPU::reset()
// {
//     i8080_init(&cpu_);
// 
//     cpu_.pc = 0x0000;
//     cpu_.sp = 0x7F00;
// }
// 
// void CPU::step()
// {
//     if (!cpu_.halted) {
//         i8080_step(&cpu_);
//     }
// }
// 
// } // namespace homecomputer



#include "hardware/cpu/cpu.hpp"
#include "hardware/bus/bus.hpp"

namespace homecomputer {

namespace {

uint8_t cpu_read_byte(void* userdata, uint16_t address)
{
    auto* cpu = static_cast<CPU*>(userdata);
    return cpu->getBus().read(address);
}

void cpu_write_byte(void* userdata, uint16_t address, uint8_t value)
{
    auto* cpu = static_cast<CPU*>(userdata);
    cpu->getBus().write(address, value);
}

uint8_t cpu_port_in(void* userdata, uint8_t port)
{
    auto* cpu = static_cast<CPU*>(userdata);
    return cpu->getBus().input(port);
}

void cpu_port_out(void* userdata, uint8_t port, uint8_t value)
{
    auto* cpu = static_cast<CPU*>(userdata);
    cpu->getBus().output(port, value);
}

} // namespace

CPU::CPU(Bus& bus)
    : bus_{bus}
{
    reset();
}

void CPU::reset()
{
    i8080_init(&cpu_);

    // Восстанавливаем callbacks после инициализации.
    cpu_.read_byte = cpu_read_byte;
    cpu_.write_byte = cpu_write_byte;
    cpu_.port_in = cpu_port_in;
    cpu_.port_out = cpu_port_out;
    cpu_.userdata = this;

    cpu_.pc = 0x0000;
    cpu_.sp = 0x7F00;
}

void CPU::start(std::uint16_t address)
{
    reset();
    cpu_.pc = address;
}

// void CPU::step()
// {
//     if (!cpu_.halted) {
//         i8080_step(&cpu_);
//     }
// }
unsigned long CPU::step()
{
    if (cpu_.halted) {
        return 0;
    }

    const unsigned long cyclesBefore = cpu_.cyc;

    i8080_step(&cpu_);

    return cpu_.cyc - cyclesBefore;
}

bool CPU::halted() const noexcept
{
    return cpu_.halted;
}

Bus& CPU::getBus() noexcept
{
    return bus_;
}

} // namespace homecomputer
