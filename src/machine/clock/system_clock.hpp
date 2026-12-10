
#pragma once

#include <cstdint>

namespace altair {

class SystemClock {
public:
    explicit SystemClock(
        std::uint64_t frequency = 2'000'000
    );

    void start() noexcept;
    void stop() noexcept;
    void reset() noexcept;

    void advance(std::uint64_t cycles) noexcept;

    [[nodiscard]]
    std::uint64_t frequency() const noexcept;

    [[nodiscard]]
    std::uint64_t cycles() const noexcept;

    [[nodiscard]]
    double elapsedSeconds() const noexcept;

    [[nodiscard]]
    bool isRunning() const noexcept;

private:
    std::uint64_t frequency_;
    std::uint64_t cycles_{0};

    bool running_{false};
};

} // namespace altair
