#include "hardware/machine.hpp"
#include "hardware/frontpanel/cli_panel.hpp"
#include "terminal/serial_bridge.hpp"

#include <iostream>
#include <thread>
#include <atomic>

// Minimal Altair 8800 prototype with S-100 bus and CLI front panel

int main() {
    try {
        // Create machine with S-100 prototype configuration
        altair::MachineConfig config;
        config.slotCount = 8;
        config.ramSize = 256;
        config.ramBase = 0x0000;
        config.installUART = true;
        config.frontPanel = true;

        altair::Machine machine(config);
        machine.powerOn();

        std::cout << "Altair 8800 prototype initialized\n";
        std::cout << "S-100 Bus: " << machine.bus().slotCount() << " slots\n";
        std::cout << "RAM: " << config.ramSize << " bytes at 0x" 
                  << std::hex << config.ramBase << std::dec << "\n";
        std::cout << "UART: ports 0x00-0x01, listening on 127.0.0.1:8765\n";
        std::cout << "\n";

        // Start serial bridge in background thread
        std::atomic<bool> stopBridge(false);
        auto bridgeThread = std::thread([&machine, &stopBridge]() {
            try {
                terminal::SerialBridge bridge(*machine.uartCard());
                bridge.run(stopBridge);
            } catch (const std::exception& e) {
                std::cerr << "Serial bridge error: " << e.what() << '\n';
            }
        });

        // Run interactive CLI front panel
        machine.frontPanel().powerOn();
        altair::CLIFrontPanel panel(machine.bus());
        panel.run();

        // Shutdown
        stopBridge.store(true);
        bridgeThread.join();
        machine.powerOff();

        std::cout << "Goodbye.\n";
        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << '\n';
        return 1;
    }
}
