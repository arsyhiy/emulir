


#include "hardware/machine.hpp"
#include "terminal/terminal.hpp"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <thread>

namespace {

constexpr auto TERMINAL_FRAME_DELAY =
    std::chrono::microseconds(16667); // ~60 FPS

constexpr auto MACHINE_STEP_DELAY =
    std::chrono::milliseconds(1);

constexpr char BOOT_ROM[] =
    "firmware/basic/basic.rom";

// constexpr char BOOT_ROM[] =
//     "build/rom/uart_test.rom";

constexpr std::uint16_t BOOT_ADDRESS = 0x0000;

}

int main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;

    homecomputer::Machine machine;
    terminal::Terminal terminal;

    int exitCode = 0;

    bool machinePoweredOn = false;
    bool terminalInitialized = false;

    std::atomic<bool> machineRunning{false};

    std::thread machineThread;
    std::exception_ptr machineError;

    try {
        // Initialize terminal
        if (!terminal.initialize()) {
            throw std::runtime_error(
                "Failed to initialize ADM-3A terminal"
            );
        }

        terminalInitialized = true;

        // Load ROM
        if (!machine.loadROM(BOOT_ROM, BOOT_ADDRESS)) {
            throw std::runtime_error(
                "Failed to load bootstrap ROM"
            );
        }

        // Power on machine
        machine.powerOn();
        machinePoweredOn = true;

        // Start machine thread
        machineRunning.store(true);

        machineThread = std::thread([&]() {
            try {
                using clock = std::chrono::steady_clock;

                auto previous = clock::now();

                while (machineRunning.load()) {
                    const auto now = clock::now();
                    const auto elapsed = now - previous;

                    previous = now;

                    machine.runFor(
                        std::chrono::duration_cast<
                            std::chrono::nanoseconds
                        >(elapsed)
                    );

                    std::this_thread::sleep_for(
                        MACHINE_STEP_DELAY
                    );
                }
            }
            catch (...) {
                machineError = std::current_exception();
                machineRunning.store(false);
            }
        });

        // Terminal main loop
        using clock = std::chrono::steady_clock;

        while (terminal.isRunning() &&
               machineRunning.load()) {

            const auto frameStart = clock::now();

            // Update terminal
            terminal.update();

            if (!terminal.isRunning()) {
                break;
            }

            // Terminal -> Machine UART RX
            std::uint8_t input = 0;

            while (terminal.readByte(input)) {
                machine.uart().receiveByte(input);
            }

            // Machine UART TX -> Terminal
            std::uint8_t output = 0;

            while (machine.uart().readTransmitted(output)) {
                terminal.receiveByte(output);
            }

            // Render terminal
            terminal.render();

            // Maintain ~60 FPS
            std::this_thread::sleep_until(
                frameStart + TERMINAL_FRAME_DELAY
            );
        }
    }
    catch (const std::exception& error) {
        std::cerr << "Fatal error: "
                  << error.what() << '\n';

        exitCode = 1;
    }

    // Shutdown
    machineRunning.store(false);

    if (machineThread.joinable()) {
        machineThread.join();
    }

    if (machineError) {
        try {
            std::rethrow_exception(machineError);
        }
        catch (const std::exception& error) {
            std::cerr << "Machine error: "
                      << error.what() << '\n';

            exitCode = 1;
        }
        catch (...) {
            std::cerr << "Machine error: unknown exception\n";
            exitCode = 1;
        }
    }

    if (machinePoweredOn) {
        machine.powerOff();
    }

    if (terminalInitialized) {
        terminal.shutdown();
    }

    return exitCode;
}


