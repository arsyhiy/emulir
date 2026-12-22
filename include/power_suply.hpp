
#pragma once

namespace altair {

class PowerSupply {
public:
    enum class State {
        Off,
        On
    };

    void powerOn() noexcept;
    void powerOff() noexcept;

    [[nodiscard]]
    bool isPowered() const noexcept;

    [[nodiscard]]
    State state() const noexcept;

    void reset() noexcept;

private:
    State state_{State::Off};
};

} // namespace altair
