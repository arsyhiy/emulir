#pragma once

#include <cstdint>

namespace homecomputer {

class Storage {
public:
    virtual ~Storage() = default;
    virtual void command(std::uint8_t command);
    [[nodiscard]] virtual std::uint8_t status() const noexcept;
    virtual void update();
};

} // namespace homecomputer
