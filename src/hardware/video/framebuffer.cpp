#include "hardware/video/framebuffer.hpp"
#include <algorithm>

namespace homecomputer {

Framebuffer::Framebuffer() : pixels_(Width * Height, 0xFF000000) {}
void Framebuffer::clear(std::uint32_t color) { std::fill(pixels_.begin(), pixels_.end(), color); }
std::uint32_t* Framebuffer::data() noexcept { return pixels_.data(); }
const std::uint32_t* Framebuffer::data() const noexcept { return pixels_.data(); }

} // namespace homecomputer
