#include "machine/memory/memory.hpp"
#include "machine/bus/bus.hpp"

namespace homecomputer {

std::uint8_t Memory::read(std::uint16_t address) const
{
    return bus_.read(address);
}

void Memory::write(std::uint16_t address, std::uint8_t value)
{
    bus_.write(address, value);
}

} // namespace homecomputer
