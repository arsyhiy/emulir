#include "hardware/memory/ram.hpp"
#include <algorithm>

namespace homecomputer {

RAM::RAM(std::size_t size) : data_(size, 0x00) {}
void RAM::clear(std::uint8_t value) { std::fill(data_.begin(), data_.end(), value); }
std::size_t RAM::size() const noexcept { return data_.size(); }
std::uint8_t RAM::read(std::size_t offset) const { return offset < data_.size() ? data_[offset] : 0xFF; }
void RAM::write(std::size_t offset, std::uint8_t value) { if (offset < data_.size()) data_[offset] = value; }

} // namespace homecomputer
