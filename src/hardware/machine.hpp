
#pragma once

#include "hardware/bus/bus.hpp"
#include "hardware/cpu/cpu.hpp"

#include "hardware/devices/uart.hpp"
#include "hardware/devices/binary_loader.hpp"

#include "hardware/input/keyboard.hpp"
#include "hardware/interrupt/interrupt.hpp"
#include "hardware/sound/sound.hpp"
#include "hardware/storage/storage.hpp"
#include "hardware/timer/timer.hpp"
#include "hardware/video/video.hpp"

#include <chrono>
#include <cstddef>
#include <cstdint>

namespace homecomputer {

class Machine {
public:
    enum class Profile {
        HomeComputer,
        Altair8800Base,
    };
    explicit Machine(Profile profile = Profile::HomeComputer);

    // Power
    void powerOn();
    void powerOff();

    [[nodiscard]] bool isRunning() const noexcept;

    // CPU execution
    void run(std::size_t instructionCount);
    void runFor(std::chrono::nanoseconds elapsed);

    [[nodiscard]] bool runProgram(
        std::uint16_t address,
        std::size_t maxInstructions
    );

    [[nodiscard]] bool startProgram(std::uint16_t address);
    [[nodiscard]] bool programHalted() const noexcept;

    // Devices
    void updateDevices();
    void render();

    void keyDown(std::uint8_t code);
    void keyUp(std::uint8_t code);

    // UART
    [[nodiscard]] UART& uart() noexcept
    {
        return uart_;
    }

    // Memory and programs
    [[nodiscard]] bool loadROM(
        const char* filepath,
        std::uint16_t address
    );

    [[nodiscard]] bool loadProgram(
        const char* filepath,
        std::uint16_t address
    );

    [[nodiscard]] std::uint8_t* getMemory() noexcept;

    [[nodiscard]] const std::uint8_t* getVideoMemory() const noexcept;

    [[nodiscard]] const std::uint32_t* framebuffer() const noexcept;



bool loadBootstrapROM(const std::string& path);

private:
    // Core
    Bus bus_;
    CPU cpu_;

    // Devices
    Video video_;
    Keyboard keyboard_;
    Storage storage_;
    Sound sound_;
    Timer timer_;
    InterruptController interrupts_;
    UART uart_;
    BinaryLoader binaryLoader_;

    bool running_{false};

    // CPU clock
    static constexpr std::uint64_t CLOCK_HZ = 2'000'000;

    std::uint64_t cycleRemainder_{0};
    std::int64_t cycleCredit_{0};
};

} // namespace homecomputer


// #pragma once
// 
// #include "hardware/bus/bus.hpp"
// #include "hardware/cpu/cpu.hpp"
// #include "hardware/devices/uart.hpp"
// #include "hardware/input/keyboard.hpp"
// #include "hardware/interrupt/interrupt.hpp"
// #include "hardware/sound/sound.hpp"
// #include "hardware/storage/storage.hpp"
// #include "hardware/timer/timer.hpp"
// #include "hardware/video/video.hpp"
// #include "hardware/devices/binary_loader.hpp"
// 
// #include <cstddef>
// #include <cstdint>
// #include <chrono>
// 
// namespace homecomputer {
// 
// class Machine {
// public:
//     Machine();
// 
//     void powerOn();
//     void powerOff();
// 
//     [[nodiscard]] bool isRunning() const noexcept;
// 
//     void run(std::size_t instructionCount);
//     void updateDevices();
//     void render();
// 
//     void keyDown(std::uint8_t code);
//     void keyUp(std::uint8_t code);
// 
//     [[nodiscard]] UART& uart() noexcept
//     {
//         return uart_;
//     }
// 
//     [[nodiscard]] bool loadROM(
//         const char* filepath,
//         std::uint16_t address
//     );
// 
//     [[nodiscard]] bool loadProgram(
//         const char* filepath,
//         std::uint16_t address
//     );
// 
//     [[nodiscard]] std::uint8_t* getMemory() noexcept;
//     [[nodiscard]] const std::uint8_t* getVideoMemory() const noexcept;
//     [[nodiscard]] const std::uint32_t* framebuffer() const noexcept;
// 
//     [[nodiscard]] bool runProgram(
//         std::uint16_t address,
//         std::size_t maxInstructions
//     );
// 
//     [[nodiscard]] bool startProgram(std::uint16_t address);
//     [[nodiscard]] bool programHalted() const noexcept;
// 
// void runFor(std::chrono::nanoseconds elapsed);
// 
// private:
//     Bus bus_;
//     CPU cpu_;
//     Video video_;
//     Keyboard keyboard_;
//     Storage storage_;
//     Sound sound_;
//     Timer timer_;
//     InterruptController interrupts_;
//     UART uart_;
//     BinaryLoader binaryLoader_;
// 
//     bool running_{false};
// 
// 
// static constexpr std::uint64_t CLOCK_HZ = 2'000'000;
// 
// std::uint64_t cycleRemainder_{0};
// std::int64_t cycleCredit_{0};
// };
// 
// } // namespace homecomputer


