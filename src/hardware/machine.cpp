#include "hardware/machine.hpp"

namespace homecomputer {

Machine::Machine()
    : bus_{},
      cpu_{bus_},
      video_{bus_},
      keyboard_{},
      storage_{},
      sound_{},
      timer_{},
      interrupts_{}
{
    bus_.connect(
        &keyboard_,
        &video_,
        &storage_,
        &timer_,
        &sound_,
        &interrupts_
    );
}

void Machine::powerOn()
{
    running_ = true;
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

    for (std::size_t i = 0; i < instructionCount && running_; ++i) {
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

} // namespace homecomputer
