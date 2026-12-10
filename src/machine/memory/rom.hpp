#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace homecomputer {

class ROM {
public:
    static constexpr std::uint16_t Start = 0x0000;
    static constexpr std::size_t Size = 12 * 1024;

    bool load(const std::filesystem::path& path);
    [[nodiscard]] std::uint8_t read(std::size_t offset) const;

private:
    std::vector<std::uint8_t> data_;
};

} // namespace homecomputer
