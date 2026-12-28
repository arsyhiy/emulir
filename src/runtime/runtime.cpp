#include "runtime/runtime.hpp"

#include "cards/s100_uart_card.hpp"
#include "cli/cli_panel.hpp"
#include "s100/s100_cards.hpp"
#include "serialbridge/serial_bridge.hpp"

#include <atomic>
#include <cstdint>
#include <exception>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <utility>

namespace altair {
namespace {

void printConfiguration(const Profile &profile) {
  const auto &config = profile.config;

  std::cout << "Altair 8800 initialized\n";
  std::cout << "Profile: " << profile.label << '\n';
  std::cout << "S-100 Bus: slots configured\n";
  std::cout << "RAM: " << config.ramSize << " bytes at 0x" << std::hex
            << std::setw(4) << std::setfill('0') << config.ramBase << std::dec
            << '\n';

  if (config.installROM) {
    std::cout << "ROM: " << config.romPath << " at 0x" << std::hex
              << config.romBase << std::dec << '\n';
  }

  if (!profile.displayImagePath.empty()) {
    std::cout << "Boot image: " << profile.displayImagePath << '\n';
  }

  std::cout << "UART: ports 0x" << std::hex
            << static_cast<unsigned>(config.uartBasePort) << "-0x"
            << static_cast<unsigned>(config.uartBasePort + 1U) << std::dec
            << '\n';

  std::cout << "Serial bridge: 127.0.0.1:8765\n\n";
}

s100::UARTCard *findUartCard(Machine &machine, const MachineConfig &config) {
  auto *card = machine.bus().cardInSlot(config.uartSlot);
  auto *uart = dynamic_cast<s100::UARTCard *>(card);
  if (uart == nullptr) {
    throw std::runtime_error("UART card is not installed in configured slot");
  }
  return uart;
}

} // namespace

Runtime::Runtime(std::unique_ptr<Machine> machine, Profile profile)
    : machine_(std::move(machine)), profile_(std::move(profile)) {}

Runtime::~Runtime() { stop(); }






void Runtime::runCPU() {
    {
        std::lock_guard<std::mutex> lock(cpuMutex_);
        cpuRunning_ = true;
        stepRequested_ = false;
    }

    cpuCV_.notify_one();
}

void Runtime::stopCPU() {
    {
        std::lock_guard<std::mutex> lock(cpuMutex_);
        cpuRunning_ = false;
        stepRequested_ = false;
    }
}

// void Runtime::stop() noexcept {
//     stopCPU_.store(true);
//     stopBridge_.store(true);
// 
//     cpuCV_.notify_all();
// 
//     if (cpuThread_.joinable()) {
//         cpuThread_.join();
//     }
// 
//     if (bridgeThread_.joinable()) {
//         bridgeThread_.join();
//     }
// 
//     if (machine_) {
//         machine_->powerOff();
//     }
// }

void Runtime::singleStep() {
    {
        std::lock_guard<std::mutex> lock(cpuMutex_);

        if (cpuRunning_) {
            return;
        }

        stepRequested_ = true;
    }

    cpuCV_.notify_one();
}

void Runtime::start() {
  if (!machine_) {
    throw std::logic_error("Runtime::start called with null machine");
  }

  machine_->powerOn();
  applyProfile(*machine_, profile_);

  printConfiguration(profile_);

  auto *uart = findUartCard(*machine_, profile_.config);

  stopCPU_.store(false);
  stopBridge_.store(false);

  bridgeThread_ = std::thread([this, uart]() {
    try {
      terminal::SerialBridge bridge(*uart);
      bridge.run(stopBridge_);
    } catch (const std::exception &e) {
      std::cerr << "Serial bridge error: " << e.what() << '\n';
      stopBridge_.store(true);
    }
  });

  // const std::uint16_t startAddress = profile_.startAddress;
  // cpuThread_ = std::thread([this, startAddress]() {
  //   try {
  //     machine_->start(startAddress);
  //     while (!stopCPU_.load() && !machine_->cpu().halted()) {
  //       machine_->step();
  //       std::this_thread::yield();
  //     }
  //   } catch (const std::exception &e) {
  //     std::cerr << "CPU error: " << e.what() << '\n';
  //     stopCPU_.store(true);
  //   }
  // });

const std::uint16_t startAddress = profile_.startAddress;

machine_->start(startAddress);

cpuThread_ = std::thread([this]() {
    try {
        while (!stopCPU_.load()) {
            std::unique_lock<std::mutex> lock(cpuMutex_);

            cpuCV_.wait(lock, [this]() {
                return stopCPU_.load() || cpuRunning_ || stepRequested_;
            });

            if (stopCPU_.load()) {
                break;
            }

            if (machine_->cpu().halted()) {
                cpuRunning_ = false;
                stepRequested_ = false;
                continue;
            }

            const bool singleStep = stepRequested_;

            if (singleStep) {
                stepRequested_ = false;
            }

            lock.unlock();

            machine_->step();

            if (singleStep) {
                continue;
            }

            std::this_thread::yield();
        }
    } catch (const std::exception &e) {
        std::cerr << "CPU error: " << e.what() << '\n';
        stopCPU_.store(true);
    }
});

  machine_->frontPanel().powerOn();

  std::cout << profile_.label << " profile active.\n";
  std::cout << "Connect terminal to 127.0.0.1:8765\n";
  std::cout << "Type 'q' in the front panel to quit.\n\n";
}

// void Runtime::runFrontPanel() {
//   CLIFrontPanel panel(machine_->bus());
//   panel.run();
// }

void Runtime::runFrontPanel() {
    start();

    CLIFrontPanel panel(
        machine_->bus(),
        [this]() { runCPU(); },
        [this]() { stopCPU(); },
        [this]() { singleStep(); }
    );

    panel.run();
}

void Runtime::stop() noexcept {
    stopCPU_.store(true);
    stopBridge_.store(true);

    cpuCV_.notify_all();

    if (cpuThread_.joinable()) {
        cpuThread_.join();
    }

    if (bridgeThread_.joinable()) {
        bridgeThread_.join();
    }

    if (machine_) {
        machine_->powerOff();
    }
}

} // namespace altair
