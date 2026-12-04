#include "hardware/timer/timer.hpp"
namespace homecomputer {
void Timer::update() noexcept { ++counter_; }
void Timer::write(std::uint8_t value) noexcept { counter_ = value; }
std::uint8_t Timer::read() const noexcept { return counter_; }
} // namespace homecomputer
