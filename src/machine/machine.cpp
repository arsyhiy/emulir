#include "machine.hpp"

#include "power/power_suply.hpp"

#include "clock/system_clock.hpp"

#include "frontpanel/frontpanel.hpp"

#include "machine_config.hpp"

#include "cards/s100_ram_card.hpp"
#include "cards/s100_uart_card.hpp"
#include "cards/s100_rom_card.hpp"
#include "cards/burcon_dcd.hpp"
#include "cards/altair_disk_card.hpp"

#include <memory>
#include <stdexcept>

namespace altair {

Machine::Machine(const MachineConfig& config)
    : config_(config),
      bus_(config.slotCount),
      uartCard_(nullptr),
      cpu_(bus_),
      clock_(config.clockFrequency),
      powerSupply_(),
      frontPanel_(bus_, powerSupply_),
      initialized_(false)
{
    // Install RAM card
    auto ramCard = std::make_unique<s100::RAMCard>(
        config.ramBase,
        config.ramSize
    );
    (void)bus_.installCard(config.ramSlot, std::move(ramCard));

    // Install firmware ROM if requested.
    if (config.installROM) {
        if (config.romSize == 0 || config.romPath == nullptr) {
            throw std::invalid_argument("ROM configuration is incomplete");
        }

        auto romCard = std::make_unique<s100::ROMCard>(
            config.romBase,
            config.romSize
        );
        if (!romCard->loadFromFile(config.romPath)) {
            throw std::runtime_error("cannot load firmware ROM");
        }
        (void)bus_.installCard(config.romSlot, std::move(romCard));
    }

    // Install UART card if requested
    if (config.installUART) {
        auto uartCard = std::make_unique<s100::UARTCard>(
            config.mits88SIO, config.uartBasePort);
        uartCard_ = uartCard.get();
        (void)bus_.installCard(config.uartSlot, std::move(uartCard));
    }

    if (config.installBurconDisk) {
        if (config.burconDiskPath == nullptr) {
            throw std::invalid_argument("Burcon disk image path is missing");
        }
        auto diskCard = std::make_unique<s100::BurconDCDCard>(config.burconDiskPath);
        if (!bus_.installCard(config.burconDiskSlot, std::move(diskCard))) {
            throw std::invalid_argument("cannot install Burcon disk card in configured slot");
        }
    }
    if (config.installAltairDisk) {
        if (config.altairDiskPath == nullptr) {
            throw std::invalid_argument("Altair disk image path is missing");
        }
        auto diskCard = std::make_unique<s100::AltairDiskCard>(
            config.altairDiskPath,
            config.altairDisk1Path != nullptr ? config.altairDisk1Path : "");
        if (!bus_.installCard(config.altairDiskSlot, std::move(diskCard))) {
            throw std::invalid_argument("cannot install Altair disk card in configured slot");
        }
    }
}

void Machine::powerOn() noexcept
{
    if (!initialized_) {
        powerSupply_.powerOn();
        clock_.start();
        bus_.reset();
        cpu_.reset();
        initialized_ = true;
    }
}

void Machine::powerOff() noexcept
{
    clock_.stop();
    powerSupply_.powerOff();
    initialized_ = false;
}

bool Machine::isPowered() const noexcept
{
    return powerSupply_.isPowered();
}

void Machine::reset() noexcept
{
    clock_.reset();
    bus_.reset();
    cpu_.reset();
    frontPanel_.reset();
}

void Machine::run(std::size_t cycles)
{
    if (!isPowered()) {
        return;
    }

    for (std::size_t i = 0; i < cycles && !cpu_.halted(); ++i) {
        cpu_.step();
        clock_.advance(1);
    }
}

SystemClock& Machine::clock() noexcept
{
    return clock_;
}

PowerSupply& Machine::powerSupply() noexcept
{
    return powerSupply_;
}

FrontPanel& Machine::frontPanel() noexcept
{
    return frontPanel_;
}

CPU& Machine::cpu() noexcept
{
    return cpu_;
}

const CPU& Machine::cpu() const noexcept
{
    return cpu_;
}

s100::S100Bus& Machine::bus() noexcept
{
    return bus_;
}

const s100::S100Bus& Machine::bus() const noexcept
{
    return bus_;
}

s100::UARTCard* Machine::uartCard() noexcept
{
    return uartCard_;
}

} // namespace altair
