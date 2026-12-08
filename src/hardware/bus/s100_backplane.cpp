#include "hardware/bus/s100_backplane.hpp"
#include <stdexcept>


namespace homecomputer::s100 {

bool Card::selectsMemory(std::uint16_t) const noexcept { return false; }
std::uint8_t Card::readMemory(std::uint16_t) { return 0xFF; }
void Card::writeMemory(std::uint16_t, std::uint8_t) {}
void Card::reset() {}

bool Backplane::install(std::size_t slot, Card& card) noexcept {
    if (slot >= MAX_SLOTS || slots_[slot] != nullptr) {
        return false;
    }
    slots_[slot] = &card;
    return true;
}

Card* Backplane::cardInSlot(std::size_t slot) const noexcept {
    return slot < MAX_SLOTS ? slots_[slot] : nullptr;
}

std::uint8_t Backplane::input(std::uint8_t port) {
    Card* selected = nullptr;
    for (Card* card : slots_) {
        if (card && card->selectsIO(port)) {
            if (selected) {
                throw std::logic_error("S-100 I/O address conflict");
            }
            selected = card;
        }
    }
    return selected ? selected->input(port) : 0xFF;
}

void Backplane::output(std::uint8_t port, std::uint8_t value) {
    Card* selected = nullptr;
    for (Card* card : slots_) {
        if (card && card->selectsIO(port)) {
            if (selected) {
                throw std::logic_error("S-100 I/O address conflict");
            }
            selected = card;
        }
    }
    if (selected) {
        selected->output(port, value);
    }
}

std::uint8_t Backplane::readMemory(std::uint16_t address) const {
    Card* selected = nullptr;
    for (Card* card : slots_) {
        if (card && card->selectsMemory(address)) {
            if (selected) {
                throw std::logic_error("S-100 memory address conflict");
            }
            selected = card;
        }
    }
    return selected ? selected->readMemory(address) : 0xFF;
}

void Backplane::writeMemory(std::uint16_t address, std::uint8_t value) {
    Card* selected = nullptr;
    for (Card* card : slots_) {
        if (card && card->selectsMemory(address)) {
            if (selected) {
                throw std::logic_error("S-100 memory address conflict");
            }
            selected = card;
        }
    }
    if (selected) {
        selected->writeMemory(address, value);
    }
}

void Backplane::reset() {
    for (Card* card : slots_) {
        if (card) {
            card->reset();
        }
    }
}

} // namespace homecomputer::s100
