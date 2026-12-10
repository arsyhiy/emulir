#pragma once

#include <array>
#include <cstdint>

#include "hardware/devices/uart.hpp"
#include "hardware/bus/s100_backplane.hpp"
#include "hardware/devices/uart_card.hpp"
#include "hardware/memory/s100_ram_card.hpp"

namespace homecomputer {

class BinaryLoader;
class Keyboard;
class Video;
class Storage;
class Timer;
class Sound;
class InterruptController;

class Bus {
public:
    enum class Profile {
        HomeComputer,
        Altair8800Base,
    };

    explicit Bus(Profile profile = Profile::HomeComputer);
    [[nodiscard]] Profile profile() const noexcept { return profile_; }
    [[nodiscard]] bool memoryWritable(std::uint16_t address) const noexcept;
    [[nodiscard]] s100::Backplane& s100Backplane() noexcept { return backplane_; }

    [[nodiscard]] std::uint8_t read(std::uint16_t address) const;
    void write(std::uint16_t address, std::uint8_t value);

    [[nodiscard]] std::uint8_t input(std::uint8_t port);
    void output(std::uint8_t port, std::uint8_t value);

    void connect(
        Keyboard* keyboard,
        Video* video,
        Storage* storage,
        Timer* timer,
        Sound* sound,
        InterruptController* interrupts,
        UART* uart,
        BinaryLoader* binaryLoader = nullptr
    );

    [[nodiscard]] std::uint8_t* videoMemory() noexcept;
    [[nodiscard]] std::uint8_t* getMemoryRaw() noexcept;
    [[nodiscard]] const std::uint8_t* videoMemory() const noexcept;

private:
    Profile profile_;
    std::array<std::uint8_t, 65536> memory_{};
    std::array<std::uint8_t, 256> ports_{};
    s100::Backplane backplane_{};
    s100::RAMCard ramCard_{memory_.data(), 0x3000, 0xD000};
    s100::UARTCard uartCard_{};

    Keyboard* keyboard_{nullptr};
    Video* video_{nullptr};
    Storage* storage_{nullptr};
    Timer* timer_{nullptr};
    Sound* sound_{nullptr};
    InterruptController* interrupts_{nullptr};
    UART* uart_{nullptr};
    BinaryLoader* binaryLoader_{nullptr};
};

} // namespace homecomputer
