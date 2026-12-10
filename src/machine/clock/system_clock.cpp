
#include "system_clock.hpp"

#include <stdexcept>

namespace altair {

SystemClock::SystemClock(std::uint64_t frequency)
    : frequency_(frequency)
{
    if (frequency == 0) {
        throw std::invalid_argument(
            "System clock frequency cannot be zero"
        );
    }
}

void SystemClock::start() noexcept
{
    running_ = true;
}

void SystemClock::stop() noexcept
{
    running_ = false;
}

void SystemClock::reset() noexcept
{
    cycles_ = 0;
}

void SystemClock::advance(std::uint64_t cycles) noexcept
{
    if (running_) {
        cycles_ += cycles;
    }
}

std::uint64_t SystemClock::frequency() const noexcept
{
    return frequency_;
}

std::uint64_t SystemClock::cycles() const noexcept
{
    return cycles_;
}

double SystemClock::elapsedSeconds() const noexcept
{
    return static_cast<double>(cycles_) /
           static_cast<double>(frequency_);
}

bool SystemClock::isRunning() const noexcept
{
    return running_;
}

} // namespace altair
