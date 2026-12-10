#pragma once

#include "../s100/s100_bus.hpp"

#include <cstdint>

extern "C" {
#include "i8080.h"
}

namespace altair {

class CPU {
public:
    explicit CPU(s100::S100Bus& bus);

    void reset();
    void start(std::uint16_t address);
    unsigned long step();

    [[nodiscard]] bool halted() const noexcept;
    [[nodiscard]] s100::S100Bus& bus() noexcept;

private:
    s100::S100Bus& bus_;
    ::i8080 cpu_{};
};

} // namespace altair
