
#include "machine/machine.hpp"
#include "machine/frontpanel/cli_panel.hpp"
#include "terminal/serial_bridge.hpp"

#include <algorithm>
#include <atomic>
#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
#include <filesystem>

#include "machine/altair_boot_rom.hpp"
namespace {

constexpr std::size_t BASIC_MAX_SIZE = 0xC000;

struct Options {
    bool basicMode = false;
    std::string imagePath;
    std::string burconDiskPath;
    std::string altairDiskPath;
    std::string altairDisk1Path;
};

void printUsage(const char* executable) {
    std::cout
        << "Usage: " << executable << " [options]\n\n"
        << "Options:\n"
        << "  --basic                    Start Altair BASIC profile\n"
        << "  --bootwith <file>          Load BASIC image at 0x0000\n"
        << "  --burcon <disk-image>      Boot Burcon CP/M using an 88-DISK image\n"
        << "  --altair-cpm <disk-image>  Boot CP/M with Altair ROM and 88-DISK\n"
        << "  --altair-disk1 <disk-image>  Attach drive B to --altair-cpm\n"
        << "  --help, -h                 Show this help\n";
}

Options parseArguments(int argc, char* argv[]) {
    Options options;

    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];

        if (argument == "--help" || argument == "-h") {
            printUsage(argv[0]);
            std::exit(0);
        }

        if (argument == "--basic") {
            options.basicMode = true;
            continue;
        }


        if (argument == "--burcon") {
            if (i + 1 >= argc) {
                throw std::invalid_argument(
                    "--burcon requires a disk image path");
            }
            options.burconDiskPath = argv[++i];
            continue;
        }
        if (argument == "--altair-cpm") {
            if (i + 1 >= argc) {
                throw std::invalid_argument(
                    "--altair-cpm requires a disk image path");
            }
            options.altairDiskPath = argv[++i];
            continue;
        }
        if (argument == "--altair-disk1") {
            if (i + 1 >= argc) {
                throw std::invalid_argument("--altair-disk1 requires a disk image path");
            }
            options.altairDisk1Path = argv[++i];
            continue;
        }
        if (argument == "--bootwith") {
            if (i + 1 >= argc) {
                throw std::invalid_argument(
                    "--bootwith requires a binary image path");
            }

            options.imagePath = argv[++i];
            options.basicMode = true;
            continue;
        }

        throw std::invalid_argument(
            "unknown argument: " + argument);
    }

    return options;
}

std::vector<std::uint8_t> loadImage(const std::string& path) {
    std::ifstream input(path, std::ios::binary);

    if (!input) {
        throw std::runtime_error(
            "cannot open image: " + path);
    }

    // std::vector<std::uint8_t> image(
    //     std::istreambuf_iterator<char>(input),
    //     std::istreambuf_iterator<char>());
std::vector<std::uint8_t> image{
    std::istreambuf_iterator<char>(input),
    std::istreambuf_iterator<char>()
};

    if (image.empty()) {
        throw std::runtime_error("binary image is empty");
    }

    if (image.size() > BASIC_MAX_SIZE) {
        throw std::runtime_error(
            "image exceeds maximum supported size (48 KB)");
    }

    return image;
}


