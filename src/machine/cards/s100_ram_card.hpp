#pragma once

#include <cstdint>
#include <cstring>
#include <vector>

#include "../s100/s100_card.hpp"

namespace altair::s100 {

// S-100 RAM card implementing MemoryCard interface
class RAMCard : public MemoryCard {
public:
    // Create a RAM card for the specified address range
    explicit RAMCard(std::uint16_t baseAddress, std::size_t size);

    RAMCard(const RAMCard&) = delete;
    RAMCard& operator=(const RAMCard&) = delete;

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

private:
    std::uint16_t baseAddress_;
    std::vector<std::uint8_t> memory_;
};

} // namespace altair::s100
