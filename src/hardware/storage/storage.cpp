#include "hardware/storage/storage.hpp"

namespace homecomputer {
void Storage::command(std::uint8_t) {}
std::uint8_t Storage::status() const noexcept { return 0x00; }
void Storage::update() {}
} // namespace homecomputer
