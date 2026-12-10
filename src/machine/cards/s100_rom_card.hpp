#pragma once

#include <cstdint>
#include <cstring>
#include <vector>

#include "../s100/s100_card.hpp"

namespace altair::s100 {

// S-100 ROM card implementing MemoryCard interface
// ROM regions are read-only; writes are silently ignored
class ROMCard : public MemoryCard {
public:
    // Create a ROM card for the specified address range
    explicit ROMCard(std::uint16_t baseAddress, std::size_t size);

    ROMCard(const ROMCard&) = delete;
    ROMCard& operator=(const ROMCard&) = delete;

    // MemoryCard interface
    [[nodiscard]] bool selectsMemory(
        std::uint16_t address
    ) const noexcept override;

    [[nodiscard]] std::uint8_t readMemory(
        std::uint16_t address
    ) override;

    void writeMemory(
        std::uint16_t address,
        std::uint8_t value
    ) override;

    // S100Card interface
    void reset() override;

    // Convenience accessors
    [[nodiscard]] std::uint16_t baseAddress() const noexcept { return baseAddress_; }
    [[nodiscard]] std::size_t size() const noexcept { return memory_.size(); }
    [[nodiscard]] std::uint8_t* data() noexcept { return memory_.data(); }
    [[nodiscard]] const std::uint8_t* data() const noexcept { return memory_.data(); }

    // Load ROM from file
    [[nodiscard]] bool loadFromFile(const char* filepath);

private:
    std::uint16_t baseAddress_;
    std::vector<std::uint8_t> memory_;
};

} // namespace altair::s100
