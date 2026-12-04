#pragma once

namespace homecomputer {

class Bus;

class CPU {
public:
    explicit CPU(Bus& bus);

    void reset();
    void step();

private:
    Bus& bus_;
    // Здесь будет структура i8080_t из third_party/8080/i8080.h.
};

} // namespace homecomputer
