#pragma once

#include "hardware/devices/uart.hpp"

#include <atomic>

namespace terminal {

class SerialBridge {
public:
  explicit SerialBridge(homecomputer::UART &uart) noexcept;
  void run(const std::atomic<bool> &stopRequested);

private:
  homecomputer::UART &uart_;
};

} // namespace terminal
