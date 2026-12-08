#pragma once

#include <cstddef>
#include <cstdint>

namespace homecomputer::s100 {

// Prototype of a digital S-100 backplane: slot-based I/O and memory cycles.
// This models card selection, not electrical bus timing or analog signals.
class Card {
public:
    virtual ~Card() = default;

    [[nodiscard]] virtual bool selectsIO(std::uint8_t port) const noexcept = 0;
    [[nodiscard]] virtual std::uint8_t input(std::uint8_t port) = 0;
    virtual void output(std::uint8_t port, std::uint8_t value) = 0;

    [[nodiscard]] virtual bool selectsMemory(std::uint16_t address) const noexcept;
    [[nodiscard]] virtual std::uint8_t readMemory(std::uint16_t address);
    virtual void writeMemory(std::uint16_t address, std::uint8_t value);
    virtual void reset();
};

class Backplane {
public:
    static constexpr std::size_t MAX_SLOTS = 8;

    [[nodiscard]] bool install(std::size_t slot, Card& card) noexcept;
    [[nodiscard]] Card* cardInSlot(std::size_t slot) const noexcept;

    [[nodiscard]] std::uint8_t input(std::uint8_t port);
    void output(std::uint8_t port, std::uint8_t value);
    [[nodiscard]] std::uint8_t readMemory(std::uint16_t address) const;
    void writeMemory(std::uint16_t address, std::uint8_t value);
    void reset();

private:
    Card* slots_[MAX_SLOTS]{};
};

} // namespace homecomputer::s100
