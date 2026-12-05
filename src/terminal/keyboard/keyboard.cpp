
#include "keyboard.hpp"

namespace terminal {

void Keyboard::push(std::uint8_t value)
{
    buffer_.push(value);
}

void Keyboard::pushEscapeSequence(char finalByte)
{
    push(0x1B);
    push(static_cast<std::uint8_t>(finalByte));
}

void Keyboard::handleEvent(const SDL_Event& event)
{
    switch (event.type) {

    case SDL_TEXTINPUT: {
        // SDL передаёт UTF-8.
        // Старый последовательный терминал использует ASCII.
        const auto* text =
            reinterpret_cast<const unsigned char*>(event.text.text);

        while (*text != '\0') {
            if (*text < 0x80) {
                push(*text);
            }

            ++text;
        }

        break;
    }

    case SDL_KEYDOWN: {
        if (event.key.repeat != 0) {
            return;
        }

        const SDL_Keycode key = event.key.keysym.sym;
        const SDL_Keymod modifiers =
            static_cast<SDL_Keymod>(event.key.keysym.mod);

        // Ctrl + буква преобразуется в управляющий ASCII-код.
        if (modifiers & KMOD_CTRL) {
            if (key >= SDLK_a && key <= SDLK_z) {
                push(static_cast<std::uint8_t>(
                    key - SDLK_a + 1
                ));
                return;
            }
        }

        switch (key) {

        case SDLK_RETURN:
        case SDLK_KP_ENTER:
            push(0x0D);
            break;

        case SDLK_BACKSPACE:
            push(0x08);
            break;

        case SDLK_TAB:
            push(0x09);
            break;

        case SDLK_ESCAPE:
            push(0x1B);
            break;

        case SDLK_UP:
            pushEscapeSequence('A');
            break;

        case SDLK_DOWN:
            pushEscapeSequence('B');
            break;

        case SDLK_RIGHT:
            pushEscapeSequence('C');
            break;

        case SDLK_LEFT:
            pushEscapeSequence('D');
            break;

        default:
            break;
        }

        break;
    }

    default:
        break;
    }
}

bool Keyboard::readByte(std::uint8_t& value)
{
    if (buffer_.empty()) {
        return false;
    }

    value = buffer_.front();
    buffer_.pop();

    return true;
}

void Keyboard::reset()
{
    buffer_ = {};
}

} // namespace terminal
