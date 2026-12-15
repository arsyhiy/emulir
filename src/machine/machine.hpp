#pragma once

#include "cpu/cpu.hpp"
#include "cards/s100_uart_card.hpp"
#include "s100/s100_bus.hpp"
#include "clock/system_clock.hpp"
#include "power/power_suply.hpp"
#include "frontpanel/frontpanel.hpp"
#include "machine_config.hpp"

#include "cards/burcon_dcd.hpp"
#include "cards/altair_disk_card.hpp"
#include <cstddef>
#include <cstdint>

namespace altair {

class Machine {
public:
    explicit Machine(
        const MachineConfig& config = {}
    );

    // Power management
    void powerOn() noexcept;
    void powerOff() noexcept;

    [[nodiscard]]
    bool isPowered() const noexcept;

    // Machine lifecycle
    void reset() noexcept;

    // Execution
    void run(std::size_t cycles);

    // System components
    [[nodiscard]]
    SystemClock& clock() noexcept;

    [[nodiscard]]
    PowerSupply& powerSupply() noexcept;

    [[nodiscard]]
    FrontPanel& frontPanel() noexcept;

    // CPU
    [[nodiscard]]
    CPU& cpu() noexcept;

    [[nodiscard]]
    const CPU& cpu() const noexcept;

    // S-100 infrastructure
    [[nodiscard]]
    s100::S100Bus& bus() noexcept;

    [[nodiscard]]
    const s100::S100Bus& bus() const noexcept;

    // UART card access
    [[nodiscard]]
    s100::UARTCard* uartCard() noexcept;

private:
    // Configuration
    MachineConfig config_;

    // S-100 infrastructure (must be before CPU)
    s100::S100Bus bus_;
    s100::UARTCard* uartCard_{nullptr};

    // CPU (depends on bus_)
    CPU cpu_;

    // System components
    SystemClock clock_;
    PowerSupply powerSupply_;
    FrontPanel frontPanel_;

    bool initialized_{false};
};

} // namespace altair