// #include "hardware/machine.hpp"
// #include "terminal/terminal.hpp"
// 
// #include <atomic>
// #include <chrono>
// #include <cstddef>
// #include <cstdint>
// #include <exception>
// #include <iostream>
// #include <stdexcept>
// #include <thread>
// 
// namespace {
// 
// // Machine configuration
// constexpr std::size_t INSTRUCTIONS_PER_STEP = 2000;
// 
// // Terminal configuration
// constexpr auto TERMINAL_FRAME_DELAY =
//     std::chrono::milliseconds(16);
// 
// // Boot configuration
// constexpr char BOOT_ROM[] = "firmware/basic/basic.rom";
// constexpr std::uint16_t BOOT_ADDRESS = 0x0000;
// 
// }
// 
// // ============================================================
// // Main
// // ============================================================
// 
// int main(int argc, char* argv[])
// {
//     (void)argc;
//     (void)argv;
// 
//     homecomputer::Machine machine;
//     terminal::Terminal terminal;
// 
//     int exitCode = 0;
// 
//     bool machinePoweredOn = false;
//     bool terminalInitialized = false;
// 
//     std::atomic<bool> machineRunning{false};
// 
//     std::thread machineThread;
//     std::exception_ptr machineError;
// 
//     try {
// 
//         // ----------------------------------------------------
//         // Initialize terminal
//         // ----------------------------------------------------
// 
//         if (!terminal.initialize()) {
//             throw std::runtime_error(
//                 "Failed to initialize ADM-3A terminal"
//             );
//         }
// 
//         terminalInitialized = true;
// 
//         // ----------------------------------------------------
//         // Load bootstrap ROM
//         // ----------------------------------------------------
// 
//         if (!machine.loadROM(BOOT_ROM, BOOT_ADDRESS)) {
//             throw std::runtime_error(
//                 "Failed to load bootstrap ROM"
//             );
//         }
// 
//         // ----------------------------------------------------
//         // Power on machine
//         // ----------------------------------------------------
// 
//         machine.powerOn();
//         machinePoweredOn = true;
// 
//         // ----------------------------------------------------
//         // Start machine thread
//         // ----------------------------------------------------
// 
//         machineRunning.store(true);
// 
//         machineThread = std::thread([&]() {
// 
//             try {
// 
//                 while (machineRunning.load()) {
// 
//                     // Machine executes independently.
//                     machine.run(INSTRUCTIONS_PER_STEP);
// 
//                 }
// 
//             }
//             catch (...) {
// 
//                 machineError = std::current_exception();
//                 machineRunning.store(false);
// 
//             }
// 
//         });
// 
//         // ----------------------------------------------------
//         // Terminal main loop
//         // ----------------------------------------------------
// 
//         while (terminal.isRunning() &&
//                machineRunning.load()) {
// 
//             const auto frameStart =
//                 std::chrono::steady_clock::now();
// 
//             // 1. Update terminal
// 
//             terminal.update();
// 
//             if (!terminal.isRunning()) {
//                 break;
//             }
// 
//             // 2. Terminal -> Machine (UART RX)
// 
//             std::uint8_t input = 0;
// 
//             while (terminal.readByte(input)) {
//                 machine.uart().receiveByte(input);
//             }
// 
//             // 3. Machine -> Terminal (UART TX)
// 
//             std::uint8_t output = 0;
// 
//             while (machine.uart().readTransmitted(output)) {
//                 terminal.receiveByte(output);
//             }
// 
//             // 4. Render terminal
// 
//             terminal.render();
// 
//             // 5. Terminal frame timing
// 
//             std::this_thread::sleep_until(
//                 frameStart + TERMINAL_FRAME_DELAY
//             );
// 
//         }
// 
//     }
//     catch (const std::exception& error) {
// 
//         std::cerr << "Fatal error: "
//                   << error.what() << '\n';
// 
//         exitCode = 1;
// 
//     }
// 
//     // ========================================================
//     // Shutdown
//     // ========================================================
// 
//     // 1. Stop machine thread
// 
//     machineRunning.store(false);
// 
//     // 2. Wait for machine thread
// 
//     if (machineThread.joinable()) {
//         machineThread.join();
//     }
// 
//     // 3. Handle machine thread errors
// 
//     if (machineError) {
// 
//         try {
//             std::rethrow_exception(machineError);
//         }
//         catch (const std::exception& error) {
// 
//             std::cerr << "Machine error: "
//                       << error.what() << '\n';
// 
//             exitCode = 1;
// 
//         }
//         catch (...) {
// 
//             std::cerr << "Machine error: unknown exception\n";
//             exitCode = 1;
// 
//         }
// 
//     }
// 
//     // 4. Power off machine
// 
//     if (machinePoweredOn) {
//         machine.powerOff();
//     }
// 
//     // 5. Shutdown terminal
// 
//     if (terminalInitialized) {
//         terminal.shutdown();
//     }
// 
//     return exitCode;
// }



