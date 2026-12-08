
#include "hardware/machine.hpp"
#include "terminal/serial_bridge.hpp"

#include <atomic>
#include <chrono>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <thread>

namespace {

using Clock = std::chrono::steady_clock;

constexpr auto MACHINE_STEP_DELAY = std::chrono::milliseconds(1);

constexpr char BOOT_ROM[] = "build/rom/basic.rom";

} // namespace

int main() {
  try {
    homecomputer::Machine machine;
    terminal::SerialBridge teletyper(machine.uart());
    std::atomic<bool> stopRequested{false};

    machine.powerOn();
    if (!machine.loadBootstrapROM(BOOT_ROM)) {
      machine.powerOff();
      throw std::runtime_error("Failed to load bootstrap ROM");
    }

    std::thread machineThread([&]() {
      auto previous = Clock::now();
      while (!stopRequested.load()) {
        const auto now = Clock::now();
        machine.runFor(std::chrono::duration_cast<std::chrono::nanoseconds>(now - previous));
        previous = now;
        std::this_thread::sleep_for(MACHINE_STEP_DELAY);
      }
    });

    try {
      teletyper.run(stopRequested);
    } catch (...) {
      stopRequested.store(true);
      machineThread.join();
      machine.powerOff();
      throw;
    }

    stopRequested.store(true);
    machineThread.join();
    machine.powerOff();
  } catch (const std::exception &error) {
    std::cerr << "Fatal error: " << error.what() << '\n';
    return 1;
  }
  return 0;
}
// #include "hardware/machine.hpp"
// #include "terminal/serial_bridge.hpp"
// 
// #include <atomic>
// #include <chrono>
// #include <exception>
// #include <iostream>
// #include <stdexcept>
// #include <thread>
// 
// namespace {
// 
// using Clock = std::chrono::steady_clock;
// 
// constexpr auto MACHINE_STEP_DELAY = std::chrono::milliseconds(1);
// 
// constexpr char BOOT_ROM[] = "build/rom/basic.rom";
// 
// } // namespace
// 
// /* Legacy main retained for comparison.
// int main() {
//   int exitCode = 0;
// 
//   try {
//     homecomputer::Machine machine;
//     terminal::SerialBridge teletyper(machine.uart());
// 
//     std::atomic<bool> stopRequested{false};
// 
//     std::thread bridgeThread;
//     std::thread machineThread;
// 
//     std::exception_ptr bridgeError;
//     std::exception_ptr machineError;
// 
//     bool machinePoweredOn = false;
// 
//     try {
//       if (!machine.loadBootstrapROM(BOOT_ROM)) {
//         throw std::runtime_error("Failed to load bootstrap ROM");
//       }
// 
//       machine.powerOn();
//       machinePoweredOn = true;
// 
//       machineThread = std::thread([&]() {
//         try {
//           auto previous = Clock::now();
// 
//           while (!stopRequested.load()) {
//             const auto now = Clock::now();
//             const auto elapsed = now - previous;
// 
//             previous = now;
// 
//             machine.runFor(
//                 std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed));
// 
//             std::this_thread::sleep_for(MACHINE_STEP_DELAY);
//           }
//         } catch (...) {
//           machineError = std::current_exception();
//           stopRequested.store(true);
//         }
//       });
// 
//       bridgeThread = std::thread([&]() {
//         try {
//           teletyper.run(stopRequested);
//         } catch (...) {
//           bridgeError = std::current_exception();
//           stopRequested.store(true);
//         }
//       });
// 
//       bridgeThread.join();
// 
//       stopRequested.store(true);
// 
//       if (machineThread.joinable()) {
//         machineThread.join();
//       }
// 
//       if (bridgeError) {
//         std::rethrow_exception(bridgeError);
//       }
// 
//       if (machineError) {
//         std::rethrow_exception(machineError);
//       }
// 
//       terminalThread.join();
// 
//       stopRequested.store(true);
// 
//       if (machineThread.joinable()) {
//         machineThread.join();
//       }
// 
//       if (terminalError) {
//         std::rethrow_exception(terminalError);
//       }
// 
//       if (machineError) {
//         std::rethrow_exception(machineError);
//       }
//     } catch (...) {
//       stopRequested.store(true);
// 
//       if (bridgeThread.joinable()) {
//         bridgeThread.join();
//       }
// 
//       if (machineThread.joinable()) {
//         machineThread.join();
//       }
// 
//       if (machinePoweredOn) {
//         machine.powerOff();
//       }
// 
//       throw;
//     }
// 
//     if (machinePoweredOn) {
//       machine.powerOff();
//     }
//   } catch (const std::exception &error) {
//     std::cerr << "Fatal error: " << error.what() << '\n';
// 
//     exitCode = 1;
//   } catch (...) {
//     std::cerr << "Fatal error: unknown exception\n";
// 
//     exitCode = 1;
//   }
// 
//   return exitCode;
// }
// #endif
// int legacyMain() {
//   return 0;
// }
// */
// 
// int main() {
//   try {
//     homecomputer::Machine machine;
//     terminal::SerialBridge teletyper(machine.uart());
//     std::atomic<bool> stopRequested{false};
//     if (!machine.loadbootstraprom(BOOT_ROM)) {
//       throw std::runtime_error("Failed to load bootstrap ROM");
//     }
//     machine.powerOn();
//     std::thread machineThread([&]() {
//       auto previous = Clock::now();
//       while (!stopRequested.load()) {
//         const auto now = Clock::now();
//         machine.runFor(std::chrono::duration_cast<std::chrono::nanoseconds>(now - previous));
//         previous = now;
//         std::this_thread::sleep_for(MACHINE_STEP_DELAY);
//       }
//     });
//     try {
//       teletyper.run(stopRequested);
//     } catch (...) {
//       stopRequested.store(true);
//       machineThread.join();
//       machine.powerOff();
//       throw;
//     }
//     stopRequested.store(true);
//     machineThread.join();
//     machine.powerOff();
//   } catch (const std::exception &error) {
//     std::cerr << "Fatal error: " << error.what() << '\n';
//     return 1;
//   }
//   return 0;
// }
