#include "hardware/machine.hpp"
#include "interfaces/serial/terminal_adapter.hpp"
#include "interfaces/terminal/terminal_backend.hpp"

#include "terminal/terminal.hpp"
#include "terminal/console/console_terminal.hpp"

//  мне кажется что это не правильно что написано сверху но это работает 

// тоесть мне хочется:

/*
  #include "machine.hpp"
  #include "terminal.hpp"
 */

// чтобы в итогде две сущности взамодествовали чере uart bus

#include <atomic>
#include <chrono>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <thread>

namespace {

using Clock = std::chrono::steady_clock;

constexpr auto TERMINAL_FRAME_DELAY =
    std::chrono::microseconds(16667);

constexpr auto MACHINE_STEP_DELAY =
    std::chrono::milliseconds(1);

// было бы интересно это вытещить в machine и terminal

// надо будет как то вшить что ли, либо так оставить
constexpr char BOOT_ROM[] =
    "build/rom/basic.rom";

// наверное это должнен только знать сам machine
constexpr std::uint16_t BOOT_ADDRESS = 0x0000;

 
// TODO: переделать это в конфигурационный файл 

void printUsage(const char* program)
{
    std::cout
        << "Usage: " << program << " --terminal=<type>\n\n"
        << "Available terminals:\n"
        << "  sdl       SDL2 graphical ADM-3A terminal\n"
        << "  console   Linux console terminal\n";
}

std::unique_ptr<homecomputer::TerminalBackend>

// пусть со стороны terminal он сам делает, тут только вызвает как то  
createTerminal(int argc, char* argv[])
{
    std::string_view type = "sdl";

    for (int i = 1; i < argc; ++i) {
        const std::string_view argument = argv[i];

        if (argument == "--help" || argument == "-h") {
            printUsage(argv[0]);
            return nullptr;
        }

        constexpr std::string_view prefix = "--terminal=";

        if (argument.starts_with(prefix)) {
            type = argument.substr(prefix.size());
        }
        else {
            throw std::runtime_error(
                "Unknown argument: " + std::string(argument)
            );
        }
    }

    if (type == "sdl") {
        return std::make_unique<terminal::Terminal>();
    }

    if (type == "console") {
        return std::make_unique<terminal::ConsoleTerminal>();
    }

    throw std::runtime_error(
        "Unknown terminal type: " + std::string(type)
    );
}

}


int main(int argc, char* argv[])
{
    int exitCode = 0;

    try {
        auto device = createTerminal(argc, argv); // если описывать то со стороны  terminal по пораметрам создаеться терминал тут только вызов и проверка

        if (!device) {
            return 0;
        }

        homecomputer::Machine machine;

        if (!device->initialize()) {
            throw std::runtime_error(
                "Failed to initialize terminal"
            );
        }

        bool machinePoweredOn = false;

        std::atomic<bool> machineRunning{false};

        std::thread machineThread;
        std::exception_ptr machineError;

        try {
            homecomputer::TerminalAdapter adapter( // соединяем машину и терминал?
                machine.uart(),
                *device
            );

            if (!machine.loadROM(BOOT_ROM, BOOT_ADDRESS)) {
                throw std::runtime_error(
                    "Failed to load bootstrap ROM"
                );
            }

            machine.powerOn();
            machinePoweredOn = true;

            machineRunning.store(true);

            machineThread = std::thread([&]() {
                try {
                    auto previous = Clock::now();

                    while (machineRunning.load()) { //  я думаю лично что все что связано с тактом или ритмом как хотите должен решаться в machine  либо привести сущьность такта к одной вещи
                        const auto now = Clock::now();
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

            while (device->isRunning() &&
                   machineRunning.load()) {

                const auto frameStart = Clock::now();

                device->update();

                if (!device->isRunning()) {
                    break;
                }

                adapter.update();

                device->render();

                std::this_thread::sleep_until(
                    frameStart + TERMINAL_FRAME_DELAY
                );
            }
        }
        catch (...) {
            machineRunning.store(false);

            if (machineThread.joinable()) {
                machineThread.join();
            }

            if (machinePoweredOn) {
                machine.powerOff();
            }

            device->shutdown();

            throw;
        }

        machineRunning.store(false);

        if (machineThread.joinable()) {
            machineThread.join();
        }

        if (machineError) {
            std::rethrow_exception(machineError);
        }

        if (machinePoweredOn) {
            machine.powerOff();
        }

        device->shutdown();
    }
    catch (const std::exception& error) {
        std::cerr << "Fatal error: "
                  << error.what() << '\n';

        exitCode = 1;
    }
    catch (...) {
        std::cerr << "Fatal error: unknown exception\n";
        exitCode = 1;
    }

    return exitCode;
}
