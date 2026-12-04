#pragma once

#include <cstdint>
#include <queue>

namespace homecomputer {

class Keyboard {
public:
    void keyDown(std::uint8_t code);
    void keyUp(std::uint8_t code);
    [[nodiscard]] std::uint8_t status() const noexcept;
    std::uint8_t readKey();

private:
    std::queue<std::uint8_t> keys_;
    bool keyAvailable_{false};
};

} // namespace homecomputer
