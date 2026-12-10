#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace homecomputer {

class RAM {
public:
    explicit RAM(std::size_t size = 51 * 1024);

    void clear(std::uint8_t value = 0x00);
    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] std::uint8_t read(std::size_t offset) const;
    void write(std::size_t offset, std::uint8_t value);

private:
    std::vector<std::uint8_t> data_;
};

} // namespace homecomputer
