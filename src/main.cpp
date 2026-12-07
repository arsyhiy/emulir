#include "hardware/machine.hpp"
#include "terminal/terminal.hpp"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <thread>

namespace {

using Clock = std::chrono::steady_clock;

constexpr auto TERMINAL_FRAME_DELAY = std::chrono::microseconds(16667);

constexpr auto MACHINE_STEP_DELAY = std::chrono::milliseconds(1);

constexpr char BOOT_ROM[] = "build/rom/basic.rom";

constexpr std::uint16_t BOOT_ADDRESS = 0x0000;

} // namespace

int main() {
  int exitCode = 0;

  try {
    terminal::Terminal device;

    homecomputer::Machine machine;

    device.connect(machine.uart());

    if (!device.initialize()) {
      throw std::runtime_error("Failed to initialize terminal");
    }

    bool machinePoweredOn = false;

    std::atomic<bool> machineRunning{false};

    std::thread machineThread;
    std::exception_ptr machineError;

    try {
      if (!machine.loadROM(
              BOOT_ROM,
              BOOT_ADDRESS)) {
        throw std::runtime_error("Failed to load bootstrap ROM");
      }

      machine.powerOn();
      machinePoweredOn = true;

      machineRunning.store(true);

      machineThread = std::thread([&]() {
        try {
          auto previous = Clock::now();

          while (machineRunning.load()) {
            const auto now = Clock::now();
            const auto elapsed = now - previous;

            previous = now;

            machine.runFor(
                std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed));

            std::this_thread::sleep_for(MACHINE_STEP_DELAY);
          }
        } catch (...) {
          machineError = std::current_exception();
          machineRunning.store(false);
        }
      });

      while (device.isRunning() && machineRunning.load()) {

        const auto frameStart = Clock::now();

        device.update();

        if (!device.isRunning()) {
          break;
        }

        device.render();

        std::this_thread::sleep_until(frameStart + TERMINAL_FRAME_DELAY);
      }
    } catch (...) {
      machineRunning.store(false);

      if (machineThread.joinable()) {
        machineThread.join();
      }

      if (machinePoweredOn) {
        machine.powerOff();
      }

      device.shutdown();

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

    device.shutdown();
  } catch (const std::exception &error) {
    std::cerr << "Fatal error: " << error.what() << '\n';

    exitCode = 1;
  } catch (...) {
    std::cerr << "Fatal error: unknown exception\n";
    exitCode = 1;
  }

  return exitCode;
}
