#include "hardware/cpu/cpu.hpp"

namespace homecomputer {

CPU::CPU(Bus& bus)
    : bus_{bus}
{
}

void CPU::reset()
{
    // TODO: вызвать reset/init функции из фактического API superzazu/8080.
}

void CPU::step()
{
    // TODO: выполнить одну инструкцию через i8080_step().
    // Сначала необходимо сверить callbacks и поля CPU с i8080.h.
    (void)bus_;
}

} // namespace homecomputer
