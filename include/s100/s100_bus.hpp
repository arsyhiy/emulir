#pragma once

#include "s100/s100_bus_master.hpp"
#include "s100/s100_cards.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace altair::s100 {

class S100Bus {
public:
  static constexpr std::size_t DEFAULT_SLOT_COUNT = 8;

  explicit S100Bus(std::size_t slotCount = DEFAULT_SLOT_COUNT);

  // Card management
  [[nodiscard]] bool installCard(std::size_t slot,
                                 std::unique_ptr<S100Card> card);

  [[nodiscard]] std::unique_ptr<S100Card> removeCard(std::size_t slot);

  [[nodiscard]] S100Card *cardInSlot(std::size_t slot) noexcept;

  [[nodiscard]] std::size_t slotCount() const noexcept;

  // Memory cycles
  [[nodiscard]] std::uint8_t readMemory(std::uint16_t address);

  void writeMemory(std::uint16_t address, std::uint8_t value);

  // I/O cycles
  [[nodiscard]] std::uint8_t input(std::uint8_t port);

  void output(std::uint8_t port, std::uint8_t value);

  // Bus master management
  [[nodiscard]] bool requestBus(BusMaster &master);

  void releaseBus(BusMaster &master);

  [[nodiscard]] bool hasBusOwnership(const BusMaster &master) const noexcept;

  // Execute pending bus request.
  void processBusRequests();

  void setSenseSwitches(std::uint8_t value) noexcept;

  void reset();

private:
  [[nodiscard]] MemoryCard *findMemoryCard(std::uint16_t address);

  [[nodiscard]] IOCard *findIOCard(std::uint8_t port);

private:
  std::vector<std::unique_ptr<S100Card>> slots_;

  std::uint8_t senseSwitches_{0xFF};
  BusMaster *activeMaster_{nullptr};
};

} // namespace altair::s100
