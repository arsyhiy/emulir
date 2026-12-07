#pragma once

#include "hardware/devices/uart.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

#include <termios.h>

namespace terminal {

class Terminal {
public:
  Terminal() = default;
  ~Terminal();

  Terminal(const Terminal &) = delete;
  Terminal &operator=(const Terminal &) = delete;

  void connect(homecomputer::UART &uart) noexcept;

  bool initialize();
  void shutdown();

  void update();
  void render();

  [[nodiscard]] bool isRunning() const noexcept;

private:
  static constexpr std::size_t INPUT_BUFFER_SIZE = 4096;

  void receiveByte(std::uint8_t value);
  bool readByte(std::uint8_t &value);
  void pushInput(std::uint8_t value);

  homecomputer::UART *uart_{nullptr};

  termios originalTermios_{};

  std::array<std::uint8_t, INPUT_BUFFER_SIZE> inputBuffer_{};

  std::uint64_t inputRead_{0};
  std::uint64_t inputWrite_{0};

  bool running_{false};
};

} // namespace terminal
