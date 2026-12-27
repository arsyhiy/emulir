#include "machinebuilder/machine_builder.hpp"

#include "cards/altair_disk_card.hpp"
#include "cards/s100_ram_card.hpp"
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
