#include "s100/s100_bus.hpp"

#include "s100/s100_cards.hpp"

#include <stdexcept>
#include <utility>

namespace altair::s100 {

S100Bus::S100Bus(std::size_t slotCount)
    : slots_(slotCount),
      activeMaster_(nullptr)
{
}

bool S100Bus::installCard(
    std::size_t slot,
    std::unique_ptr<S100Card> card
)
{
    if (!card || slot >= slots_.size() || slots_[slot]) {
        return false;
    }

    slots_[slot] = std::move(card);
    return true;
}

std::unique_ptr<S100Card> S100Bus::removeCard(
    std::size_t slot
)
{
    if (slot >= slots_.size()) {
        return nullptr;
    }

    return std::move(slots_[slot]);
}

S100Card* S100Bus::cardInSlot(
    std::size_t slot
) noexcept
{
    if (slot >= slots_.size()) {
        return nullptr;
    }

    return slots_[slot].get();
}

std::size_t S100Bus::slotCount() const noexcept
{
    return slots_.size();
}


// Memory cycles

std::uint8_t S100Bus::readMemory(std::uint16_t address)
{
    auto* card = findMemoryCard(address);

    if (!card) {
        return 0xFF;
    }

    return card->readMemory(address);
}

void S100Bus::writeMemory(
    std::uint16_t address,
    std::uint8_t value
)
{
    auto* card = findMemoryCard(address);

    if (card) {
        card->writeMemory(address, value);
    }
}


// I/O cycles

std::uint8_t S100Bus::input(std::uint8_t port)
{
    if (port == 0xFF) {
        return senseSwitches_;
    }
    auto* card = findIOCard(port);

    if (!card) {
        return 0xFF;
    }

    return card->input(port);
}

void S100Bus::output(
    std::uint8_t port,
    std::uint8_t value
)
{
    auto* card = findIOCard(port);

    if (card) {
        card->output(port, value);
    }
}


// Bus master management

bool S100Bus::requestBus(BusMaster& master)
{
    if (activeMaster_ == &master) {
        return true;
    }

    if (activeMaster_ != nullptr) {
        return false;
    }

    activeMaster_ = &master;
    master.onBusGranted();

    return true;
}

void S100Bus::releaseBus(BusMaster& master)
{
    if (activeMaster_ != &master) {
        throw std::logic_error(
            "Bus master does not own the S-100 bus"
        );
    }

    activeMaster_ = nullptr;
    master.onBusReleased();
}

bool S100Bus::hasBusOwnership(
    const BusMaster& master
) const noexcept
{
    return activeMaster_ == &master;
}

void S100Bus::processBusRequests()
{
    if (activeMaster_ != nullptr) {
        if (activeMaster_->requestsBus()) {
            activeMaster_->executeBusCycle(*this);
        } else {
            BusMaster* previousMaster = activeMaster_;
            activeMaster_ = nullptr;

            previousMaster->onBusReleased();
        }
    }
}


// Reset

void S100Bus::setSenseSwitches(std::uint8_t value) noexcept
{
    senseSwitches_ = value;
}

void S100Bus::reset()
{
    for (const auto& card : slots_) {
        if (card) {
            card->reset();
        }
    }
}


// Private: Card selection

MemoryCard* S100Bus::findMemoryCard(std::uint16_t address)
{
    MemoryCard* selected = nullptr;

    for (const auto& slot : slots_) {
        auto* card = slot
            ? dynamic_cast<MemoryCard*>(slot.get())
            : nullptr;

        if (!card || !card->selectsMemory(address)) {
            continue;
        }

        if (selected) {
            throw std::logic_error(
                "S-100 memory address conflict"
            );
        }

        selected = card;
    }

    return selected;}

IOCard* S100Bus::findIOCard(std::uint8_t port)
{
    IOCard* selected = nullptr;

    for (const auto& slot : slots_) {
        auto* card = slot
            ? dynamic_cast<IOCard*>(slot.get())
            : nullptr;

        if (!card || !card->selectsIO(port)) {
            continue;
        }

        if (selected) {
            throw std::logic_error(
                "S-100 I/O address conflict"
            );
        }

        selected = card;
    }

    return selected;
}

} // namespace altair::s100