// #include "hardware/machine.hpp"
// #include "terminal/terminal.hpp"
// 
// #include <atomic>
// #include <chrono>
// #include <cstddef>
// #include <cstdint>
// #include <exception>
// #include <iostream>
// #include <stdexcept>
// #include <thread>
// 
// namespace {
// 
//     // Machine configuration
//     constexpr std::size_t INSTRUCTIONS_PER_STEP = 2000;
// 
//     // Terminal configuration
//     constexpr auto TERMINAL_FRAME_DELAY =
//         std::chrono::milliseconds(16);
// 
//     // Boot configuration
//     constexpr char BOOT_ROM[] =
//         "firmware/basic/basic.rom";
// 
//     constexpr std::uint16_t BOOT_ADDRESS = 0x0000;
// 
// }
// 
// // ============================================================
// // Main
// // ============================================================
// 
// int main(int argc, char* argv[])
// {
//     (void)argc;
//     (void)argv;
// 
//     homecomputer::Machine machine;
//     terminal::Terminal terminal;
// 
//     int exitCode = 0;
// 
//     bool machinePoweredOn = false;
//     bool terminalInitialized = false;
// 
//     std::atomic<bool> machineRunning{false};
// 
//     std::thread machineThread;
// 
//     try {
// 
//         // ----------------------------------------------------
//         // Initialize terminal
//         // ----------------------------------------------------
// 
//         if (!terminal.initialize()) {
//             throw std::runtime_error(
//                 "Failed to initialize ADM-3A terminal"
//             );
//         }
// 
//         terminalInitialized = true;
// 
//         // ----------------------------------------------------
//         // Load bootstrap ROM
//         // ----------------------------------------------------
// 
//         if (!machine.loadROM(BOOT_ROM, BOOT_ADDRESS)) {
//             throw std::runtime_error(
//                 "Failed to load bootstrap ROM"
//             );
//         }
// 
//         // ----------------------------------------------------
//         // Power on machine
//         // ----------------------------------------------------
// 
//         machine.powerOn();
//         machinePoweredOn = true;
// 
//         // ----------------------------------------------------
//         // Start machine thread
//         // ----------------------------------------------------
// 
//         machineRunning = true;
// 
//         machineThread = std::thread([&]() {
// 
//             while (machineRunning.load()) {
// 
//                 // Execute CPU instructions independently
//                 machine.run(INSTRUCTIONS_PER_STEP);
// 
//             }
// 
//         });
// 
//         // ----------------------------------------------------
//         // Terminal main loop
//         // ----------------------------------------------------
// 
//         while (terminal.isRunning()) {
// 
//             const auto frameStart =
//                 std::chrono::steady_clock::now();
// 
//             // 1. Update terminal
// 
//             terminal.update();
// 
//             if (!terminal.isRunning()) {
//                 break;
//             }
// 
//             // 2. Keyboard -> UART RX
// 
//             std::uint8_t input = 0;
// 
//             while (terminal.readByte(input)) {
// 
//                 machine.uart().receiveByte(input);
// 
//             }
// 
//             // 3. UART TX -> CRT
// 
//             std::uint8_t output = 0;
// 
//             while (machine.uart().readTransmitted(output)) {
// 
//                 terminal.receiveByte(output);
// 
//             }
// 
//             // 4. Render terminal
// 
//             terminal.render();
// 
//             // 5. Limit terminal frame rate
// 
//             std::this_thread::sleep_until(
//                 frameStart + TERMINAL_FRAME_DELAY
//             );
// 
//         }
// 
//     }
//     catch (const std::exception& error) {
// 
//         std::cerr << "Fatal error: "
//                   << error.what() << '\n';
// 
//         exitCode = 1;
// 
//     }
// 
//     // ========================================================
//     // Shutdown
//     // ========================================================
// 
//     // Stop machine thread
// 
//     machineRunning = false;
// 
//     if (machineThread.joinable()) {
//         machineThread.join();
//     }
// 
//     // Power off machine
// 
//     if (machinePoweredOn) {
//         machine.powerOff();
//     }
// 
//     // Shutdown terminal
// 
//     if (terminalInitialized) {
//         terminal.shutdown();
//     }
// 
//     return exitCode;
// }




