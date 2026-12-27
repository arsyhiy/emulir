// machine.hpp
#pragma once

#include "cpu/cpu.hpp"
#include "frontpanel/frontpanel.hpp"
#include "powersuply/power_suply.hpp"
#include "s100/s100_bus.hpp"
#include "systemclock/system_clock.hpp"

#include <cstddef>
#include <memory>

namespace altair {

class Machine {
public:
  Machine(std::unique_ptr<s100::S100Bus> bus, std::unique_ptr<CPU> cpu,
          std::unique_ptr<SystemClock> clock,
          std::unique_ptr<PowerSupply> power,
          std::unique_ptr<FrontPanel> panel);

  Machine(const Machine &) = delete;
  Machine &operator=(const Machine &) = delete;
  Machine(Machine &&) noexcept = default; // теперь безопасно
  Machine &operator=(Machine &&) noexcept = default;

  void powerOn() noexcept;
  void powerOff() noexcept;
  [[nodiscard]] bool isPowered() const noexcept;
  void reset() noexcept;
  void start(std::uint16_t address);
  unsigned long step();
  void run(std::size_t cycles);

  [[nodiscard]] s100::S100Bus &bus() noexcept { return *bus_; }
  [[nodiscard]] const s100::S100Bus &bus() const noexcept { return *bus_; }

  [[nodiscard]] CPU &cpu() noexcept { return *cpu_; }
  [[nodiscard]] const CPU &cpu() const noexcept { return *cpu_; }

  [[nodiscard]] SystemClock &clock() noexcept { return *clock_; }
  [[nodiscard]] const SystemClock &clock() const noexcept { return *clock_; }

  [[nodiscard]] PowerSupply &powerSupply() noexcept { return *power_; }
  [[nodiscard]] const PowerSupply &powerSupply() const noexcept {
    return *power_;
  }

  [[nodiscard]] FrontPanel &frontPanel() noexcept { return *panel_; }
  [[nodiscard]] const FrontPanel &frontPanel() const noexcept {
    return *panel_;
  }

private:
  std::unique_ptr<s100::S100Bus> bus_;
  std::unique_ptr<CPU> cpu_;
  std::unique_ptr<SystemClock> clock_;
  std::unique_ptr<PowerSupply> power_;
  std::unique_ptr<FrontPanel> panel_;
};

} // namespace altair
