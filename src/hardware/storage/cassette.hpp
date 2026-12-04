#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

namespace homecomputer {

class Cassette {
public:
    bool load(const std::filesystem::path& path);
    bool save(const std::filesystem::path& path) const;
    [[nodiscard]] const std::vector<std::uint8_t>& data() const noexcept;

private:
    std::vector<std::uint8_t> data_;
};

} // namespace homecomputer
