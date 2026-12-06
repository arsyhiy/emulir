#pragma once

#include "interfaces/serial/serial_device.hpp"

namespace homecomputer {

class TerminalBackend : public SerialDevice {
public:
    virtual ~TerminalBackend() = default;

    virtual bool initialize() = 0;
    virtual void shutdown() = 0;
    virtual void update() = 0;
    virtual void render() = 0;

    [[nodiscard]] virtual bool isRunning() const noexcept = 0;
};

}
