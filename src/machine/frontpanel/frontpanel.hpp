#pragma once

#include "../s100/s100_bus.hpp"
#include "../power/power_suply.hpp"

#include <cstdint>

namespace altair {

class FrontPanel {
public:
    explicit FrontPanel(
        s100::S100Bus& bus,
        PowerSupply& powerSupply
    );

    void setAddressSwitches(std::uint16_t address) noexcept;
    [[nodiscard]] std::uint16_t addressSwitches() const noexcept;

    void setDataSwitches(std::uint8_t data) noexcept;
    [[nodiscard]] std::uint8_t dataSwitches() const noexcept;

    void examine();
    void deposit();

    void powerOn() noexcept;
    void powerOff() noexcept;

    [[nodiscard]] std::uint16_t addressDisplay() const noexcept;
    [[nodiscard]] std::uint8_t dataDisplay() const noexcept;

    void reset() noexcept;

private:
    void ensurePowered() const;

    s100::S100Bus& bus_;
    PowerSupply& powerSupply_;
    std::uint16_t addressSwitches_{0};
    std::uint8_t dataSwitches_{0};
    std::uint16_t addressDisplay_{0};
    std::uint8_t dataDisplay_{0};
};

} // namespace altair
