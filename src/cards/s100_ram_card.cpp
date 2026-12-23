#include "cards/s100_ram_card.hpp"


namespace altair::s100 {

RAMCard::RAMCard(std::uint16_t baseAddress, std::size_t size)
    : baseAddress_(baseAddress), memory_(size, 0) {}

bool RAMCard::selectsMemory(std::uint16_t address) const noexcept {
    const std::uint32_t offset =
        static_cast<std::uint32_t>(address) - baseAddress_;
    return offset < memory_.size();
}

std::uint8_t RAMCard::readMemory(std::uint16_t address) {
    if (!selectsMemory(address)) {
        return 0xFF;
    }
    return memory_[address - baseAddress_];
}

void RAMCard::writeMemory(std::uint16_t address, std::uint8_t value) {
    if (!selectsMemory(address)) {
        return;
    }
    memory_[address - baseAddress_] = value;
}

void RAMCard::reset() {
    // Warm reset does not clear RAM; cold reset optionally clears it
    // For now, preserve memory state on reset
}

} // namespace altair::s100
