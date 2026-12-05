
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace terminal {

class CRT {
public:
    static constexpr std::size_t WIDTH = 80;
    static constexpr std::size_t HEIGHT = 24;
    static constexpr std::size_t SCREEN_SIZE = WIDTH * HEIGHT;

    CRT();

    // Получить байт из UART TX.
    void receiveByte(std::uint8_t value);

    // Очистить экран.
    void clear();

    // Получить символ по координатам.
    [[nodiscard]] char characterAt(
        std::size_t x,
        std::size_t y
    ) const noexcept;

    // Получить весь текстовый буфер.
    [[nodiscard]] const std::array<char, SCREEN_SIZE>&
    buffer() const noexcept;

    [[nodiscard]] std::size_t cursorX() const noexcept;
    [[nodiscard]] std::size_t cursorY() const noexcept;

private:
    std::array<char, SCREEN_SIZE> screen_{};

    std::size_t cursorX_{0};
    std::size_t cursorY_{0};

    // Состояние обработки ESC-последовательностей.
    bool escapePending_{false};
    bool cursorAddressPending_{false};
    std::uint8_t cursorAddressStep_{0};

    void putCharacter(char value);
    void newLine();
    void scroll();

    void moveCursor(
        std::size_t x,
        std::size_t y
    );

    void clearToEndOfScreen();
    void clearToEndOfLine();

    void processEscape(std::uint8_t value);
};

} // namespace terminal
