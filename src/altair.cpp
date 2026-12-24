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
