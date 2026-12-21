#pragma once

#include <cstdint>

// честно я прочитал класс и я до не понял что этот класс s-100 делает его шиной s-100
namespace altair::s100 {

// Base class for all S-100 cards.
// NOTE: можешь назвать  s100?
class S100Card {
public:
    virtual ~S100Card() = default;

    virtual void reset() {}
};

// Cards that provide memory.
// похорошому для него нужен свой файл
class MemoryCard : public virtual S100Card {
public:
    virtual bool selectsMemory(
        std::uint16_t address
    ) const noexcept = 0;

    virtual std::uint8_t readMemory(
        std::uint16_t address
    ) = 0;

    virtual void writeMemory(
        std::uint16_t address,
        std::uint8_t value
    ) = 0;
};

// Cards that provide I/O ports.
// похорошому для него нужен свой файл. или нет?
class IOCard : public virtual S100Card {
public:
    virtual bool selectsIO(
        std::uint8_t port
    ) const noexcept = 0;

    virtual std::uint8_t input(
        std::uint8_t port
    ) = 0;

    virtual void output(
        std::uint8_t port,
        std::uint8_t value
    ) = 0;
};

} // namespace altair::s100

