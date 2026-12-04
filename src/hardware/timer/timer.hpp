#pragma once
#include <cstdint>

namespace homecomputer {

class Timer {
public:
    void update() noexcept;
    void write(std::uint8_t value) noexcept;
    [[nodiscard]] std::uint8_t read() const noexcept;

private:
    std::uint8_t counter_{0};
};

} // namespace homecomputer
