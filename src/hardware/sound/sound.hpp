#pragma once
#include <cstdint>

namespace homecomputer {

class Sound {
public:
    void write(std::uint8_t value) noexcept;
    void update();
    [[nodiscard]] std::uint8_t state() const noexcept;

private:
    std::uint8_t state_{0};
};

} // namespace homecomputer
