#include "machine_builder.hpp"

#include "altair_disk_card.hpp"
#include "cards/s100_ram_card.hpp"
#include "cards/s100_rom_card.hpp"
#include "cards/s100_uart_card.hpp"
#include "s100/s100_bus.hpp"

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace altair {
namespace {

std::string requirePath(const std::string &path, const char *what) {
  if (path.empty()) {
    throw std::invalid_argument(std::string(what) + " is missing");
  }
  return path;
}

void installOrThrow(s100::S100Bus &bus, std::size_t slot,
                    std::unique_ptr<s100::S100Card> card, const char *name) {
  if (!card) {
    throw std::logic_error(std::string("null card for ") + name);
  }
  if (!bus.installCard(slot, std::move(card))) {
    throw std::runtime_error(std::string("cannot install ") + name);
  }
}

} // namespace

void validateMachineConfig(const MachineConfig &config) {
  if (config.slotCount == 0) {
    throw std::invalid_argument("slotCount must be greater than zero");
  }

  const auto validateSlot = [&config](std::size_t slot, const char *name) {
    if (slot >= config.slotCount) {
      throw std::invalid_argument(std::string(name) + " is outside slotCount");
    }
  };

  validateSlot(config.ramSlot, "RAM slot");

  if (config.ramSize == 0) {
    throw std::invalid_argument("RAM size must be greater than zero");
  }

  if (static_cast<std::uint32_t>(config.ramBase) + config.ramSize >
      0x10000ULL) {
    throw std::invalid_argument("RAM range exceeds 64 KiB address space");
  }

  if (config.installROM) {
    validateSlot(config.romSlot, "ROM slot");

    if (config.romSize == 0) {
      throw std::invalid_argument("ROM size must be greater than zero");
    }

    if (static_cast<std::uint32_t>(config.romBase) + config.romSize >
        0x10000ULL) {
      throw std::invalid_argument("ROM range exceeds 64 KiB address space");
    }

    requirePath(config.romPath, "ROM path");
  }

  if (config.installUART) {
    validateSlot(config.uartSlot, "UART slot");

    if (config.uartBasePort == 0xFF) {
      throw std::invalid_argument(
          "UART base port leaves no room for data port");
    }
  }

  if (config.installDisk) {
    validateSlot(config.diskSlot, "Disk slot");
    requirePath(config.diskPath, "Disk image path");
  }
}

std::unique_ptr<Machine> buildMachine(const MachineConfig &config) {
  validateMachineConfig(config);

  auto bus = std::make_unique<s100::S100Bus>(config.slotCount);

  // RAM — обязательна.
  installOrThrow(
      *bus, config.ramSlot,
      std::make_unique<s100::RAMCard>(config.ramBase, config.ramSize),
      "RAM card");

  if (config.installROM) {
    auto rom = std::make_unique<s100::ROMCard>(config.romBase, config.romSize);

    if (!rom->loadFromFile(config.romPath.c_str())) {
      throw std::runtime_error("cannot load firmware ROM");
    }

    installOrThrow(*bus, config.romSlot, std::move(rom), "ROM card");
  }

  if (config.installUART) {
    installOrThrow(
        *bus, config.uartSlot,
        std::make_unique<s100::UARTCard>(config.mits88SIO, config.uartBasePort),
        "UART card");
  }

  if (config.installDisk) {
    installOrThrow(
        *bus, config.diskSlot,
        std::make_unique<s100::DiskCard>(config.diskPath, config.disk1Path),
        "Disk card");
  }

  auto cpu = std::make_unique<CPU>(*bus);
  auto clock = std::make_unique<SystemClock>(config.clockFrequency);
  auto power = std::make_unique<PowerSupply>();
  auto panel = std::make_unique<FrontPanel>(*bus, *power);

  return std::make_unique<Machine>(std::move(bus), std::move(cpu),
                                   std::move(clock), std::move(power),
                                   std::move(panel));
}

} // namespace altair

