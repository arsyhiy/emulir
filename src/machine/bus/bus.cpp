

#include "hardware/bus/bus.hpp"

#include "hardware/devices/binary_loader.hpp"
#include "hardware/devices/uart_card.hpp"
#include "hardware/input/keyboard.hpp"
#include "hardware/interrupt/interrupt.hpp"
#include "hardware/sound/sound.hpp"
#include "hardware/storage/storage.hpp"
#include "hardware/timer/timer.hpp"
#include "hardware/video/video.hpp"

namespace homecomputer {

Bus::Bus(Profile profile)
    : profile_(profile),
      ramCard_(
          memory_.data(),
          profile == Profile::Altair8800Base ? 0x0000 : 0x3000,
          profile == Profile::Altair8800Base ? 0x0100 : 0xD000
      )
{
    memory_.fill(0x00);
    ports_.fill(0x00);
    if (profile_ == Profile::HomeComputer) {
        static_cast<void>(backplane_.install(0, uartCard_));
    }
    static_cast<void>(backplane_.install(1, ramCard_));
}

std::uint8_t Bus::read(std::uint16_t address) const
{
    if (profile_ == Profile::HomeComputer && address < 0x3000) {
        return memory_[address];
    }
    return backplane_.readMemory(address);
}

bool Bus::memoryWritable(std::uint16_t address) const noexcept
{
    return profile_ == Profile::Altair8800Base
        ? address < 0x0100
        : address >= 0x3000;
}

void Bus::write(std::uint16_t address, std::uint8_t value)
{
    if (!memoryWritable(address)) {
        return;
    }
    backplane_.writeMemory(address, value);
}


std::uint8_t Bus::input(std::uint8_t port)
{
    if (profile_ == Profile::Altair8800Base) {
        return backplane_.input(port);
    }
    switch (port) {
    case 0x00:
        return keyboard_ ? keyboard_->status() : ports_[port];

    case 0x01:
        return keyboard_ ? keyboard_->readKey() : ports_[port];

    case 0x10:
        return profile_ == Profile::HomeComputer && uart_
            ? backplane_.input(0x50)
            : (video_ ? video_->status() : ports_[port]);

    case 0x11:
        return profile_ == Profile::HomeComputer && uart_
            ? backplane_.input(0x51)
            : ports_[port];

    case 0x20:
        return storage_ ? storage_->status() : ports_[port];

    case 0x30:
        return timer_ ? timer_->read() : ports_[port];
    case 0x50:
    case 0x51:
        return profile_ == Profile::HomeComputer && uart_
            ? backplane_.input(port)
            : ports_[port];

    case 0x60:
        return binaryLoader_ ? binaryLoader_->status() : ports_[port];

    case 0x64:
        return binaryLoader_
            ? static_cast<std::uint8_t>(
                  binaryLoader_->lastLoadAddress() & 0xFF
              )
            : ports_[port];

    case 0x65:
        return binaryLoader_
            ? static_cast<std::uint8_t>(
                  binaryLoader_->lastLoadAddress() >> 8
              )
            : ports_[port];

    default:
        return backplane_.input(port);
    }
}

void Bus::output(std::uint8_t port, std::uint8_t value)
{
    if (profile_ == Profile::Altair8800Base) {
        backplane_.output(port, value);
        return;
    }
    ports_[port] = value;

    switch (port) {
    case 0x10:
        if (profile_ == Profile::HomeComputer && uart_) {
            backplane_.output(0x50, value);
        } else if (video_) {
            video_->writeControl(value);
        }
        break;

    case 0x11:
        if (profile_ == Profile::HomeComputer && uart_) {
            backplane_.output(0x51, value);
        }
        break;

    case 0x20:
        if (storage_) storage_->command(value);
        break;

    case 0x30:
        if (timer_) timer_->write(value);
        break;

    case 0x40:
        if (sound_) sound_->write(value);
        break;
    case 0x50:
    case 0x51:
        backplane_.output(port, value);
        break;
    case 0x60:
        if (binaryLoader_) binaryLoader_->command(value);
        break;

    case 0x61:
        if (binaryLoader_) binaryLoader_->writeFilenameByte(value);
        break;

    case 0x62:
        if (binaryLoader_) binaryLoader_->setAddressLow(value);
        break;

    case 0x63:
        if (binaryLoader_) binaryLoader_->setAddressHigh(value);
        break;

    default:
        backplane_.output(port, value);
        break;
    }

    if (interrupts_) {
        interrupts_->onPortWrite(port, value);
    }
}

void Bus::connect(
    Keyboard* keyboard,
    Video* video,
    Storage* storage,
    Timer* timer,
    Sound* sound,
    InterruptController* interrupts,
    UART* uart,
    BinaryLoader* binaryLoader
)
{
    keyboard_ = keyboard;
    video_ = video;
    storage_ = storage;
    timer_ = timer;
    sound_ = sound;
    interrupts_ = interrupts;
    uart_ = uart;
    binaryLoader_ = binaryLoader;
    if (uart) {
        uartCard_.attach(*uart);
    }
}

std::uint8_t* Bus::videoMemory() noexcept
{
    return memory_.data() + 0xF000;
}

const std::uint8_t* Bus::videoMemory() const noexcept
{
    return memory_.data() + 0xF000;
}

std::uint8_t* Bus::getMemoryRaw() noexcept
{
    return memory_.data();
}

} // namespace homecomputer
// #include "hardware/bus/bus.hpp"
// 
// #include "hardware/devices/binary_loader.hpp"
// #include "hardware/devices/uart_card.hpp"
// #include "hardware/input/keyboard.hpp"
// #include "hardware/interrupt/interrupt.hpp"
// #include "hardware/sound/sound.hpp"
// #include "hardware/storage/storage.hpp"
// #include "hardware/timer/timer.hpp"
// #include "hardware/video/video.hpp"
// 
// namespace homecomputer {
// 
// Bus::Bus(Profile profile)
//     : profile_(profile),
//       ramCard_(
//           memory_.data(),
//           profile == Profile::Altair8800Base ? 0x0000 : 0x3000,
//           profile == Profile::Altair8800Base ? 0x0100 : 0xD000
//       )
// {
//     memory_.fill(0x00);
//     ports_.fill(0x00);
//     if (profile_ == Profile::HomeComputer) {
//         static_cast<void>(backplane_.install(0, uartCard_));
//     }
//     static_cast<void>(backplane_.install(1, ramCard_));
// }
// 
// std::uint8_t Bus::read(std::uint16_t address) const
// {
//     return backplane_.readMemory(address);
// }
// 
// bool Bus::memoryWritable(std::uint16_t address) const noexcept
// {
//     return profile_ == Profile::Altair8800Base
//         ? address < 0x0100
//         : address >= 0x3000;
// }
// 
// void Bus::write(std::uint16_t address, std::uint8_t value)
// {
//     if (!memoryWritable(address)) {
//         return;
//     }
//     backplane_.writeMemory(address, value);
// }
// 
// 
// std::uint8_t Bus::input(std::uint8_t port)
// {
//     if (profile_ == Profile::Altair8800Base) {
//         return backplane_.input(port);
//     }
//     switch (port) {
//     case 0x00:
//         return keyboard_ ? keyboard_->status() : ports_[port];
// 
//     case 0x01:
//         return keyboard_ ? keyboard_->readKey() : ports_[port];
// 
//     case 0x10:
//         return video_ ? video_->status() : ports_[port];
// 
//     case 0x20:
//         return storage_ ? storage_->status() : ports_[port];
// 
//     case 0x30:
//         return timer_ ? timer_->read() : ports_[port];
//     case 0x50:
//     case 0x51:
//         return profile_ == Profile::HomeComputer && uart_
//             ? backplane_.input(port)
//             : ports_[port];
// 
//     case 0x60:
//         return binaryLoader_ ? binaryLoader_->status() : ports_[port];
// 
//     case 0x64:
//         return binaryLoader_
//             ? static_cast<std::uint8_t>(
//                   binaryLoader_->lastLoadAddress() & 0xFF
//               )
//             : ports_[port];
// 
//     case 0x65:
//         return binaryLoader_
//             ? static_cast<std::uint8_t>(
//                   binaryLoader_->lastLoadAddress() >> 8
//               )
//             : ports_[port];
// 
//     default:
//         return backplane_.input(port);
//     }
// }
// 
// void Bus::output(std::uint8_t port, std::uint8_t value)
// {
//     if (profile_ == Profile::Altair8800Base) {
//         backplane_.output(port, value);
//         return;
//     }
//     ports_[port] = value;
// 
//     switch (port) {
//     case 0x10:
//         if (video_) video_->writeControl(value);
//         break;
// 
//     case 0x20:
//         if (storage_) storage_->command(value);
//         break;
// 
//     case 0x30:
//         if (timer_) timer_->write(value);
//         break;
// 
//     case 0x40:
//         if (sound_) sound_->write(value);
//         break;
//     case 0x50:
//     case 0x51:
//         backplane_.output(port, value);
//         break;
//     case 0x60:
//         if (binaryLoader_) binaryLoader_->command(value);
//         break;
// 
//     case 0x61:
//         if (binaryLoader_) binaryLoader_->writeFilenameByte(value);
//         break;
// 
//     case 0x62:
//         if (binaryLoader_) binaryLoader_->setAddressLow(value);
//         break;
// 
//     case 0x63:
//         if (binaryLoader_) binaryLoader_->setAddressHigh(value);
//         break;
// 
//     default:
//         backplane_.output(port, value);
//         break;
//     }
// 
//     if (interrupts_) {
//         interrupts_->onPortWrite(port, value);
//     }
// }
// 
// void Bus::connect(
//     Keyboard* keyboard,
//     Video* video,
//     Storage* storage,
//     Timer* timer,
//     Sound* sound,
//     InterruptController* interrupts,
//     UART* uart,
//     BinaryLoader* binaryLoader
// )
// {
//     keyboard_ = keyboard;
//     video_ = video;
//     storage_ = storage;
//     timer_ = timer;
//     sound_ = sound;
//     interrupts_ = interrupts;
//     uart_ = uart;
//     binaryLoader_ = binaryLoader;
//     if (uart) {
//         uartCard_.attach(*uart);
//     }
// }
// 
// std::uint8_t* Bus::videoMemory() noexcept
// {
//     return memory_.data() + 0xF000;
// }
// 
// const std::uint8_t* Bus::videoMemory() const noexcept
// {
//     return memory_.data() + 0xF000;
// }
// 
// std::uint8_t* Bus::getMemoryRaw() noexcept
// {
//     return memory_.data();
// }
// 
// } // namespace homecomputer