void printConfiguration(
    const altair::MachineConfig& config,
    const std::string& profile,
    const std::string& imagePath) {

    std::cout << "Altair 8800 initialized\n";
    std::cout << "Profile: " << profile << '\n';

    std::cout << "S-100 Bus: "
              << "slots configured\n";

    std::cout << "RAM: "
              << config.ramSize
              << " bytes at 0x"
              << std::hex
              << std::setw(4)
              << std::setfill('0')
              << config.ramBase
              << std::dec
              << '\n';

    if (config.installROM) {
        std::cout << "ROM: "
                  << config.romPath
                  << " at 0x"
                  << std::hex
                  << config.romBase
                  << std::dec
                  << '\n';
    }

    if (!imagePath.empty()) {
        std::cout << "Boot image: "
                  << imagePath << '\n';
    }

    std::cout << "UART: ports 0x"
              << std::hex << static_cast<unsigned>(config.uartBasePort)
              << "-0x" << static_cast<unsigned>(config.uartBasePort + 1U)
              << std::dec << '\n';

    std::cout << "Serial bridge: 127.0.0.1:8765\n\n";
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        const Options options = parseArguments(argc, argv);

        if (!options.altairDiskPath.empty() &&
            (!options.burconDiskPath.empty() || !options.imagePath.empty() || options.basicMode)) {
            throw std::invalid_argument(
                "--altair-cpm cannot be combined with --burcon, --basic, or --bootwith");
        }
        if (!options.altairDisk1Path.empty() && options.altairDiskPath.empty()) {
            throw std::invalid_argument("--altair-disk1 requires --altair-cpm");
        }

        if (!options.burconDiskPath.empty() &&
            (!options.imagePath.empty() || options.basicMode)) {
            throw std::invalid_argument(
                "--burcon cannot be combined with --basic or --bootwith");
        }

        const bool altairDiskMode = !options.altairDiskPath.empty();
        const bool burconMode = !options.burconDiskPath.empty();
        const std::string& diskPath = altairDiskMode
            ? options.altairDiskPath : options.burconDiskPath;
        std::vector<std::uint8_t> image;
        if (burconMode) {
            image = loadImage("burcon/dbl.bin");
            if (image.size() != 0x100) {
                throw std::runtime_error(
                    "Burcon bootstrap must be exactly 256 bytes");
            }
        } else if (altairDiskMode) {
            const auto validateDiskImage = [](const std::string& path) {
                if (std::filesystem::file_size(path) < altair::s100::AltairDiskCard::ImageSize) {
                    throw std::runtime_error("Altair disk image is smaller than the 77x32x137-byte geometry: " + path);
                }
            };
            validateDiskImage(diskPath);
            if (!options.altairDisk1Path.empty()) {
                validateDiskImage(options.altairDisk1Path);
            }
        } else if (!options.imagePath.empty()) {
            image = loadImage(options.imagePath);
        }

        const bool altairBasic = options.basicMode;
        const bool basic40 = altairBasic &&
            std::search(image.begin(), image.end(),
                "4K BASIC 4.0", "4K BASIC 4.0" + 12) != image.end();
        altair::MachineConfig config;

        if (burconMode || altairDiskMode) {
            config.ramBase = 0x0000;
            config.ramSize = 0x10000;
            config.mits88SIO = false;
            config.uartBasePort = 0x10;
            if (burconMode) {
                config.installBurconDisk = true;
                config.burconDiskPath = diskPath.c_str();
            } else {
                config.installAltairDisk = true;
                config.altairDiskPath = diskPath.c_str();
                config.altairDisk1Path = options.altairDisk1Path.empty()
                    ? nullptr : options.altairDisk1Path.c_str();
            }
        } else if (altairBasic) {
            config.ramBase = 0x0000;
            config.ramSize = image.size() > 0x1000 && !basic40 ? 0x2000 : 0x1000;
            config.mits88SIO = !basic40;
            config.uartBasePort = image.size() > 0x1000 || basic40 ? 0x10 : 0x00;
        } else {
            config.ramBase = 0x3000;
            config.ramSize = 0xD000;
            config.installROM = true;
            config.romSlot = 2;
            config.romBase = 0x0000;
            config.romSize = 0x1000;
            config.romPath = "build/basic.rom";
        }

        config.installUART = true;
        config.frontPanel = true;
        altair::Machine machine(config);
        machine.powerOn();

        machine.bus().setSenseSwitches(
            (burconMode || altairDiskMode) ? 0x00 : altairBasic
                ? (basic40 ? 0x08 : image.size() > 0x1000 ? 0x38 : 0x00)
                : 0xFF);

        const std::uint16_t loadAddress = burconMode ? 0xFF00 : 0x0000;
        for (std::size_t i = 0; i < image.size(); ++i) {
            machine.bus().writeMemory(
                static_cast<std::uint16_t>(loadAddress + i), image[i]);
        }

        if (altairDiskMode) {
            for (std::size_t i = 0; i < altair::AltairBootRom.size(); ++i) {
                machine.bus().writeMemory(
                    static_cast<std::uint16_t>(0xFF00 + i), altair::AltairBootRom[i]);
            }
        }

        printConfiguration(config,
            altairDiskMode ? "Altair 88-DISK ROM CP/M" : burconMode ? "Burcon CP/M bootstrap" :
                altairBasic ? "Altair BASIC" : "Legacy firmware",
            (burconMode || altairDiskMode) ? diskPath : options.imagePath);

        if (!machine.uartCard()) {
            throw std::runtime_error(
                "UART card is not installed");
        }

        std::atomic<bool> stopBridge{false};
        std::atomic<bool> stopCPU{false};

        std::thread bridgeThread;
        std::thread cpuThread;

        try {
            bridgeThread = std::thread(
                [&machine, &stopBridge]() {
                    try {
                        terminal::SerialBridge bridge(
                            *machine.uartCard());

                        bridge.run(stopBridge);

                    } catch (const std::exception& e) {
                        std::cerr
                            << "Serial bridge error: "
                            << e.what() << '\n';

                        stopBridge.store(true);
                    }
                });

            cpuThread = std::thread(
                [&machine, &stopCPU, burconMode, altairDiskMode]() {
                    try {
                        machine.cpu().start((burconMode || altairDiskMode) ? 0xFF00 : 0x0000);

                        while (!stopCPU.load()) {
                            machine.cpu().step();
                            std::this_thread::yield();
                        }

                    } catch (const std::exception& e) {
                        std::cerr
                            << "CPU error: "
                            << e.what() << '\n';

                        stopCPU.store(true);
                    }
                });

            std::cout
                << (altairDiskMode ? "Altair 88-DISK ROM CP/M profile"
                    : burconMode ? "Burcon CP/M bootstrap profile"
                    : altairBasic ? "Altair BASIC profile"
                    : "Legacy firmware profile")
                << " active.\n";

            std::cout
                << "Connect terminal to 127.0.0.1:8765\n";

            std::cout
                << "Type 'q' in the front panel to quit.\n\n";

            machine.frontPanel().powerOn();

            altair::CLIFrontPanel panel(machine.bus());
            panel.run();

        } catch (...) {
            stopCPU.store(true);
            stopBridge.store(true);

            if (cpuThread.joinable()) {
                cpuThread.join();
            }

            if (bridgeThread.joinable()) {
                bridgeThread.join();
            }

            throw;
        }

        stopCPU.store(true);
        stopBridge.store(true);

        if (cpuThread.joinable()) {
            cpuThread.join();
        }

        if (bridgeThread.joinable()) {
            bridgeThread.join();
        }

        machine.powerOff();

        std::cout << "Goodbye.\n";

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Fatal error: "
                  << e.what() << '\n';

        return 1;
    }
}




