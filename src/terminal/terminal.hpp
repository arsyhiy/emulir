
#pragma once

#include "terminal/display/display.hpp"
#include "terminal/keyboard/keyboard.hpp"
#include "terminal/crt/crt.hpp"

#include <cstdint>

namespace terminal {

class Terminal {
public:
    Terminal() = default;
    ~Terminal() = default;

    Terminal(const Terminal&) = delete;
    Terminal& operator=(const Terminal&) = delete;

    bool initialize();
    void shutdown();

    // Обрабатывает события SDL и обновляет состояние терминала.
    void update();

    // Передача данных между терминалом и UART компьютера.
    void receiveByte(std::uint8_t value);
    bool readByte(std::uint8_t& value);

    void render();

    [[nodiscard]] bool isRunning() const noexcept;

private:
    Display display_;
    Keyboard keyboard_;
    CRT crt_;

    bool running_{false};
};

} // namespace terminal
