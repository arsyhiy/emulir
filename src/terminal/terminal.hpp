#pragma once

#include "interfaces/terminal/terminal_backend.hpp"

#include "terminal/display/display.hpp"
#include "terminal/keyboard/keyboard.hpp"
#include "terminal/crt/crt.hpp"

#include <cstdint>

namespace terminal {

class Terminal : public homecomputer::TerminalBackend {
public:
    Terminal() = default;
    ~Terminal() override = default;

    Terminal(const Terminal&) = delete;
    Terminal& operator=(const Terminal&) = delete;

    bool initialize() override;
    void shutdown() override;

    void update() override;

    void receiveByte(std::uint8_t value) override;
    bool readByte(std::uint8_t& value) override;

    void render() override;

    [[nodiscard]] bool isRunning() const noexcept override;

private:
    Display display_;
    Keyboard keyboard_;
    CRT crt_;

    bool running_{false};
};

}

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
