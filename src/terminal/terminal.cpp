
#include "terminal.hpp"

#include <SDL2/SDL.h>

namespace terminal {

bool Terminal::initialize()
{
    if (running_) {
        return true;
    }

    if (display_.initial_display() != 0) {
        return false;
    }

    keyboard_.reset();
    crt_.clear();

    running_ = true;
    return true;
}

// void Terminal::shutdown()
// {
//     if (!running_) {
//         return;
//     }
// 
//     running_ = false;
//     display_.exit_display();
// }
void Terminal::shutdown()
{
    running_ = false;
    display_.exit_display();
}

void Terminal::update()
{
    if (!running_) {
        return;
    }

    SDL_Event event;

    while (SDL_PollEvent(&event)) {

        if (event.type == SDL_QUIT) {
            running_ = false;
            continue;
        }

        keyboard_.handleEvent(event);
    }
}

void Terminal::receiveByte(std::uint8_t value)
{
    if (!running_) {
        return;
    }

    crt_.receiveByte(value);
}

bool Terminal::readByte(std::uint8_t& value)
{
    if (!running_) {
        return false;
    }

    return keyboard_.readByte(value);
}

void Terminal::render()
{
    if (!running_) {
        return;
    }

    display_.update_display(crt_);
}

bool Terminal::isRunning() const noexcept
{
    return running_;
}

} // namespace terminal
