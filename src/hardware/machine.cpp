#include "hardware/machine.hpp"

#include <cstdio>

namespace homecomputer {

// Machine::Machine()
//     : bus_{},
//       cpu_{bus_},
//       video_{bus_},
//       keyboard_{},
//       storage_{},
//       sound_{},
//       timer_{},
//       interrupts_{}
// {
//     bus_.connect(
//         &keyboard_,
//         &video_,
//         &storage_,
//         &timer_,
//         &sound_,
//         &interrupts_
//     );
// }

Machine::Machine()
    : bus_{},
      cpu_{bus_},
      video_{bus_},
      keyboard_{},
      storage_{},
      sound_{},
      timer_{},
      interrupts_{},
      uart_{}
{
    bus_.connect(
        &keyboard_,
        &video_,
        &storage_,
        &timer_,
        &sound_,
        &interrupts_,
        &uart_
    );
}

// void Machine::powerOn()
// {
//     running_ = true;
//     cpu_.reset();
// }

void Machine::powerOn()
{
    running_ = true;

    uart_.reset();
    cpu_.reset();
}

void Machine::powerOff()
{
    running_ = false;
}

bool Machine::isRunning() const noexcept
{
    return running_;
}

// void Machine::run(std::size_t instructionCount)
// {
//     if (!running_) {
//         return;
//     }
// 
//     for (std::size_t i = 0; i < instructionCount && running_; ++i) {
//         cpu_.step();
//         updateDevices();
//     }
// }
void Machine::run(std::size_t instructionCount)
{
    if (!running_) {
        return;
    }

    for (std::size_t i = 0;
         i < instructionCount && running_ && !cpu_.halted();
         ++i) {

        cpu_.step();
        updateDevices();
    }
}

void Machine::updateDevices()
{
    timer_.update();
    sound_.update();
    storage_.update();
}

void Machine::render()
{
    video_.render();
}

void Machine::keyDown(std::uint8_t code)
{
    keyboard_.keyDown(code);
}

void Machine::keyUp(std::uint8_t code)
{
    keyboard_.keyUp(code);
}

const std::uint32_t* Machine::framebuffer() const noexcept
{
    return video_.framebuffer().data();
}

bool Machine::loadROM(const char* filepath, std::uint16_t address)
{
    // ROM загружается как программа, но запись в ROM-область игнорируется.
    return loadProgram(filepath, address);
}
bool Machine::loadProgram(const char* filepath, std::uint16_t address)
{
    std::FILE* file = std::fopen(filepath, "rb");
    if (!file) {
        return false;
    }

    std::fseek(file, 0, SEEK_END);
    long size = std::ftell(file);
    std::fseek(file, 0, SEEK_SET);

    if (size <= 0 || address + size > 65536) {
        std::fclose(file);
        return false;
    }

    std::uint8_t* memory = bus_.getMemoryRaw();
    if (std::fread(memory + address, 1, size, file) != static_cast<std::size_t>(size)) {
        std::fclose(file);
        return false;
    }

    std::fclose(file);
    return true;
}

std::uint8_t* Machine::getMemory() noexcept
{
    return bus_.getMemoryRaw();
}

const std::uint8_t* Machine::getVideoMemory() const noexcept
{
    return bus_.videoMemory();
}


bool Machine::runProgram(
    std::uint16_t address,
    std::size_t maxInstructions
)
{
    if (!running_) {
        return false;
    }

    // Устанавливаем PC на начало программы.
    cpu_.start(address);

    for (std::size_t i = 0;
         i < maxInstructions && running_;
         ++i) {

        if (cpu_.halted()) {
            break;
        }

        cpu_.step();
        updateDevices();
    }

    return cpu_.halted();
}

bool Machine::startProgram(std::uint16_t address)
{
    if (!running_) {
        return false;
    }

    cpu_.start(address);
    return true;
}

bool Machine::programHalted() const noexcept
{
    return cpu_.halted();
}


} // namespace homecomputer

