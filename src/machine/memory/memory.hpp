#pragma once

#include <cstdint>

namespace homecomputer {

class Bus;

class Memory {
public:
    explicit Memory(Bus& bus) : bus_{bus} {}

    [[nodiscard]] std::uint8_t read(std::uint16_t address) const;
    void write(std::uint16_t address, std::uint8_t value);

private:
    Bus& bus_;
};

} // namespace homecomputer
