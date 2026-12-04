#pragma once

#include <array>
#include <cstdint>
#include <stdexcept>

class Bus {
public:
    static constexpr uint16_t ADDRESS_SPACE = 0x10000;
    static constexpr uint8_t IO_SPACE = 0x100;

    static constexpr uint16_t ROM_START = 0x0000;
    static constexpr uint16_t ROM_END   = 0x2FFF;

    static constexpr uint16_t RAM_START = 0x3000;

    static constexpr uint16_t VRAM_START = 0xF000;
    static constexpr uint16_t VRAM_END   = 0xF3FF;

    static constexpr uint16_t VRAM_SIZE = 1024;

    Bus() {
        memory_.fill(0x00);
        ports_.fill(0x00);

        memory_.fill(
            0xFF,
            ROM_START,
            ROM_END + 1
        );
    }

    // Memory bus

    uint8_t memoryRead(uint16_t address) const {
        return memory_[address];
    }

    void memoryWrite(uint16_t address, uint8_t value) {
        // ROM cannot be modified
        if (address <= ROM_END) {
            return;
        }

        memory_[address] = value;
    }

    // I/O bus operations

    uint8_t ioRead(uint8_t port) const {
        return ports_[port];
    }

    void ioWrite(uint8_t port, uint8_t value) {
        ports_[port] = value;
    }

    // ROM loading

    bool loadROM(
        const uint8_t* data,
        size_t size
    ) {
        constexpr size_t ROM_SIZE = ROM_END + 1;

        if (data == nullptr || size > ROM_SIZE) {
            return false;
        }

        memory_.fill(0xFF, ROM_START, ROM_END + 1);

        for (size_t i = 0; i < size; ++i) {
            memory_[i] = data[i];
        }

        return true;
    }

    // Video memory

    uint8_t videoRead(uint16_t offset) const {
        if (offset >= VRAM_SIZE) {
            return 0;
        }

        return memory_[VRAM_START + offset];
    }

    void videoWrite(uint16_t offset, uint8_t value) {
        if (offset >= VRAM_SIZE) {
            return;
        }

        memory_[VRAM_START + offset] = value;
    }

    const uint8_t* videoBuffer() const {
        return memory_.data() + VRAM_START;
    }

private:
    // 64 KB address space
    std::array<uint8_t, ADDRESS_SPACE> memory_{};

    // 256 I/O ports
    std::array<uint8_t, IO_SPACE> ports_{};
};
