#pragma once

#include "altair/altair.hpp"
#include "profile/machine_config.hpp"

#include <memory>

namespace altair {

// Проверяет инварианты MachineConfig, бросает std::invalid_argument.
void validateMachineConfig(const MachineConfig &config);

// Собирает полностью готовую Machine из конфига.
// Бросает std::invalid_argument / std::runtime_error при ошибках.
std::unique_ptr<Machine> buildMachine(const MachineConfig &config);

} // namespace altair
