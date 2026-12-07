
#pragma once

#include "hardware/devices/uart.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

#include <termios.h>

namespace terminal {

class Terminal {
public:
    Terminal() = default;
    ~Terminal();

    Terminal(const Terminal&) = delete;
    Terminal& operator=(const Terminal&) = delete;

    void connect(homecomputer::UART& uart) noexcept;

    bool initialize();
    void shutdown();

    void update();
    void render();

    [[nodiscard]] bool isRunning() const noexcept;

private:
    static constexpr std::size_t INPUT_BUFFER_SIZE = 4096;

    void receiveByte(std::uint8_t value);
    bool readByte(std::uint8_t& value);
    void pushInput(std::uint8_t value);

    homecomputer::UART* uart_{nullptr};

    termios originalTermios_{};

    std::array<std::uint8_t, INPUT_BUFFER_SIZE> inputBuffer_{};

    std::uint64_t inputRead_{0};
    std::uint64_t inputWrite_{0};

    bool running_{false};
};

}





// #pragma once
// 
// #include "interfaces/terminal/terminal_backend.hpp"
// #include "hardware/devices/uart.hpp"
// 
// #include <array>
// #include <cstddef>
// #include <cstdint>
// 
// #include <termios.h>
// 
// namespace terminal {
// 
// class Terminal : public homecomputer::TerminalBackend {
// public:
//     Terminal() = default;
//     ~Terminal() override;
// 
//     Terminal(const Terminal&) = delete;
//     Terminal& operator=(const Terminal&) = delete;
// 
//     bool initialize() override;
//     void shutdown() override;
// 
//     void update() override;
// 
//     void receiveByte(std::uint8_t value) override;
//     bool readByte(std::uint8_t& value) override;
// 
//     void render() override;
// 
//     [[nodiscard]] bool isRunning() const noexcept override;
// 
// void connect(homecomputer::UART& uart) noexcept;
// 
// private:
//     static constexpr std::size_t INPUT_BUFFER_SIZE = 4096;
// 
//     void pushInput(std::uint8_t value);
// 
//     termios originalTermios_{};
// 
//     std::array<std::uint8_t, INPUT_BUFFER_SIZE> inputBuffer_{};
// 
//     std::uint64_t inputRead_{0};
//     std::uint64_t inputWrite_{0};
// 
//     bool running_{false};
// 
// homecomputer::UART* uart_{nullptr};
// 
// 
//   static constexpr std::size_t INPUT_BUFFER_SIZE = 4096;
// 
//     void receiveByte(std::uint8_t value);
//     bool readByte(std::uint8_t& value);
//     void pushInput(std::uint8_t value);
// 
//     homecomputer::UART* uart_{nullptr};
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
// 
// }





// #pragma once
// 
// #include "interfaces/terminal/terminal_backend.hpp"
// 
// #include <array>
// #include <cstddef>
// #include <cstdint>
// 
// #include <termios.h>
// 
// namespace terminal {
// 
// class Terminal : public homecomputer::TerminalBackend {
// public:
//     Terminal() = default;
//     ~Terminal() override;
// 
//     Terminal(const Terminal&) = delete;
//     Terminal& operator=(const Terminal&) = delete;
// 
//     bool initialize() override;
//     void shutdown() override;
// 
//     void update() override;
// 
//     void receiveByte(std::uint8_t value) override;
//     bool readByte(std::uint8_t& value) override;
// 
//     void render() override;
// 
//     [[nodiscard]] bool isRunning() const noexcept override;
// 
// private:
//     static constexpr std::size_t INPUT_BUFFER_SIZE = 4096;
// 
//     void pushInput(std::uint8_t value);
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



// #pragma once
// 
// #include "interfaces/terminal/terminal_backend.hpp"
// 
// #include "terminal/display/display.hpp"
// #include "terminal/keyboard/keyboard.hpp"
// #include "terminal/crt/crt.hpp"
// 
// #include <cstdint>
// 
// namespace terminal {
// 
// class Terminal : public homecomputer::TerminalBackend {
// public:
//     Terminal() = default;
//     ~Terminal() override = default;
// 
//     Terminal(const Terminal&) = delete;
//     Terminal& operator=(const Terminal&) = delete;
// 
//     bool initialize() override;
//     void shutdown() override;
// 
//     void update() override;
// 
//     void receiveByte(std::uint8_t value) override;
//     bool readByte(std::uint8_t& value) override;
// 
//     void render() override;
// 
//     [[nodiscard]] bool isRunning() const noexcept override;
// 
// private:
//     Display display_;
//     Keyboard keyboard_;
//     CRT crt_;
// 
//     bool running_{false};
// };
// 
// }

// #pragma once
// #include "interfaces/terminal/terminal_backend.hpp"
// #include "interfaces/serial/serial_device.hpp"
// 
// #include "terminal/display/display.hpp"
// #include "terminal/keyboard/keyboard.hpp"
// #include "terminal/crt/crt.hpp"
// 
// #include <cstdint>
// 
// namespace terminal {
// 
// namespace terminal {
// 
// class Terminal : public homecomputer::TerminalBackend {
// 
// public:
//     Terminal() = default;
//     ~Terminal() override = default;
// 
//     Terminal(const Terminal&) = delete;
//     Terminal& operator=(const Terminal&) = delete;
// 
//     bool initialize();
//     void shutdown();
// 
//     void update();
// 
//     // SerialDevice interface
//     void receiveByte(std::uint8_t value) override;
//     bool readByte(std::uint8_t& value) override;
// 
//     void render();
// 
//     [[nodiscard]] bool isRunning() const noexcept;
// 
// private:
//     Display display_;
//     Keyboard keyboard_;
//     CRT crt_;
// 
//     bool running_{false};
// };
// 
// } // namespace terminal
// 
// // #pragma once
// // 
// // #include "terminal/display/display.hpp"
// // #include "terminal/keyboard/keyboard.hpp"
// // #include "terminal/crt/crt.hpp"
// // 
// // #include "interfaces/serial/serial_device.hpp"
// // 
// // #include <cstdint>
// // 
// // namespace terminal {
// // 
// // class Terminal : public homecomputer::SerialDevice {
// // public:
// // 
// // void receiveByte(std::uint8_t value) override;
// // bool readByte(std::uint8_t& value) override;
// // 
// //     Terminal() = default;
// //     ~Terminal() = default;
// // 
// //     Terminal(const Terminal&) = delete;
// //     Terminal& operator=(const Terminal&) = delete;
// // 
// //     bool initialize();
// //     void shutdown();
// // 
// //     // Обрабатывает события SDL и обновляет состояние терминала.
// //     void update();
// // 
// //     // Передача данных между терминалом и UART компьютера.
// //     void receiveByte(std::uint8_t value);
// //     bool readByte(std::uint8_t& value);
// // 
// //     void render();
// // 
// //     [[nodiscard]] bool isRunning() const noexcept;
// // 
// // private:
// //     Display display_;
// //     Keyboard keyboard_;
// //     CRT crt_;
// // 
// //     bool running_{false};
// // };
// // 
// // }
