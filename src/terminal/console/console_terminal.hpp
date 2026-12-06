
#pragma once

#include "interfaces/terminal/terminal_backend.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>

#include <unistd.h>
#include <termios.h>

namespace terminal {

class ConsoleTerminal : public homecomputer::TerminalBackend {
public:
    ConsoleTerminal() = default;

    ~ConsoleTerminal() override
    {
        shutdown();
    }

    ConsoleTerminal(const ConsoleTerminal&) = delete;
    ConsoleTerminal& operator=(const ConsoleTerminal&) = delete;

    bool initialize() override
    {
        if (running_) {
            return true;
        }

        if (!isatty(STDIN_FILENO)) {
            std::cerr << "Console terminal requires an interactive stdin\n";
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

    void shutdown() override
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

    void update() override
    {
        if (!running_) {
            return;
        }

        std::uint8_t value = 0;

        while (true) {
            const ssize_t count = read(
                STDIN_FILENO,
                &value,
                sizeof(value)
            );

            if (count <= 0) {
                break;
            }

            // Ctrl+] exits console mode.
            if (value == 0x1D) {
                running_ = false;
                break;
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
    }

    void receiveByte(std::uint8_t value) override
    {
        if (!running_) {
            return;
        }

        // CR moves cursor to the beginning of the line.
        // LF moves cursor to the next line.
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

    bool readByte(std::uint8_t& value) override
    {
        if (!running_ || inputRead_ == inputWrite_) {
            return false;
        }

        value = inputBuffer_[inputRead_ % inputBuffer_.size()];
        ++inputRead_;

        return true;
    }

    void render() override
    {
        if (running_) {
            std::cout.flush();
        }
    }

    [[nodiscard]] bool isRunning() const noexcept override
    {
        return running_;
    }

private:
    static constexpr std::size_t INPUT_BUFFER_SIZE = 4096;

    void pushInput(std::uint8_t value)
    {
        if (inputWrite_ - inputRead_ >= INPUT_BUFFER_SIZE) {
            return;
        }

        inputBuffer_[inputWrite_ % INPUT_BUFFER_SIZE] = value;
        ++inputWrite_;
    }

    termios originalTermios_{};

    std::array<std::uint8_t, INPUT_BUFFER_SIZE> inputBuffer_{};

    std::uint64_t inputRead_{0};
    std::uint64_t inputWrite_{0};

    bool running_{false};
};

}

// #pragma once
// #include <array>
// #include <cstddef>
// 
// #include "interfaces/terminal/terminal_backend.hpp"
// 
// #include <cstdint>
// #include <iostream>
// 
// #include <unistd.h>
// #include <termios.h>
// 
// namespace terminal {
// 
// class ConsoleTerminal : public homecomputer::TerminalBackend {
// public:
//     ConsoleTerminal() = default;
// 
//     ~ConsoleTerminal() override
//     {
//         shutdown();
//     }
// 
//     ConsoleTerminal(const ConsoleTerminal&) = delete;
//     ConsoleTerminal& operator=(const ConsoleTerminal&) = delete;
// 
//     bool initialize() override
//     {
//         if (running_) {
//             return true;
//         }
// 
//         if (!isatty(STDIN_FILENO)) {
//             std::cerr << "Console terminal requires an interactive stdin\n";
//             return false;
//         }
// 
//         if (tcgetattr(STDIN_FILENO, &originalTermios_) != 0) {
//             return false;
//         }
// 
//         termios raw = originalTermios_;
// 
//         raw.c_lflag &= static_cast<tcflag_t>(
//             ~(ICANON | ECHO)
//         );
// 
//         raw.c_cc[VMIN] = 0;
//         raw.c_cc[VTIME] = 0;
// 
//         if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) != 0) {
//             return false;
//         }
// 
//         running_ = true;
// 
//         std::cout << "\033[?25h";
//         std::cout.flush();
// 
//         return true;
//     }
// 
//     void shutdown() override
//     {
//         if (!running_) {
//             return;
//         }
// 
//         running_ = false;
// 
//         std::cout.flush();
// 
//         tcsetattr(
//             STDIN_FILENO,
//             TCSANOW,
//             &originalTermios_
//         );
//     }
// 
//     void update() override
//     {
//         if (!running_) {
//             return;
//         }
// 
//         std::uint8_t value = 0;
// 
//         while (true) {
//             const ssize_t count = read(
//                 STDIN_FILENO,
//                 &value,
//                 sizeof(value)
//             );
// 
//             if (count <= 0) {
//                 break;
//             }
// 
//             // Ctrl+] terminates the console terminal.
//             if (value == 0x1D) {
//                 running_ = false;
//                 break;
//             }
// 
//             inputBuffer_[inputWrite_ % inputBuffer_.size()] = value;
//             ++inputWrite_;
// 
//             if (inputWrite_ - inputRead_ > inputBuffer_.size()) {
//                 ++inputRead_;
//             }
//         }
//     }
// 
//     void receiveByte(std::uint8_t value) override
//     {
//         if (!running_) {
//             return;
//         }
// 
//         std::cout.put(static_cast<char>(value));
//     }
// 
//     bool readByte(std::uint8_t& value) override
//     {
//         if (!running_ || inputRead_ == inputWrite_) {
//             return false;
//         }
// 
//         value = inputBuffer_[inputRead_ % inputBuffer_.size()];
//         ++inputRead_;
// 
//         return true;
//     }
// 
//     void render() override
//     {
//         if (running_) {
//             std::cout.flush();
//         }
//     }
// 
//     [[nodiscard]] bool isRunning() const noexcept override
//     {
//         return running_;
//     }
// 
// private:
//     static constexpr std::size_t INPUT_BUFFER_SIZE = 4096;
// 
//     termios originalTermios_{};
// 
//     std::array<std::uint8_t, INPUT_BUFFER_SIZE> inputBuffer_{};
// 
//     std::uint64_t inputRead_{0};
//     std::uint64_t inputWrite_{0};
// 
//     bool running_{false};
// };
// 
// }
