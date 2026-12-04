#include "hardware/storage/cassette.hpp"
#include <fstream>
#include <iterator>

namespace homecomputer {

bool Cassette::load(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    data_.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    return true;
}

bool Cassette::save(const std::filesystem::path& path) const
{
    std::ofstream file(path, std::ios::binary);
    if (!file) return false;
    file.write(reinterpret_cast<const char*>(data_.data()),
                static_cast<std::streamsize>(data_.size()));
    return static_cast<bool>(file);
}

const std::vector<std::uint8_t>& Cassette::data() const noexcept { return data_; }

} // namespace homecomputer
