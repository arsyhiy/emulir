#pragma once
#include <cstdint>

namespace homecomputer {

class InterruptController {
public:
    void request(std::uint8_t vector) noexcept;
    void acknowledge() noexcept;
    void onPortWrite(std::uint8_t port, std::uint8_t value) noexcept;
    [[nodiscard]] bool pending() const noexcept;
    [[nodiscard]] std::uint8_t vector() const noexcept;

private:
    bool pending_{false};
    std::uint8_t vector_{0};
};

} // namespace homecomputer
