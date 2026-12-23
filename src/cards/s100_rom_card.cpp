#include "cards/s100_rom_card.hpp"

#include <cstdio>

namespace altair::s100 {

ROMCard::ROMCard(std::uint16_t baseAddress, std::size_t size)
    : baseAddress_(baseAddress), memory_(size, 0) {}

bool ROMCard::selectsMemory(std::uint16_t address) const noexcept {
    const std::uint32_t offset =
        static_cast<std::uint32_t>(address) - baseAddress_;
    return offset < memory_.size();
}

std::uint8_t ROMCard::readMemory(std::uint16_t address) {
    if (!selectsMemory(address)) {
        return 0xFF;
    }
    return memory_[address - baseAddress_];
}

void ROMCard::writeMemory(std::uint16_t address, std::uint8_t value) {
    // ROM is read-only; writes are silently ignored
    (void)address;
    (void)value;
}

void ROMCard::reset() {
    // ROM contents are immutable
}

bool ROMCard::loadFromFile(const char* filepath) {
    std::FILE* file = std::fopen(filepath, "rb");
    if (!file) {
        return false;
    }

    std::fseek(file, 0, SEEK_END);
    const long size = std::ftell(file);
    std::fseek(file, 0, SEEK_SET);

    if (size <= 0 || static_cast<std::size_t>(size) > memory_.size()) {
        std::fclose(file);
        return false;
    }

    if (std::fread(memory_.data(), 1, size, file) != static_cast<std::size_t>(size)) {
        std::fclose(file);
        return false;
    }

    std::fclose(file);
    return true;
}

} // namespace altair::s100
