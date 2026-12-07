

#include "terminal/terminal.hpp"

#include <iostream>

#include <unistd.h>

namespace terminal {

Terminal::~Terminal()
{
    shutdown();
}

bool Terminal::initialize()
{
    if (running_) {
        return true;
    }

    if (!isatty(STDIN_FILENO)) {
        std::cerr << "Terminal requires an interactive stdin\n";
        return false;
    }

    if (tcgetattr(STDIN_FILENO, &originalTermios_) != 0) {
        return false;
    }

    termios raw = originalTermios_;

    raw.c_lflag &= static_cast<tcflag_t>(
        ~(ICANON | ECHO)
    );

    raw.c_iflag &= static_cast<tcflag_t>(
        ~(ICRNL | INLCR | IGNCR)
    );

    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) != 0) {
        return false;
    }

    running_ = true;

    return true;
}

void Terminal::shutdown()
{
    if (!running_) {
        return;
    }

    running_ = false;

    std::cout.flush();

    tcsetattr(
        STDIN_FILENO,
        TCSANOW,
        &originalTermios_
    );
}

// void Terminal::update()
// {
//     if (!running_) {
//         return;
//     }
// 
//     std::uint8_t value = 0;
// 
//     while (true) {
//         const ssize_t count = read(
//             STDIN_FILENO,
//             &value,
//             sizeof(value)
//         );
// 
//         if (count <= 0) {
//             break;
//         }
// 
//         // Ctrl+] exits terminal mode.
//         if (value == 0x1D) {
//             running_ = false;
//             break;
//         }
// 
//         // Enter: LF -> CR.
//         if (value == 0x0A) {
//             value = 0x0D;
//         }
// 
//         // Backspace: normalize to 0x08.
//         if (value == 0x7F) {
//             value = 0x08;
//         }
// 
//         pushInput(value);
//     }
// }

void Terminal::update()
{
    if (!running_) {
        return;
    }

    std::uint8_t value = 0;

    // Read keyboard input.
    while (true) {
        const ssize_t count = read(
            STDIN_FILENO,
            &value,
            sizeof(value)
        );

        if (count <= 0) {
            break;
        }

        // Ctrl+] exits terminal mode.
        if (value == 0x1D) {
            running_ = false;
            return;
        }

        // Enter: LF -> CR.
        if (value == 0x0A) {
            value = 0x0D;
        }

        // Backspace: normalize to 0x08.
        if (value == 0x7F) {
            value = 0x08;
        }

        pushInput(value);
    }

    if (uart_ == nullptr) {
        return;
    }

    // Keyboard -> UART.
    while (readByte(value)) {
        uart_->receiveByte(value);
    }

    // UART -> Terminal.
    while (uart_->readTransmitted(value)) {
        receiveByte(value);
    }
}

void Terminal::receiveByte(std::uint8_t value)
{
    if (!running_) {
        return;
    }

    if (value == 0x0D) {
        std::cout.put('\r');
    }
    else if (value == 0x0A) {
        std::cout.put('\n');
    }
    else if (value == 0x08) {
        std::cout.put('\b');
    }
    else {
        std::cout.put(static_cast<char>(value));
    }
}

bool Terminal::readByte(std::uint8_t& value)
{
    if (!running_ || inputRead_ == inputWrite_) {
        return false;
    }

    value = inputBuffer_[inputRead_ % INPUT_BUFFER_SIZE];
    ++inputRead_;

    return true;
}

void Terminal::render()
{
    if (running_) {
        std::cout.flush();
    }
}

bool Terminal::isRunning() const noexcept
{
    return running_;
}

void Terminal::pushInput(std::uint8_t value)
{
    if (inputWrite_ - inputRead_ >= INPUT_BUFFER_SIZE) {
        return;
    }

    inputBuffer_[inputWrite_ % INPUT_BUFFER_SIZE] = value;
    ++inputWrite_;
}



void Terminal::connect(homecomputer::UART& uart) noexcept
{
    uart_ = &uart;
}
}




