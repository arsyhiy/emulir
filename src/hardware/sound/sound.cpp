#include "hardware/sound/sound.hpp"
namespace homecomputer {
void Sound::write(std::uint8_t value) noexcept { state_ = value; }
void Sound::update() {}
std::uint8_t Sound::state() const noexcept { return state_; }
} // namespace homecomputer
