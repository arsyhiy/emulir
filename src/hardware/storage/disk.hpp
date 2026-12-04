#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace homecomputer {

class Disk {
public:
    bool create(const std::filesystem::path& path, std::size_t size);
    bool open(const std::filesystem::path& path);
    bool flush();
    [[nodiscard]] std::uint8_t read(std::size_t offset) const;
    void write(std::size_t offset, std::uint8_t value);

private:
    std::filesystem::path path_;
    std::vector<std::uint8_t> image_;
};

} // namespace homecomputer
