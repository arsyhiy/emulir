#include "altair.hpp"

#include <stdexcept>
#include <utility>
namespace altair {

Machine::Machine(std::unique_ptr<s100::S100Bus> bus,
                 std::unique_ptr<CPU> cpu,
                 std::unique_ptr<SystemClock> clock,
                 std::unique_ptr<PowerSupply> power,
                 std::unique_ptr<FrontPanel> panel)
    : bus_(std::move(bus)),
      cpu_(std::move(cpu)),
      clock_(std::move(clock)),
      power_(std::move(power)),
      panel_(std::move(panel)) {}

void Machine::powerOn() noexcept {
  if (power_->isPowered()) return;
  power_->powerOn();
  clock_->start();
  bus_->reset();
  cpu_->reset();
}

void Machine::powerOff() noexcept {
  clock_->stop();
  power_->powerOff();
}

bool Machine::isPowered() const noexcept {
  return power_->isPowered();
}

void Machine::reset() noexcept {
  clock_->reset();
  bus_->reset();
  cpu_->reset();
  panel_->reset();
}

void Machine::start(std::uint16_t address) {
  if (!power_->isPowered()) {
    throw std::logic_error("cannot start an unpowered machine");
  }
  cpu_->start(address);
}

unsigned long Machine::step() {
  if (!power_->isPowered() || cpu_->halted()) {
    return 0;
  }
  const auto cycles = cpu_->step();
  clock_->advance(cycles);
  return cycles;
}

void Machine::run(std::size_t cycles) {
  if (!power_->isPowered()) return;
  for (std::size_t i = 0; i < cycles && !cpu_->halted(); ++i) {
    step();
  }
}
} // namespace altair







































// // machine.cpp
// #include "machine.hpp"
// 
// namespace altair {
// 
// Machine::Machine(s100::S100Bus bus,
//                  CPU cpu,
//                  SystemClock clock,
//                  PowerSupply power,
//                  FrontPanel panel)
//     : bus_(std::move(bus)),
//       cpu_(std::move(cpu)),
//       clock_(std::move(clock)),
//       power_(std::move(power)),
//       panel_(std::move(panel)) {}
// 
// void Machine::powerOn() noexcept {
//   if (power_.isPowered()) {
//     return;
//   }
//   power_.powerOn();
//   clock_.start();
//   bus_.reset();
//   cpu_.reset();
// }
// 
// void Machine::powerOff() noexcept {
//   clock_.stop();
//   power_.powerOff();
// }
// 
// bool Machine::isPowered() const noexcept {
//   return power_.isPowered();
// }
// 
// void Machine::reset() noexcept {
//   clock_.reset();
//   bus_.reset();
//   cpu_.reset();
//   panel_.reset();
// }
// 
// void Machine::run(std::size_t cycles) {
//   if (!power_.isPowered()) {
//     return;
//   }
//   for (std::size_t i = 0; i < cycles && !cpu_.halted(); ++i) {
//     cpu_.step();
//     clock_.advance(1);
//   }
// }
// 
// s100::S100Bus& Machine::bus() noexcept { return bus_; }
// const s100::S100Bus& Machine::bus() const noexcept { return bus_; }
// 
// CPU& Machine::cpu() noexcept { return cpu_; }
// const CPU& Machine::cpu() const noexcept { return cpu_; }
// 
// SystemClock& Machine::clock() noexcept { return clock_; }
// const SystemClock& Machine::clock() const noexcept { return clock_; }
// 
// PowerSupply& Machine::powerSupply() noexcept { return power_; }
// const PowerSupply& Machine::powerSupply() const noexcept { return power_; }
// 
// FrontPanel& Machine::frontPanel() noexcept { return panel_; }
// const FrontPanel& Machine::frontPanel() const noexcept { return panel_; }
// 
// } // namespace altair



