// #pragma once
// 
// #include "hardware/bus/bus.hpp"
// #include "hardware/cpu/cpu.hpp"
// #include "hardware/input/keyboard.hpp"
// #include "hardware/interrupt/interrupt.hpp"
// #include "hardware/sound/sound.hpp"
// #include "hardware/storage/storage.hpp"
// #include "hardware/timer/timer.hpp"
// #include "hardware/video/video.hpp"
// 
// #include "hardware/devices/uart.hpp"
// 
// #include <cstddef>
// #include <cstdint>
// 
// namespace homecomputer {
// 
// class Machine {
// public:
//     Machine();
// 
//     void powerOn();
//     void powerOff();
// 
//     [[nodiscard]] bool isRunning() const noexcept;
// 
//     void run(std::size_t instructionCount);
//     void updateDevices();
//     void render();
// 
//     void keyDown(std::uint8_t code);
//     void keyUp(std::uint8_t code);
// 
//     [[nodiscard]] bool loadROM(
//         const char* filepath,
//         std::uint16_t address
//     );
// 
//     [[nodiscard]] bool loadProgram(
//         const char* filepath,
//         std::uint16_t address
//     );
// 
//     [[nodiscard]] std::uint8_t* getMemory() noexcept;
//     [[nodiscard]] const std::uint8_t* getVideoMemory() const noexcept;
//     [[nodiscard]] const std::uint32_t* framebuffer() const noexcept;
// 
//     [[nodiscard]] bool runProgram(
//         std::uint16_t address,
//         std::size_t maxInstructions
//     );
// 
// bool startProgram(std::uint16_t address);
// [[nodiscard]] bool programHalted() const noexcept;
// 
// 
// UART& uart() noexcept
// {
//     return uart_;
// }
// private:
// UART uart_;
// 
// Bus bus_;
// CPU cpu_;
// Video video_;
// Keyboard keyboard_;
// Storage storage_;
// Sound sound_;
// Timer timer_;
// InterruptController interrupts_;
// 
// bool running_{false};
// };
// 
// }
// // namespace homecomputer
// // #pragma once
// // 
// // #include "hardware/bus/bus.hpp"
// // #include "hardware/cpu/cpu.hpp"
// // #include "hardware/input/keyboard.hpp"
// // #include "hardware/interrupt/interrupt.hpp"
// // #include "hardware/sound/sound.hpp"
// // #include "hardware/storage/storage.hpp"
// // #include "hardware/timer/timer.hpp"
// // #include "hardware/video/video.hpp"
// // 
// // #include <cstdint>
// // 
// // #include <cstddef>
// // 
// // namespace homecomputer {
// // 
// //   class Machine {
// //   public:
// //     Machine();
// // 
// //     void powerOn();
// //     void powerOff();
// //     [[nodiscard]] bool isRunning() const noexcept;
// // 
// //     // Пока один шаг = одна инструкция CPU; позднее заменим на бюджет тактов.
// //     void run(std::size_t instructionCount);
// //     void updateDevices();
// //     void render();
// //     void keyDown(std::uint8_t code);
// //     void keyUp(std::uint8_t code);
// //     [[nodiscard]] bool loadROM(const char* filepath, std::uint16_t address);
// //     [[nodiscard]] bool loadProgram(const char* filepath, std::uint16_t address);
// //     [[nodiscard]] std::uint8_t* getMemory() noexcept;
// //     [[nodiscard]] const std::uint8_t* getVideoMemory() const noexcept;
// // 
// // 
// //     [[nodiscard]] const std::uint32_t* framebuffer() const noexcept;
// // 
// //   private:
// //     Bus bus_;
// //     CPU cpu_;
// //     Video video_;
// //     Keyboard keyboard_;
// //     Storage storage_;
// //     Sound sound_;
// //     Timer timer_;
// //     InterruptController interrupts_;
// // 
// //     bool running_{false};
// //   };
// // 
// // } // namespace homecomputer
