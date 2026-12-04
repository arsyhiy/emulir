#include "hardware/input/keyboard.hpp"

namespace homecomputer {

void Keyboard::keyDown(std::uint8_t code) { keys_.push(code); keyAvailable_ = true; }
void Keyboard::keyUp(std::uint8_t) {}
std::uint8_t Keyboard::status() const noexcept { return keyAvailable_ ? 0x01 : 0x00; }
std::uint8_t Keyboard::readKey()
{
    if (keys_.empty()) { keyAvailable_ = false; return 0; }
    const auto code = keys_.front();
    keys_.pop();
    keyAvailable_ = !keys_.empty();
    return code;
}

} // namespace homecomputer
