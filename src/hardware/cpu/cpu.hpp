#pragma once

#include <cstdint>

extern "C" {
#include "i8080.h"
}

namespace homecomputer {

  class Bus;

  class CPU {
  public:
    explicit CPU(Bus& bus);

    // void reset();
    // void start(std::uint16_t address);
    // void step();
    void reset();
    void start(std::uint16_t address);
    unsigned long step();

    [[nodiscard]] bool halted() const noexcept;

    Bus& getBus() noexcept;

  private:
    Bus& bus_;
    i8080 cpu_;
  };

}
// namespace homecomputer

// #pragma once
// 
// #include <cstdint>
// 
// // Включаем C заголовок для i8080.
// extern "C" {
// #include "i8080.h"
// }
// 
// namespace homecomputer {
// 
// class Bus;
// 
// class CPU {
// public:
//     explicit CPU(Bus& bus);
// 
//     void reset();
//     void step();
//     
//     // Шина памяти (доступ для callbacks).
//     Bus& getBus() { return bus_; }
//     
//     // Доступ к шине для callbacks.
//     friend uint8_t cpu_read_byte(void*, uint16_t);
//     friend void cpu_write_byte(void*, uint16_t, uint8_t);
//     friend uint8_t cpu_port_in(void*, uint8_t);
//     friend void cpu_port_out(void*, uint8_t, uint8_t);
// private:
//     Bus& bus_;
//     i8080 cpu_;  // Структура 8080 процессора.
// };
// 
// } // namespace homecomputer
