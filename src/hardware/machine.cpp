
// #include "hardware/machine.hpp"
// 
// #include <cstdio>
// 
// namespace homecomputer {
// 
// Machine::Machine()
//     : bus_{},
//       cpu_{bus_},
//       video_{bus_},
//       keyboard_{},
//       storage_{},
//       sound_{},
//       timer_{},
//       interrupts_{},
//       uart_{},
//       binaryLoader_{bus_.getMemoryRaw()},
// {
//     bus_.connect(
//         &keyboard_,
//         &video_,
//         &storage_,
//         &timer_,
//         &sound_,
//         &interrupts_,
//         &uart_,
//         &binaryLoader_
//     );
// }


#include "hardware/machine.hpp"

#include <cstdio>

namespace homecomputer {

Machine::Machine(Profile profile)
    : bus_{profile == Profile::Altair8800Base
          ? Bus::Profile::Altair8800Base
          : Bus::Profile::HomeComputer},
      cpu_{bus_},
      video_{bus_},
      keyboard_{},
      storage_{},
      sound_{},
      timer_{},
      interrupts_{},
      uart_{},
      binaryLoader_{bus_.getMemoryRaw()}
{
    if (profile == Profile::HomeComputer) {
        bus_.connect(
            &keyboard_,
            &video_,
            &storage_,
            &timer_,
            &sound_,
            &interrupts_,
            &uart_,
            &binaryLoader_
        );
    }
}


void Machine::powerOn()
{
    running_ = true;

    bus_.s100Backplane().reset();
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

// bool Machine::loadROM(
//     const char* filepath,
//     std::uint16_t address
// )
// {
//     return loadProgram(filepath, address);
// }
bool Machine::loadROM(const char* filepath, std::uint16_t address)
{
    std::FILE* file = std::fopen(filepath, "rb");
    if (!file) {
        std::fprintf(stderr, "loadROM: fopen failed: %s\n", filepath);
        return false;
    }

    std::fseek(file, 0, SEEK_END);
    const long size = std::ftell(file);
    std::fseek(file, 0, SEEK_SET);

    if (size <= 0 || static_cast<unsigned long>(size) > 65536UL - address) {
        std::fprintf(stderr, "loadROM: bad size %ld for %s\n", size, filepath);
        std::fclose(file);
        return false;
    }

    const auto length = static_cast<std::size_t>(size);
    std::uint8_t* memory = bus_.getMemoryRaw();

    // ROM-загрузчик пишет напрямую в backing store, минуя memoryWritable.
    const bool ok =
        std::fread(memory + address, 1, length, file) == length;

    std::fclose(file);
    return ok;
}

// bool Machine::loadProgram(
//     const char* filepath,
//     std::uint16_t address
// )
// {
//     std::FILE* file = std::fopen(filepath, "rb");
// 
//     if (!file) {
//         return false;
//     }
// 
//     std::fseek(file, 0, SEEK_END);
//     const long size = std::ftell(file);
//     std::fseek(file, 0, SEEK_SET);
// 
//     if (size <= 0 || static_cast<unsigned long>(size) > 65536UL - address) {
//         std::fclose(file);
//         return false;
//     }
// 
//     const auto length = static_cast<std::size_t>(size);
//     // for (std::size_t offset = 0; offset < length; ++offset) {
//     //     if (!bus_.memoryWritable(static_cast<std::uint16_t>(address + offset))) {
//     //         std::fclose(file);
//     //         return false;
//     //     }
//     // }
// for (std::size_t offset = 0; offset < length; ++offset) {
//     if (!bus_.memoryWritable(static_cast<std::uint16_t>(address + offset))) {
//         std::fprintf(stderr,
//             "loadProgram: addr 0x%04zX not writable\n",
//             address + offset);
//         std::fclose(file);
//         return false;
//     }
// }
// 
//     std::uint8_t* memory = bus_.getMemoryRaw();
//     const bool success =
//         std::fread(memory + address, 1, length, file) == length;
// 
//     std::fclose(file);
//     return success;
// 
// }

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

void Machine::runFor(std::chrono::nanoseconds elapsed)
{
    if (!running_ || elapsed.count() <= 0) {
        return;
    }

    constexpr std::uint64_t NS_PER_SECOND = 1'000'000'000ULL;

    const std::uint64_t elapsedNs =
        static_cast<std::uint64_t>(elapsed.count());

    const std::uint64_t total =
        elapsedNs * CLOCK_HZ + cycleRemainder_;

    const std::uint64_t newCycles =
        total / NS_PER_SECOND;

    cycleRemainder_ = total % NS_PER_SECOND;
    cycleCredit_ += static_cast<std::int64_t>(newCycles);

    while (running_ && cycleCredit_ > 0 && !cpu_.halted()) {

        const unsigned long consumed = cpu_.step();

        if (consumed == 0) {
            break;
        }

        cycleCredit_ -= static_cast<std::int64_t>(consumed);

        updateDevices();
    }

    if (cpu_.halted()) {
        cycleCredit_ = 0;
    }
}

bool Machine::loadBootstrapROM(const std::string& path)
{
    constexpr std::uint16_t BOOT_ADDRESS = 0x0000;

    return this->loadROM(path.c_str(), BOOT_ADDRESS);
}

} // namespace homecomputer

// #include "hardware/machine.hpp"
// 
// #include <cstdio>
// 
// namespace homecomputer {
// 
// // Machine::Machine()
// //     : bus_{},
// //       cpu_{bus_},
// //       video_{bus_},
// //       keyboard_{},
// //       storage_{},
// //       sound_{},
// //       timer_{},
// //       interrupts_{}
// // {
// //     bus_.connect(
// //         &keyboard_,
// //         &video_,
// //         &storage_,
// //         &timer_,
// //         &sound_,
// //         &interrupts_
// //     );
// // }
// 
// Machine::Machine()
//     : bus_{},
//       cpu_{bus_},
//       video_{bus_},
//       keyboard_{},
//       storage_{},
//       sound_{},
//       timer_{},
//       interrupts_{},
//       uart_{}
// {
//     bus_.connect(
//         &keyboard_,
//         &video_,
//         &storage_,
//         &timer_,
//         &sound_,
//         &interrupts_,
//         &uart_
//     );
// }
// 
// // void Machine::powerOn()
// // {
// //     running_ = true;
// //     cpu_.reset();
// // }
// 
// void Machine::powerOn()
// {
//     running_ = true;
// 
//     uart_.reset();
//     cpu_.reset();
// }
// 
// void Machine::powerOff()
// {
//     running_ = false;
// }
// 
// bool Machine::isRunning() const noexcept
// {
//     return running_;
// }
// 
// // void Machine::run(std::size_t instructionCount)
// // {
// //     if (!running_) {
// //         return;
// //     }
// // 
// //     for (std::size_t i = 0; i < instructionCount && running_; ++i) {
// //         cpu_.step();
// //         updateDevices();
// //     }
// // }
// void Machine::run(std::size_t instructionCount)
// {
//     if (!running_) {
//         return;
//     }
// 
//     for (std::size_t i = 0;
//          i < instructionCount && running_ && !cpu_.halted();
//          ++i) {
// 
//         cpu_.step();
//         updateDevices();
//     }
// }
// 
// void Machine::updateDevices()
// {
//     timer_.update();
//     sound_.update();
//     storage_.update();
// }
// 
// void Machine::render()
// {
//     video_.render();
// }
// 
// void Machine::keyDown(std::uint8_t code)
// {
//     keyboard_.keyDown(code);
// }
// 
// void Machine::keyUp(std::uint8_t code)
// {
//     keyboard_.keyUp(code);
// }
// 
// const std::uint32_t* Machine::framebuffer() const noexcept
// {
//     return video_.framebuffer().data();
// }
// 
// bool Machine::loadROM(const char* filepath, std::uint16_t address)
// {
//     // ROM загружается как программа, но запись в ROM-область игнорируется.
//     return loadProgram(filepath, address);
// }
// bool Machine::loadProgram(const char* filepath, std::uint16_t address)
// {
//     std::FILE* file = std::fopen(filepath, "rb");
//     if (!file) {
//         return false;
//     }
// 
//     std::fseek(file, 0, SEEK_END);
//     long size = std::ftell(file);
//     std::fseek(file, 0, SEEK_SET);
// 
//     if (size <= 0 || address + size > 65536) {
//         std::fclose(file);
//         return false;
//     }
// 
//     std::uint8_t* memory = bus_.getMemoryRaw();
//     if (std::fread(memory + address, 1, size, file) != static_cast<std::size_t>(size)) {
//         std::fclose(file);
//         return false;
//     }
// 
//     std::fclose(file);
//     return true;
// }
// 
// std::uint8_t* Machine::getMemory() noexcept
// {
//     return bus_.getMemoryRaw();
// }
// 
// const std::uint8_t* Machine::getVideoMemory() const noexcept
// {
//     return bus_.videoMemory();
// }
// 
// 
// bool Machine::runProgram(
//     std::uint16_t address,
//     std::size_t maxInstructions
// )
// {
//     if (!running_) {
//         return false;
//     }
// 
//     // Устанавливаем PC на начало программы.
//     cpu_.start(address);
// 
//     for (std::size_t i = 0;
//          i < maxInstructions && running_;
//          ++i) {
// 
//         if (cpu_.halted()) {
//             break;
//         }
// 
//         cpu_.step();
//         updateDevices();
//     }
// 
//     return cpu_.halted();
// }
// 
// bool Machine::startProgram(std::uint16_t address)
// {
//     if (!running_) {
//         return false;
//     }
// 
//     cpu_.start(address);
//     return true;
// }
// 
// bool Machine::programHalted() const noexcept
// {
//     return cpu_.halted();
// }
// 
// void Machine::runFor(std::chrono::nanoseconds elapsed)
// {
//     if (!running_ || elapsed.count() <= 0) {
//         return;
//     }
// 
//     constexpr std::uint64_t NS_PER_SECOND = 1'000'000'000ULL;
// 
//     // Переводим прошедшее время в такты процессора.
//     const std::uint64_t elapsedNs =
//         static_cast<std::uint64_t>(elapsed.count());
// 
//     const std::uint64_t total =
//         elapsedNs * CLOCK_HZ + cycleRemainder_;
// 
//     const std::uint64_t newCycles = total / NS_PER_SECOND;
// 
//     cycleRemainder_ = total % NS_PER_SECOND;
//     cycleCredit_ += static_cast<std::int64_t>(newCycles);
// 
//     // Выполняем инструкции, пока есть доступные такты.
//     while (running_ && cycleCredit_ > 0 && !cpu_.halted()) {
// 
//         const unsigned long consumed = cpu_.step();
// 
//         if (consumed == 0) {
//             break;
//         }
// 
//         cycleCredit_ -= static_cast<std::int64_t>(consumed);
// 
//         updateDevices();
//     }
// 
//     // Пока обработка прерываний для HLT не реализована.
//     if (cpu_.halted()) {
//         cycleCredit_ = 0;
//     }
// }
// 
// } // namespace homecomputer

