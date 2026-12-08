#pragma once

#include "hardware/bus/s100_backplane.hpp"

#include <cstddef>
#include <cstdint>

namespace homecomputer::s100 {

// Prototype RAM card mapping the configured 8080 RAM range to bus memory.
class RAMCard final : public Card {
public:
    RAMCard(std::uint8_t* memory, std::uint16_t startAddress, std::size_t size) noexcept
        : memory_(memory), startAddress_(startAddress), size_(size) {}

    [[nodiscard]] bool selectsIO(std::uint8_t) const noexcept override { return false; }
    [[nodiscard]] std::uint8_t input(std::uint8_t) override { return 0xFF; }
    void output(std::uint8_t, std::uint8_t) override {}

    [[nodiscard]] bool selectsMemory(std::uint16_t address) const noexcept override {
        return memory_ != nullptr && address >= startAddress_ &&
            static_cast<std::size_t>(address - startAddress_) < size_;
    }
    [[nodiscard]] std::uint8_t readMemory(std::uint16_t address) override;
    void writeMemory(std::uint16_t address, std::uint8_t value) override;

private:
    std::uint8_t* memory_;
    std::uint16_t startAddress_;
    std::size_t size_;
};

} // namespace homecomputer::s100
