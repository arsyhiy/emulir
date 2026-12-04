#pragma once

#include <cstdint>
#include <vector>

namespace homecomputer {

class Framebuffer {
public:
    static constexpr int Width = 640;
    static constexpr int Height = 320;

    Framebuffer();
    void clear(std::uint32_t color = 0xFF000000);
    [[nodiscard]] std::uint32_t* data() noexcept;
    [[nodiscard]] const std::uint32_t* data() const noexcept;

private:
    std::vector<std::uint32_t> pixels_;
};

} // namespace homecomputer