// #include "terminal/terminal.hpp"
// 
// #include <iostream>
// 
// #include <unistd.h>
// 
// namespace terminal {
// 
// Terminal::~Terminal()
// {
//     shutdown();
// }
// 
// bool Terminal::initialize()
// {
//     if (running_) {
//         return true;
//     }
// 
//     if (!isatty(STDIN_FILENO)) {
//         std::cerr << "Terminal requires an interactive stdin\n";
//         return false;
//     }
// 
//     if (tcgetattr(STDIN_FILENO, &originalTermios_) != 0) {
//         return false;
//     }
// 
//     termios raw = originalTermios_;
// 
//     raw.c_lflag &= static_cast<tcflag_t>(
//         ~(ICANON | ECHO)
//     );
// 
//     raw.c_iflag &= static_cast<tcflag_t>(
//         ~(ICRNL | INLCR | IGNCR)
//     );
// 
//     raw.c_cc[VMIN] = 0;
//     raw.c_cc[VTIME] = 0;
// 
//     if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) != 0) {
//         return false;
//     }
// 
//     running_ = true;
// 
//     return true;
// }
// 
// void Terminal::shutdown()
// {
//     if (!running_) {
//         return;
//     }
// 
//     running_ = false;
// 
//     std::cout.flush();
// 
//     tcsetattr(
//         STDIN_FILENO,
//         TCSANOW,
//         &originalTermios_
//     );
// }
// 
// void Terminal::update()
// {
//     if (!running_) {
//         return;
//     }
// 
//     std::uint8_t value = 0;
// 
//     while (true) {
//         const ssize_t count = read(
//             STDIN_FILENO,
//             &value,
//             sizeof(value)
//         );
// 
//         if (count <= 0) {
//             break;
//         }
// 
//         // Ctrl+] exits terminal mode.
//         if (value == 0x1D) {
//             running_ = false;
//             break;
//         }
// 
//         // Enter: LF -> CR.
//         if (value == 0x0A) {
//             value = 0x0D;
//         }
// 
//         // Backspace: normalize to 0x08.
//         if (value == 0x7F) {
//             value = 0x08;
//         }
// 
//         pushInput(value);
//     }
// }
// 
// void Terminal::receiveByte(std::uint8_t value)
// {
//     if (!running_) {
//         return;
//     }
// 
//     if (value == 0x0D) {
//         std::cout.put('\r');
//     }
//     else if (value == 0x0A) {
//         std::cout.put('\n');
//     }
//     else if (value == 0x08) {
//         std::cout.put('\b');
//     }
//     else {
//         std::cout.put(static_cast<char>(value));
//     }
// }
// 
// bool Terminal::readByte(std::uint8_t& value)
// {
//     if (!running_ || inputRead_ == inputWrite_) {
//         return false;
//     }
// 
//     value = inputBuffer_[inputRead_ % INPUT_BUFFER_SIZE];
//     ++inputRead_;
// 
//     return true;
// }
// 
// void Terminal::render()
// {
//     if (running_) {
//         std::cout.flush();
//     }
// }
// 
// bool Terminal::isRunning() const noexcept
// {
//     return running_;
// }
// 
// void Terminal::pushInput(std::uint8_t value)
// {
//     if (inputWrite_ - inputRead_ >= INPUT_BUFFER_SIZE) {
//         return;
//     }
// 
//     inputBuffer_[inputWrite_ % INPUT_BUFFER_SIZE] = value;
//     ++inputWrite_;
// }
// 
// }




// #include "terminal.hpp"
// 
// #include <SDL2/SDL.h>
// 
// namespace terminal {
// 
// bool Terminal::initialize()
// {
//     if (running_) {
//         return true;
//     }
// 
//     if (display_.initial_display() != 0) {
//         return false;
//     }
// 
//     keyboard_.reset();
//     crt_.clear();
// 
//     running_ = true;
//     return true;
// }
// 
// void Terminal::shutdown()
// {
//     running_ = false;
//     display_.exit_display();
// }
// 
// void Terminal::update()
// {
//     if (!running_) {
//         return;
//     }
// 
//     SDL_Event event;
// 
//     while (SDL_PollEvent(&event)) {
// 
//         if (event.type == SDL_QUIT) {
//             running_ = false;
//             continue;
//         }
// 
//         keyboard_.handleEvent(event);
//     }
// }
// 
// void Terminal::receiveByte(std::uint8_t value)
// {
//     if (!running_) {
//         return;
//     }
// 
//     crt_.receiveByte(value);
// }
// 
// bool Terminal::readByte(std::uint8_t& value)
// {
//     if (!running_) {
//         return false;
//     }
// 
//     return keyboard_.readByte(value);
// }
// 
// void Terminal::render()
// {
//     if (!running_) {
//         return;
//     }
// 
//     display_.update_display(crt_);
// }
// 
// bool Terminal::isRunning() const noexcept
// {
//     return running_;
// }
// 
// }
