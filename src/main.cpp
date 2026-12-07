#include "hardware/machine.hpp"
#include "terminal/terminal.hpp"

#include <atomic>
#include <chrono>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <thread>

namespace {

using Clock = std::chrono::steady_clock;

constexpr auto TERMINAL_FRAME_DELAY = std::chrono::microseconds(16667);

constexpr auto MACHINE_STEP_DELAY = std::chrono::milliseconds(1);

constexpr char BOOT_ROM[] = "build/rom/basic.rom";

} // namespace

int main() {
  int exitCode = 0;

  try {
    terminal::Terminal device;
    homecomputer::Machine machine;

    device.connect(machine.uart());

    std::atomic<bool> stopRequested{false};

    std::thread terminalThread;
    std::thread machineThread;

    std::exception_ptr terminalError;
    std::exception_ptr machineError;

    bool machinePoweredOn = false;

    try {
      if (!machine.loadBootstrapROM(BOOT_ROM)) {
        throw std::runtime_error("Failed to load bootstrap ROM");
      }

      machine.powerOn();
      machinePoweredOn = true;

      machineThread = std::thread([&]() {
        try {
          auto previous = Clock::now();

          while (!stopRequested.load()) {
            const auto now = Clock::now();
            const auto elapsed = now - previous;

            previous = now;

            machine.runFor(
                std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed));

            std::this_thread::sleep_for(MACHINE_STEP_DELAY);
          }
        } catch (...) {
          machineError = std::current_exception();
          stopRequested.store(true);
        }
      });

      terminalThread = std::thread([&]() {
        try {
          if (!device.initialize()) {
            throw std::runtime_error("Failed to initialize terminal");
          }

          while (!stopRequested.load() && device.isRunning()) {
            const auto frameStart = Clock::now();

            device.update();

            if (!device.isRunning()) {
              break;
            }

            device.render();

            std::this_thread::sleep_until(frameStart + TERMINAL_FRAME_DELAY);
          }
        } catch (...) {
          terminalError = std::current_exception();
        }

        device.shutdown();

        stopRequested.store(true);
      });

      terminalThread.join();

      stopRequested.store(true);

      if (machineThread.joinable()) {
        machineThread.join();
      }

      if (terminalError) {
        std::rethrow_exception(terminalError);
      }

      if (machineError) {
        std::rethrow_exception(machineError);
      }
    } catch (...) {
      stopRequested.store(true);

      if (terminalThread.joinable()) {
        terminalThread.join();
      }

      if (machineThread.joinable()) {
        machineThread.join();
      }

      if (machinePoweredOn) {
        machine.powerOff();
      }

      throw;
    }

    if (machinePoweredOn) {
      machine.powerOff();
    }
  } catch (const std::exception &error) {
    std::cerr << "Fatal error: " << error.what() << '\n';

    exitCode = 1;
  } catch (...) {
    std::cerr << "Fatal error: unknown exception\n";

    exitCode = 1;
  }

  return exitCode;
}
