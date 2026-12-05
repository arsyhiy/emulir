
#include "crt.hpp"

#include <algorithm>

namespace terminal {

CRT::CRT()
{
    clear();
}

void CRT::clear()
{
    screen_.fill(' ');

    cursorX_ = 0;
    cursorY_ = 0;

    escapePending_ = false;
    cursorAddressPending_ = false;
    cursorAddressStep_ = 0;
}

void CRT::receiveByte(std::uint8_t value)
{
    // Продолжаем обработку адресации курсора.
    if (cursorAddressPending_) {
        if (cursorAddressStep_ == 0) {
            cursorY_ = std::min<std::size_t>(
                value >= 32 ? value - 32 : 0,
                HEIGHT - 1
            );

            cursorAddressStep_ = 1;
        } else {
            cursorX_ = std::min<std::size_t>(
                value >= 32 ? value - 32 : 0,
                WIDTH - 1
            );

            cursorAddressPending_ = false;
            cursorAddressStep_ = 0;
        }

        return;
    }

    // Обработка ESC.
    if (escapePending_) {
        escapePending_ = false;
        processEscape(value);
        return;
    }

    switch (value) {

    case 0x1B: // ESC
        escapePending_ = true;
        break;

    case 0x08: // BS
        if (cursorX_ > 0) {
            --cursorX_;
        }
        break;

    case 0x09: // TAB
        cursorX_ = std::min(
            ((cursorX_ / 8) + 1) * 8,
            WIDTH - 1
        );
        break;

    case 0x0A: // LF
        newLine();
        break;

    case 0x0D: // CR
        cursorX_ = 0;
        break;

    default:
        if (value >= 0x20 && value <= 0x7E) {
            putCharacter(static_cast<char>(value));
        }
        break;
    }
}

void CRT::processEscape(std::uint8_t value)
{
    switch (value) {

    case 'H':
        // ESC H — курсор в начало экрана.
        moveCursor(0, 0);
        break;

    case 'E':
        // ESC E — очистить экран и вернуть курсор домой.
        clear();
        break;

    case 'J':
        // ESC J — очистить от курсора до конца экрана.
        clearToEndOfScreen();
        break;

    case 'K':
        // ESC K — очистить от курсора до конца строки.
        clearToEndOfLine();
        break;

    case 'Y':
        // ESC Y — позиционирование курсора.
        // Следующие два байта: строка + 32, колонка + 32.
        cursorAddressPending_ = true;
        cursorAddressStep_ = 0;
        break;

    case 'A':
        // ESC A — вверх.
        if (cursorY_ > 0) {
            --cursorY_;
        }
        break;

    case 'B':
        // ESC B — вниз.
        if (cursorY_ + 1 < HEIGHT) {
            ++cursorY_;
        }
        break;

    case 'C':
        // ESC C — вправо.
        if (cursorX_ + 1 < WIDTH) {
            ++cursorX_;
        }
        break;

    case 'D':
        // ESC D — влево.
        if (cursorX_ > 0) {
            --cursorX_;
        }
        break;

    default:
        break;
    }
}

void CRT::putCharacter(char value)
{
    screen_[cursorY_ * WIDTH + cursorX_] = value;

    ++cursorX_;

    if (cursorX_ >= WIDTH) {
        cursorX_ = 0;
        newLine();
    }
}

void CRT::newLine()
{
    cursorX_ = 0;

    ++cursorY_;

    if (cursorY_ >= HEIGHT) {
        scroll();
        cursorY_ = HEIGHT - 1;
    }
}

void CRT::scroll()
{
    for (std::size_t y = 1; y < HEIGHT; ++y) {
        for (std::size_t x = 0; x < WIDTH; ++x) {
            screen_[(y - 1) * WIDTH + x] =
                screen_[y * WIDTH + x];
        }
    }

    for (std::size_t x = 0; x < WIDTH; ++x) {
        screen_[(HEIGHT - 1) * WIDTH + x] = ' ';
    }
}

void CRT::moveCursor(std::size_t x, std::size_t y)
{
    cursorX_ = std::min(x, WIDTH - 1);
    cursorY_ = std::min(y, HEIGHT - 1);
}

void CRT::clearToEndOfScreen()
{
    const std::size_t position =
        cursorY_ * WIDTH + cursorX_;

    std::fill(
        screen_.begin() + position,
        screen_.end(),
        ' '
    );
}

void CRT::clearToEndOfLine()
{
    const std::size_t position =
        cursorY_ * WIDTH + cursorX_;

    const std::size_t end =
        (cursorY_ + 1) * WIDTH;

    std::fill(
        screen_.begin() + position,
        screen_.begin() + end,
        ' '
    );
}

char CRT::characterAt(
    std::size_t x,
    std::size_t y
) const noexcept
{
    if (x >= WIDTH || y >= HEIGHT) {
        return ' ';
    }

    return screen_[y * WIDTH + x];
}

const std::array<char, CRT::SCREEN_SIZE>&
CRT::buffer() const noexcept
{
    return screen_;
}

std::size_t CRT::cursorX() const noexcept
{
    return cursorX_;
}

std::size_t CRT::cursorY() const noexcept
{
    return cursorY_;
}

} // namespace terminal
