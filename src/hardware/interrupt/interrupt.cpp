#include "hardware/interrupt/interrupt.hpp"
namespace homecomputer {
void InterruptController::request(std::uint8_t vector) noexcept { vector_ = vector; pending_ = true; }
void InterruptController::acknowledge() noexcept { pending_ = false; }
void InterruptController::onPortWrite(std::uint8_t, std::uint8_t) noexcept {}
bool InterruptController::pending() const noexcept { return pending_; }
std::uint8_t InterruptController::vector() const noexcept { return vector_; }
} // namespace homecomputer
