// machine.hpp
#pragma once

#include "s100/s100_bus.hpp"
#include "cpu.hpp"
#include "system_clock.hpp"
#include "power_suply.hpp"
#include "frontpanel.hpp"

#include <cstddef>
#include <memory>

namespace altair {

class Machine {
public:
  Machine(std::unique_ptr<s100::S100Bus> bus,
          std::unique_ptr<CPU> cpu,
          std::unique_ptr<SystemClock> clock,
          std::unique_ptr<PowerSupply> power,
          std::unique_ptr<FrontPanel> panel);

  Machine(const Machine&) = delete;
  Machine& operator=(const Machine&) = delete;
  Machine(Machine&&) noexcept = default;            // теперь безопасно
  Machine& operator=(Machine&&) noexcept = default;

  void powerOn() noexcept;
  void powerOff() noexcept;
  [[nodiscard]] bool isPowered() const noexcept;
  void reset() noexcept;
  void start(std::uint16_t address);
  unsigned long step();
  void run(std::size_t cycles);

  [[nodiscard]] s100::S100Bus& bus() noexcept { return *bus_; }
  [[nodiscard]] const s100::S100Bus& bus() const noexcept { return *bus_; }

  [[nodiscard]] CPU& cpu() noexcept { return *cpu_; }
  [[nodiscard]] const CPU& cpu() const noexcept { return *cpu_; }

  [[nodiscard]] SystemClock& clock() noexcept { return *clock_; }
  [[nodiscard]] const SystemClock& clock() const noexcept { return *clock_; }

  [[nodiscard]] PowerSupply& powerSupply() noexcept { return *power_; }
  [[nodiscard]] const PowerSupply& powerSupply() const noexcept { return *power_; }

  [[nodiscard]] FrontPanel& frontPanel() noexcept { return *panel_; }
  [[nodiscard]] const FrontPanel& frontPanel() const noexcept { return *panel_; }

private:
  std::unique_ptr<s100::S100Bus> bus_;
  std::unique_ptr<CPU> cpu_;
  std::unique_ptr<SystemClock> clock_;
  std::unique_ptr<PowerSupply> power_;
  std::unique_ptr<FrontPanel> panel_;
};

} // namespace altair





























// // machine.hpp
// #pragma once
// 
// #include "s100/s100_bus.hpp"
// #include "cpu.hpp"
// #include "system_clock.hpp"
// #include "power_suply.hpp"
// #include "frontpanel.hpp"
// 
// #include <cstddef>
// 
// namespace altair {
// 
// class Machine {
// public:
//   Machine(s100::S100Bus bus,
//           CPU cpu,
//           SystemClock clock,
//           PowerSupply power,
//           FrontPanel panel);
// 
//   Machine(const Machine&) = delete;
//   Machine& operator=(const Machine&) = delete;
//   Machine(Machine&&) = default;
//   Machine& operator=(Machine&&) = default;
// 
//   // Жизненный цикл
//   void powerOn() noexcept;
//   void powerOff() noexcept;
//   [[nodiscard]] bool isPowered() const noexcept;
//   void reset() noexcept;
// 
//   // Тик (или вынести в Scheduler — см. ниже)
//   void run(std::size_t cycles);
// 
//   // Доступ к подсистемам (фасад)
//   [[nodiscard]] s100::S100Bus& bus() noexcept;
//   [[nodiscard]] const s100::S100Bus& bus() const noexcept;
// 
//   [[nodiscard]] CPU& cpu() noexcept;
//   [[nodiscard]] const CPU& cpu() const noexcept;
// 
//   [[nodiscard]] SystemClock& clock() noexcept;
//   [[nodiscard]] const SystemClock& clock() const noexcept;
// 
//   [[nodiscard]] PowerSupply& powerSupply() noexcept;
//   [[nodiscard]] const PowerSupply& powerSupply() const noexcept;
// 
//   [[nodiscard]] FrontPanel& frontPanel() noexcept;
//   [[nodiscard]] const FrontPanel& frontPanel() const noexcept;
// 
// private:
//   s100::S100Bus bus_;
//   CPU cpu_;
//   SystemClock clock_;
//   PowerSupply power_;
//   FrontPanel panel_;
// };
// 
// } // namespace altair

























// #pragma once
// 
// #include "cards/s100_uart_card.hpp"
// #include "s100/s100_bus.hpp"
// 
// #include "cpu.hpp"
// #include "system_clock.hpp"
// #include "power_suply.hpp"
// #include "frontpanel.hpp"
// #include "machine_config.hpp"
// 
// #include "burcon_dcd.hpp"
// #include "altair_disk_card.hpp"
// 
// 
// #include <cstddef>
// #include <cstdint>
// 
// namespace altair {
// 
// class Machine {
// public:
//     explicit Machine(
//         const MachineConfig& config = {}
//     );
// 
//     // Power management
//     void powerOn() noexcept;
//     void powerOff() noexcept;
// 
//     [[nodiscard]]
//     bool isPowered() const noexcept;
// 
//     // Machine lifecycle
//     void reset() noexcept;
// 
//     // Execution
//     void run(std::size_t cycles);
// 
//     // System components
//     [[nodiscard]]
//     SystemClock& clock() noexcept;
// 
//     [[nodiscard]]
//     PowerSupply& powerSupply() noexcept;
// 
//     [[nodiscard]]
//     FrontPanel& frontPanel() noexcept;
// 
//     // CPU
//     [[nodiscard]]
//     CPU& cpu() noexcept;
// 
//     [[nodiscard]]
//     const CPU& cpu() const noexcept;
// 
//     // S-100 infrastructure
//     [[nodiscard]]
//     s100::S100Bus& bus() noexcept;
// 
//     [[nodiscard]]
//     const s100::S100Bus& bus() const noexcept;
// 
//     // UART card access
//     [[nodiscard]]
//     s100::UARTCard* uartCard() noexcept;
// 
// private:
//     // Configuration
//     MachineConfig config_;
// 
//     // S-100 infrastructure (must be before CPU)
//     s100::S100Bus bus_;
//     s100::UARTCard* uartCard_{nullptr};
// 
//     // CPU (depends on bus_)
//     CPU cpu_;
// 
//     // System components
//     SystemClock clock_;
//     PowerSupply powerSupply_;
//     FrontPanel frontPanel_;
// 
//     bool initialized_{false};
// };
// 
// } // namespace altair
