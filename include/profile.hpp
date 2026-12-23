#pragma once

#include "cli_options.hpp"
#include "machine_config.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace altair {

class Machine;

enum class ProfileKind {
  BurconCpm,
  AltairCpm,
  Basic4k,
  Basic8k,
  LegacyFirmware,
};

struct Profile {
  ProfileKind kind = ProfileKind::LegacyFirmware;
  MachineConfig config;

  std::vector<std::uint8_t> image;   // пишется в память по loadAddress
  std::uint16_t loadAddress = 0x0000;
  std::uint16_t startAddress = 0x0000;
  std::uint8_t senseSwitches = 0xFF;

  std::string label;              // для printConfiguration
  std::string displayImagePath;   // для printConfiguration

  [[nodiscard]] bool isDiskMode() const noexcept {
    return kind == ProfileKind::BurconCpm || kind == ProfileKind::AltairCpm;
  }

  [[nodiscard]] bool isBasicMode() const noexcept {
    return kind == ProfileKind::Basic4k || kind == ProfileKind::Basic8k;
  }
};

// Валидирует Options, выбирает режим, собирает MachineConfig и план загрузки.
// Бросает std::invalid_argument (плохие флаги/пути) и std::runtime_error
// (не удалось загрузить/проверить образ).
Profile makeProfile(const Options& options);

// Применяет Profile к уже собранной Machine: sense switches, образ,
// bootstrap карты. Вызывать после buildMachine(), до cpu.start().
void applyProfile(Machine& machine, const Profile& profile);

} // namespace altair