// #include "hardware/machine.hpp"
// #include "terminal/terminal.hpp"
// 
// #include <chrono>
// #include <cstddef>
// #include <cstdint>
// #include <exception>
// #include <iostream>
// #include <stdexcept>
// #include <thread>
// 
// namespace {
// 
//   constexpr std::size_t INSTRUCTIONS_PER_FRAME = 2000;
//   constexpr auto FRAME_DELAY = std::chrono::milliseconds(16);
// 
//   constexpr char BOOT_ROM[] = "firmware/basic/basic.rom"; //IDEA: а как насчет сделать его выбираемым без перекомпиляции?
//   constexpr std::uint16_t BOOT_ADDRESS = 0x0000;
// 
// }
// 
// int main(int argc, char* argv[])
// {
//   (void)argc;
//   (void)argv;
// 
//   homecomputer::Machine machine;
//   terminal::Terminal terminal;
// 
//   int exitCode = 0; // а есть смысл делать больше чем true false
//   bool machinePoweredOn = false; //  NOTE: а для терминала нужно?
//   // bool terminalPowerOn = false; 
//   
//   try {
// 
//     // initiaize terminal 
//     if (!terminal.initialize()) {
//       throw std::runtime_error(
//                                "Failed to initialize ADM-3A terminal"
//                                );
//     }
// 
//     // load rom 
//     if (!machine.loadROM(BOOT_ROM, BOOT_ADDRESS)) {
//       throw std::runtime_error(
//                                "Failed to load bootstrap ROM"
//                                );
//     }
// 
//     // power on the computer
//     machine.powerOn();
//     machinePoweredOn = true;
// 
// 
//     while (terminal.isRunning()) {
// 
//       // update terminal
//       terminal.update();
// 
//       if (!terminal.isRunning()) {
//         break;
//       }
// 
//       // 2. Keyboard -> UART RX.
//       //
//       // Терминал передаёт введённые байты
//       // эмулируемому компьютеру.
// 
//       std::uint8_t input = 0;
// 
//       while (terminal.readByte(input)) {
//         machine.uart().receiveByte(input);
//       }
// 
//       // execute cpu instruction per frame
//       machine.run(INSTRUCTIONS_PER_FRAME);
// 
//       // 4. UART TX -> CRT.
//       //
//       // Получаем байты, отправленные процессором,
//       // и передаём их на экран терминала.
// 
//       std::uint8_t output = 0;
// 
//       while (machine.uart().readTransmitted(output)) {
//         terminal.receiveByte(output);
//       }
// 
//       // render crt
// 
//       terminal.render();
// 
//       // 6. Ограничение частоты главного цикла.
//       // in fact program has a timer in here for rythm like mechanical watches
// 
//       std::this_thread::sleep_for(FRAME_DELAY);
//     }
// 
//   } catch (const std::exception& error) {
// 
//     std::cerr << "Fatal error: "
//     << error.what() << '\n';
// 
//     exitCode = 1;
//   }
// 
//   // shutdowning the machine, terminal and exit the program
// 
//   if (machinePoweredOn) {
//     machine.powerOff();
//   }
// 
//   terminal.shutdown();
// 
//   return exitCode;
// }