// // machine_builder.cpp
// #include "machine_builder.hpp"
//
// #include "s100/s100_bus.hpp"
// #include "cards/s100_ram_card.hpp"
// #include "cards/s100_rom_card.hpp"
// #include "cards/s100_uart_card.hpp"
// #include "burcon_dcd.hpp"
// #include "altair_disk_card.hpp"
//
// #include <memory>
// #include <stdexcept>
// #include <string>
// #include <utility>
//
// namespace altair {
// namespace {
//
// std::string requirePath(const std::string& path, const char* what) {
//   if (path.empty()) {
//     throw std::invalid_argument(std::string(what) + " is missing");
//   }
//   return path;
// }
//
// void installOrThrow(s100::S100Bus& bus,
//                     std::size_t slot,
//                     std::unique_ptr<s100::S100Card> card,
//                     const char* name) {
//   if (!card) {
//     throw std::logic_error(std::string("null card for ") + name);
//   }
//   if (!bus.installCard(slot, std::move(card))) {
//     throw std::runtime_error(std::string("cannot install ") + name);
//   }
// }
//
// } // namespace
//
// void validateMachineConfig(const MachineConfig& config) {
//   if (config.slotCount == 0) {
//     throw std::invalid_argument("slotCount must be greater than zero");
//   }
//   const auto validateSlot = [&config](std::size_t slot, const char* name)
//   {
//     if (slot >= config.slotCount) {
//       throw std::invalid_argument(std::string(name) + " is outside
//       slotCount");
//     }
//   };
//   validateSlot(config.ramSlot, "RAM slot");
//   if (config.ramSize == 0) {
//     throw std::invalid_argument("RAM size must be greater than zero");
//   }
//   if (static_cast<std::uint32_t>(config.ramBase) + config.ramSize >
//   0x10000ULL) {
//     throw std::invalid_argument("RAM range exceeds 64 KiB address
//     space");
//   }
//   if (config.installROM) {
//     validateSlot(config.romSlot, "ROM slot");
//     if (config.romSize == 0) {
//       throw std::invalid_argument("ROM size must be greater than zero");
//     }
//     if (static_cast<std::uint32_t>(config.romBase) + config.romSize >
//     0x10000ULL) {
//       throw std::invalid_argument("ROM range exceeds 64 KiB address
//       space");
//     }
//     requirePath(config.romPath, "ROM path");
//   }
//   if (config.installUART) {
//     validateSlot(config.uartSlot, "UART slot");
//     if (config.uartBasePort == 0xFF) {
//       throw std::invalid_argument("UART base port leaves no room for data
//       port");
//     }
//   }
//
// if (config.installDisk) {
//     installOrThrow(
//         *bus,
//         config.diskSlot,
//         std::make_unique<s100::DiskCard>(
//             config.diskPath,
//             config.disk1Path),
//         "Disk card");
// }
//   // if (config.installBurconDisk) {
//   //   validateSlot(config.burconDiskSlot, "Burcon disk slot");
//   //   requirePath(config.burconDiskPath, "Burcon disk image path");
//   // }
//   // if (config.installAltairDisk) {
//   //   validateSlot(config.altairDiskSlot, "Altair disk slot");
//   //   requirePath(config.altairDiskPath, "Altair disk image path");
//   // }
//   // if (config.installBurconDisk && config.installAltairDisk) {
//   //   throw std::invalid_argument("Burcon and Altair disk cards cannot
//   be installed together");
//   // }
//   // if (config.installROM && config.ramBase <
//   static_cast<std::uint32_t>(config.romBase) + config.romSize &&
//   //     config.romBase < static_cast<std::uint32_t>(config.ramBase) +
//   config.ramSize) {
//   //   throw std::invalid_argument("RAM and ROM address ranges overlap");
//   // }
// }
//
// std::unique_ptr<Machine> buildMachine(const MachineConfig& config) {
//   validateMachineConfig(config);
//
//   auto bus = std::make_unique<s100::S100Bus>(config.slotCount);
//
//   // RAM — обязательна.
//   installOrThrow(*bus, config.ramSlot,
//                  std::make_unique<s100::RAMCard>(config.ramBase,
//                  config.ramSize), "RAM card");
//
//   if (config.installROM) {
//     auto rom = std::make_unique<s100::ROMCard>(config.romBase,
//     config.romSize); if (!rom->loadFromFile(config.romPath.c_str())) {
//       throw std::runtime_error("cannot load firmware ROM");
//     }
//     installOrThrow(*bus, config.romSlot, std::move(rom), "ROM card");
//   }
//
//   if (config.installUART) {
//     installOrThrow(
//         *bus, config.uartSlot,
//         std::make_unique<s100::UARTCard>(config.mits88SIO,
//         config.uartBasePort), "UART card");
//   }
//
//   if (config.installBurconDisk) {
//     installOrThrow(
//         *bus, config.burconDiskSlot,
//         std::make_unique<s100::BurconDCDCard>(config.burconDiskPath),
//         "Burcon disk card");
//   }
//
//   if (config.installAltairDisk) {
//     installOrThrow(
//         *bus, config.altairDiskSlot,
//         std::make_unique<s100::AltairDiskCard>(
//             config.altairDiskPath, config.altairDisk1Path),
//         "Altair disk card");
//   }
//
//   auto cpu   = std::make_unique<CPU>(*bus);
//   auto clock = std::make_unique<SystemClock>(config.clockFrequency);
//   auto power = std::make_unique<PowerSupply>();
//   auto panel = std::make_unique<FrontPanel>(*bus, *power);
//
//   return std::make_unique<Machine>(
//       std::move(bus), std::move(cpu), std::move(clock),
//       std::move(power), std::move(panel));
// }
//
// } // namespace altair