// #include "machine/machine.hpp"
// #include "machine/frontpanel/cli_panel.hpp"
// #include "terminal/serial_bridge.hpp"
// 
// #include <atomic>
// #include <fstream>
// #include <iomanip>
// #include <iostream>
// #include <iterator>
// #include <stdexcept>
// #include <string>
// #include <thread>
// #include <vector>
// 
// namespace {
// 
// void printUsage(const char* executable) {
//   std::cout << "Usage: " << executable << " [--basic] [--bootwith <BASIC-image>.bin]\n";
// }
// 
// }
// 
// int main(int argc, char* argv[]) {
//   try {
//     std::string bootstrapPath;
//     for (int i = 1; i < argc; ++i) {
//       const std::string argument = argv[i];
//       if (argument == "--help" || argument == "-h") {
//         printUsage(argv[0]);
//         return 0;
//       }
//       if (argument == "--bootwith" && i + 1 < argc) {
//         bootstrapPath = argv[++i];
//         continue;
//       }
//       printUsage(argv[0]);
//       throw std::invalid_argument("unknown or incomplete argument: " + argument);
//     }
//     std::string imagePath;
//     if (!bootstrapPath.empty()) {
//       imagePath = bootstrapPath;
//     }
//     std::vector<char> image;
//     if (!imagePath.empty()) {
//       std::ifstream input(imagePath, std::ios::binary);
//       if (!input) {
//         throw std::runtime_error("cannot open BASIC image: " + imagePath);
//       }
//       image.assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
//       if (image.empty() || image.size() > 0xC000) {
//         throw std::runtime_error("BASIC image must contain 1..49152 bytes");
//       }
//     }
//     const bool altairBasic = !image.empty();
//     altair::MachineConfig config;
//     if (altairBasic) {
//       config.ramBase = 0x0000;
//       config.ramSize = image.size() > 0x1000 ? 0x2000 : 0x1000;
//       config.mits88SIO = true;
//       config.uartBasePort = image.size() > 0x1000 ? 0x10 : 0x00;
//     } else {
//       // Сохранённый профиль домашней машины.
//       config.ramBase = 0x3000;
//       // config.ramSize = 0xD000;
//       config.ramSize = 0x10000;
// 
//       config.installROM = true;
//       config.romSlot = 2;
//       config.romBase = 0x0000;
//       config.romSize = 0x1000;
//       config.romPath = "build/basic.rom";
//     }
//     config.installUART = true;
//     config.frontPanel = true;
//     altair::Machine machine(config);
//     machine.bus().setSenseSwitches(
//         altairBasic ? (image.size() > 0x1000 ? 0x38 : 0x00) : 0xFF);
//     for (std::size_t i = 0; i < image.size(); ++i) {
//       machine.bus().writeMemory(static_cast<std::uint16_t>(i),
//                                 static_cast<std::uint8_t>(image[i]));
//     }
//     machine.powerOn();
// 
// 
//     std::cout << "Altair 8800 prototype initialized\n";
//     std::cout << "S-100 Bus: " << machine.bus().slotCount() << " slots\n";
//     std::cout << "RAM: " << config.ramSize << " bytes at 0x"
//     << std::hex << std::setw(4) << std::setfill('0')
//     << config.ramBase << std::dec << "\n";
//     if (config.installROM) {
//       std::cout << "Firmware: " << config.romPath << " at 0x"
//       << std::hex << std::setw(4) << std::setfill('0')
//       << config.romBase << std::dec << "\n";
//     }
//     std::cout << "UART: ports " << (config.mits88SIO ? "0x00-0x01" : "0x50-0x51")
//               << ", listening on 127.0.0.1:8765\n";
//     std::cout << "\n";
// 
//     std::atomic<bool> stopBridge(false);
//     auto bridgeThread = std::thread([&machine, &stopBridge]() {
//       try {
//         terminal::SerialBridge bridge(*machine.uartCard());
//         bridge.run(stopBridge);
//       } catch (const std::exception& e) {
//         std::cerr << "Serial bridge error: " << e.what() << '\n';
//       }
//     });
// 
//     std::atomic<bool> stopCPU(false);
//     auto cpuThread = std::thread([&machine, &stopCPU]() {
//       machine.cpu().start(0x0000);
//       while (!stopCPU.load()) {
//         machine.cpu().step();
//         std::this_thread::yield();
//       }
// 
//     });
//     std::cout << (altairBasic ? "Altair BASIC profile" : "Legacy firmware profile")
//               << " active. Connect teletyper to 127.0.0.1:8765\n";
//     std::cout << "Type 'q' in the front panel to quit.\n\n";
// 
//     machine.frontPanel().powerOn();
//     altair::CLIFrontPanel panel(machine.bus());
//     panel.run();
// 
//     stopCPU.store(true);
//     stopBridge.store(true);
//     cpuThread.join();
//     bridgeThread.join();
//     machine.powerOff();
// 
//     std::cout << "Goodbye.\n";
//     return 0;
//   } catch (const std::exception& e) {
//     std::cerr << "Fatal error: " << e.what() << '\n';
//     return 1;
//   }
// }
