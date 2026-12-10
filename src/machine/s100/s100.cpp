// понятия не имею используется ли этот  а
#pragma once

// #include "s100.hpp"
#include "s100_card.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace altair::s100 {

class S100Bus {
public:
    static constexpr std::size_t DEFAULT_SLOT_COUNT = 8;

    explicit S100Bus(
        std::size_t slotCount = DEFAULT_SLOT_COUNT
    );

    ~S100Bus() = default;

    S100Bus(const S100Bus&) = delete;
    S100Bus& operator=(const S100Bus&) = delete;

    // Card management
    [[nodiscard]] bool installCard(
        std::size_t slot,
        std::unique_ptr<S100Card> card
    );

    [[nodiscard]] std::unique_ptr<S100Card> removeCard(
        std::size_t slot
    );

    [[nodiscard]] S100Card* cardInSlot(
        std::size_t slot
    ) noexcept;

    [[nodiscard]] const S100Card* cardInSlot(
        std::size_t slot
    ) const noexcept;

    [[nodiscard]] std::size_t slotCount() const noexcept;

    // Memory cycles
    [[nodiscard]] std::uint8_t readMemory(
        std::uint16_t address
    );

    void writeMemory(
        std::uint16_t address,
        std::uint8_t value
    );

    // I/O cycles
    [[nodiscard]] std::uint8_t input(
        std::uint8_t port
    );

    void output(
        std::uint8_t port,
        std::uint8_t value
    );

    // Reset all installed cards
    void reset();

private:
    [[nodiscard]] MemoryCard* findMemoryCard(
        std::uint16_t address
    );

    [[nodiscard]] IOCard* findIOCard(
        std::uint8_t port
    );

private:
    std::vector<std::unique_ptr<S100Card>> slots_;
};

} // namespace altair::s100
