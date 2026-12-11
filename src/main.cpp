#include "machine/machine.hpp"
#include "machine/frontpanel/cli_panel.hpp"
#include "terminal/serial_bridge.hpp"

#include <atomic>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {

void printUsage(const char* executable) {
  std::cout << "Usage: " << executable << " [--basic] [--bootwith <image>.bin]\n";
}

}

int main(int argc, char* argv[]) {
  try {
    std::string bootstrapPath;
    bool loadBasic = false;
    for (int i = 1; i < argc; ++i) {
      const std::string argument = argv[i];
      if (argument == "--help" || argument == "-h") {
        printUsage(argv[0]);
        return 0;
      }
      if (argument == "--bootwith" && i + 1 < argc) {
        bootstrapPath = argv[++i];
        continue;
      }
      if (argument == "--basic") {
        loadBasic = true;
        continue;
      }
      printUsage(argv[0]);
      throw std::invalid_argument("unknown or incomplete argument: " + argument);
    }
    const bool altairBasic = !bootstrapPath.empty() || loadBasic;
    altair::MachineConfig config;
    if (altairBasic) {
      config.ramBase = 0x0000;
      config.ramSize = 0x1000;
      config.installROM = false;
      config.mits88SIO = true;
    } else {
      // Сохранённый профиль домашней машины.
      config.ramBase = 0x3000;
      // Старый профиль RAM/ROM оставлен для запуска без флагов.
      config.installROM = true;
      config.romSlot = 2;
      config.romBase = 0x0000;
      config.romSize = 0x1000;
      config.romPath = "build/basic.rom";
    }
    config.installUART = true;
    config.frontPanel = true;
    altair::Machine machine(config);
    machine.bus().setSenseSwitches(altairBasic ? 0x00 : 0xFF);
    if (!bootstrapPath.empty() || loadBasic) {
      const std::string imagePath = bootstrapPath.empty() ? "altairbasic/4kbas.bin" : bootstrapPath;
      std::ifstream input(imagePath, std::ios::binary);
      if (!input) {
        throw std::runtime_error("cannot open BASIC image: " + imagePath);
      }
      const std::vector<char> image{
          std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
      if (image.empty() || image.size() > config.ramSize) {
        throw std::runtime_error("BASIC image must contain 1..4096 bytes");
      }
      for (std::size_t i = 0; i < image.size(); ++i) {
        machine.bus().writeMemory(static_cast<std::uint16_t>(i),
                                  static_cast<std::uint8_t>(image[i]));
      }
      std::cout << "BASIC image loaded at 0x0000 (" << image.size() << " bytes)\n";
    }
    machine.powerOn();


    std::cout << "Altair 8800 prototype initialized\n";
    std::cout << "S-100 Bus: " << machine.bus().slotCount() << " slots\n";
    std::cout << "RAM: " << config.ramSize << " bytes at 0x"
    << std::hex << std::setw(4) << std::setfill('0')
    << config.ramBase << std::dec << "\n";
    if (config.installROM) {
      std::cout << "Firmware: " << config.romPath << " at 0x"
      << std::hex << std::setw(4) << std::setfill('0')
      << config.romBase << std::dec << "\n";
    }
    std::cout << "UART: ports " << (config.mits88SIO ? "0x00-0x01" : "0x50-0x51")
              << ", listening on 127.0.0.1:8765\n";
    std::cout << "\n";

    std::atomic<bool> stopBridge(false);
    auto bridgeThread = std::thread([&machine, &stopBridge]() {
      try {
        terminal::SerialBridge bridge(*machine.uartCard());
        bridge.run(stopBridge);
      } catch (const std::exception& e) {
        std::cerr << "Serial bridge error: " << e.what() << '\n';
      }
    });

    std::atomic<bool> stopCPU(false);
    auto cpuThread = std::thread([&machine, &stopCPU]() {
      machine.cpu().start(0x0000);
      while (!stopCPU.load()) {
        machine.cpu().step();
        std::this_thread::yield();
      }

    });
    std::cout << (altairBasic ? "Altair BASIC profile" : "Legacy firmware profile")
              << " active. Connect teletyper to 127.0.0.1:8765\n";
    std::cout << "Type 'q' in the front panel to quit.\n\n";

    machine.frontPanel().powerOn();
    altair::CLIFrontPanel panel(machine.bus());
    panel.run();

    stopCPU.store(true);
    stopBridge.store(true);
    cpuThread.join();
    bridgeThread.join();
    machine.powerOff();

    std::cout << "Goodbye.\n";
    return 0;
  } catch (const std::exception& e) {
    std::cerr << "Fatal error: " << e.what() << '\n';
    return 1;
  }
}
