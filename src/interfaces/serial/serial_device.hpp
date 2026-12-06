#pragma once

#include <cstdint>

namespace homecomputer {

class SerialDevice {
public:
    virtual ~SerialDevice() = default;

    virtual void receiveByte(std::uint8_t value) = 0;
    virtual bool readByte(std::uint8_t& value) = 0;
};

}
