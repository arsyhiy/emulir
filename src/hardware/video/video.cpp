#include "hardware/video/video.hpp"
#include "hardware/bus/bus.hpp"

namespace homecomputer {

Video::Video(Bus& bus) : bus_{bus} {}
std::uint8_t Video::status() const noexcept { return control_; }
void Video::writeControl(std::uint8_t value) noexcept { control_ = value; }
void Video::render()
{
    // TODO: преобразовать 64x16 байтов VRAM в framebuffer.
}
const Framebuffer& Video::framebuffer() const noexcept { return framebuffer_; }

} // namespace homecomputer
