#include "hardware/memory/s100_ram_card.hpp"

namespace homecomputer::s100 {

std::uint8_t RAMCard::readMemory(std::uint16_t address) {
    return memory_[address];
}

void RAMCard::writeMemory(std::uint16_t address, std::uint8_t value) {
    memory_[address] = value;
}

} // namespace homecomputer::s100
