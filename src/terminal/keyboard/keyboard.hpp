#pragma once

#include <SDL2/SDL.h>

#include <cstdint>
#include <queue>

namespace terminal {

class Keyboard {
public:
    // Передать SDL-событие клавиатуры.
    void handleEvent(const SDL_Event& event);

    // Получить следующий байт для UART RX.
    [[nodiscard]] bool readByte(std::uint8_t& value);

    // Очистить очередь ввода.
    void reset();

private:
    std::queue<std::uint8_t> buffer_;

    void push(std::uint8_t value);
    void pushEscapeSequence(char finalByte);
};

} // namespace terminal
