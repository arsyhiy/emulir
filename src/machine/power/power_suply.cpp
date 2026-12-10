
#include "power_suply.hpp"

namespace altair {

void PowerSupply::powerOn() noexcept
{
    state_ = State::On;
}

void PowerSupply::powerOff() noexcept
{
    state_ = State::Off;
}

bool PowerSupply::isPowered() const noexcept
{
    return state_ == State::On;
}

PowerSupply::State PowerSupply::state() const noexcept
{
    return state_;
}

void PowerSupply::reset() noexcept
{
    state_ = State::Off;
}

} // namespace altair
