#include "hardware/memory/rom.hpp"

#include <fstream>
#include <iterator>

namespace homecomputer {

bool ROM::load(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;

    data_.assign(std::istreambuf_iterator<char>(file),
                 std::istreambuf_iterator<char>());
    return data_.size() <= Size;
}

std::uint8_t ROM::read(std::size_t offset) const
{
    return offset < data_.size() ? data_[offset] : 0xFF;
}

} // namespace homecomputer
