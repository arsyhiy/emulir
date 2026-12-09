#include "hardware/machine.hpp"
#include "hardware/frontpanel/cli_panel.hpp"
#include "terminal/serial_bridge.hpp"

#include <atomic>
#include <iomanip>
#include <iostream>
#include <thread>

int main() {
    try {
        altair::MachineConfig config;

        // --- Firmware BASIC (comment out this block to disable) ---
        config.ramBase = 0x3000;
        config.ramSize = 0xD000;
        config.installROM = true;
        config.romSlot = 2;
        config.romBase = 0x0000;
        config.romSize = 0x1000;
        config.romPath = "build/basic.rom";
        // --- End firmware BASIC ---

        config.installUART = true;
        config.frontPanel = true;

        altair::Machine machine(config);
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
        std::cout << "UART: ports 0x50-0x51, listening on 127.0.0.1:8765\n";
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

        std::cout << "Firmware CPU running. Connect teletyper to 127.0.0.1:8765\n";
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
