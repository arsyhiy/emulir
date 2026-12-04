#pragma once

#include "hardware/video/framebuffer.hpp"

#include <cstdint>

namespace homecomputer {

class Bus;

class Video {
public:
    explicit Video(Bus& bus);

    [[nodiscard]] std::uint8_t status() const noexcept;
    void writeControl(std::uint8_t value) noexcept;
    void render();
    [[nodiscard]] const Framebuffer& framebuffer() const noexcept;

private:
    Bus& bus_;
    Framebuffer framebuffer_;
    std::uint8_t control_{0};
};

} // namespace homecomputer
