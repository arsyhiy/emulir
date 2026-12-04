#include "hardware/storage/disk.hpp"
#include <fstream>
#include <iterator>

namespace homecomputer {

bool Disk::create(const std::filesystem::path& path, std::size_t size)
{
    path_ = path;
    image_.assign(size, 0xE5);
    return flush();
}

bool Disk::open(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    path_ = path;
    image_.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    return true;
}

bool Disk::flush()
{
    std::ofstream file(path_, std::ios::binary);
    if (!file) return false;
    file.write(reinterpret_cast<const char*>(image_.data()),
                static_cast<std::streamsize>(image_.size()));
    return static_cast<bool>(file);
}

std::uint8_t Disk::read(std::size_t offset) const
{
    return offset < image_.size() ? image_[offset] : 0xFF;
}

void Disk::write(std::size_t offset, std::uint8_t value)
{
    if (offset < image_.size()) image_[offset] = value;
}

} // namespace homecomputer