// #include "altair.hpp"
// 
// #include "power_suply.hpp"
// 
// #include "system_clock.hpp"
// 
// #include "frontpanel.hpp"
// 
// #include "machine_config.hpp"
// 
// #include "cards/s100_ram_card.hpp"
// #include "cards/s100_uart_card.hpp"
// #include "cards/s100_rom_card.hpp"
// 
// #include "burcon_dcd.hpp"
// #include "altair_disk_card.hpp"
// 
// #include <memory>
// #include <stdexcept>
// 
// namespace altair {
// 
// Machine::Machine(const MachineConfig& config)
//     : config_(config),
//       bus_(config.slotCount),
//       uartCard_(nullptr),
//       cpu_(bus_),
//       clock_(config.clockFrequency),
//       powerSupply_(),
//       frontPanel_(bus_, powerSupply_),
//       initialized_(false)
// {
//     // Install RAM card
//     auto ramCard = std::make_unique<s100::RAMCard>(
//         config.ramBase,
//         config.ramSize
//     );
//     (void)bus_.installCard(config.ramSlot, std::move(ramCard));
// 
//     // Install firmware ROM if requested.
//     if (config.installROM) {
//         if (config.romSize == 0 || config.romPath == nullptr) {
//             throw std::invalid_argument("ROM configuration is incomplete");
//         }
// 
//         auto romCard = std::make_unique<s100::ROMCard>(
//             config.romBase,
//             config.romSize
//         );
//         if (!romCard->loadFromFile(config.romPath)) {
//             throw std::runtime_error("cannot load firmware ROM");
//         }
//         (void)bus_.installCard(config.romSlot, std::move(romCard));
//     }
// 
//     // Install UART card if requested
//     if (config.installUART) {
//         auto uartCard = std::make_unique<s100::UARTCard>(
//             config.mits88SIO, config.uartBasePort);
//         uartCard_ = uartCard.get();
//         (void)bus_.installCard(config.uartSlot, std::move(uartCard));
//     }
// 
//     if (config.installBurconDisk) {
//         if (config.burconDiskPath == nullptr) {
//             throw std::invalid_argument("Burcon disk image path is missing");
//         }
//         auto diskCard = std::make_unique<s100::BurconDCDCard>(config.burconDiskPath);
//         if (!bus_.installCard(config.burconDiskSlot, std::move(diskCard))) {
//             throw std::invalid_argument("cannot install Burcon disk card in configured slot");
//         }
//     }
//     if (config.installAltairDisk) {
//         if (config.altairDiskPath == nullptr) {
//             throw std::invalid_argument("Altair disk image path is missing");
//         }
//         auto diskCard = std::make_unique<s100::AltairDiskCard>(
//             config.altairDiskPath,
//             config.altairDisk1Path != nullptr ? config.altairDisk1Path : "");
//         if (!bus_.installCard(config.altairDiskSlot, std::move(diskCard))) {
//             throw std::invalid_argument("cannot install Altair disk card in configured slot");
//         }
//     }
// }
// 
// void Machine::powerOn() noexcept
// {
//     if (!initialized_) {
//         powerSupply_.powerOn();
//         clock_.start();
//         bus_.reset();
//         cpu_.reset();
//         initialized_ = true;
//     }
// }
// 
// void Machine::powerOff() noexcept
// {
//     clock_.stop();
//     powerSupply_.powerOff();
//     initialized_ = false;
// }
// 
// bool Machine::isPowered() const noexcept
// {
//     return powerSupply_.isPowered();
// }
// 
// void Machine::reset() noexcept
// {
//     clock_.reset();
//     bus_.reset();
//     cpu_.reset();
//     frontPanel_.reset();
// }
// 
// void Machine::run(std::size_t cycles)
// {
//     if (!isPowered()) {
//         return;
//     }
// 
//     for (std::size_t i = 0; i < cycles && !cpu_.halted(); ++i) {
//         cpu_.step();
//         clock_.advance(1);
//     }
// }
// 
// SystemClock& Machine::clock() noexcept
// {
//     return clock_;
// }
// 
// PowerSupply& Machine::powerSupply() noexcept
// {
//     return powerSupply_;
// }
// 
// FrontPanel& Machine::frontPanel() noexcept
// {
//     return frontPanel_;
// }
// 
// CPU& Machine::cpu() noexcept
// {
//     return cpu_;
// }
// 
// const CPU& Machine::cpu() const noexcept
// {
//     return cpu_;
// }
// 
// s100::S100Bus& Machine::bus() noexcept
// {
//     return bus_;
// }
// 
// const s100::S100Bus& Machine::bus() const noexcept
// {
//     return bus_;
// }
// 
// s100::UARTCard* Machine::uartCard() noexcept
// {
//     return uartCard_;
// }
// 
// } // namespace altair
