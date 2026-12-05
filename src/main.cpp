#include "hardware/machine.hpp"
#include "terminal/terminal.hpp"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <thread>

namespace {

  constexpr std::size_t INSTRUCTIONS_PER_FRAME = 2000;
  constexpr auto FRAME_DELAY = std::chrono::milliseconds(16);

  constexpr char BOOT_ROM[] = "firmware/basic/basic.rom"; //IDEA: а как насчет сделать его выбираемым без перекомпиляции?
  constexpr std::uint16_t BOOT_ADDRESS = 0x0000;

}

int main(int argc, char* argv[])
{
  (void)argc;
  (void)argv;

  homecomputer::Machine machine;
  terminal::Terminal terminal;

  int exitCode = 0; // а есть смысл делать больше чем true false
  bool machinePoweredOn = false; //  NOTE: а для терминала нужно?
  // bool terminalPowerOn = false; 
  
  try {

    // initiaize terminal 
    if (!terminal.initialize()) {
      throw std::runtime_error(
                               "Failed to initialize ADM-3A terminal"
                               );
    }

    // load rom 
    if (!machine.loadROM(BOOT_ROM, BOOT_ADDRESS)) {
      throw std::runtime_error(
                               "Failed to load bootstrap ROM"
                               );
    }

    // power on the computer
    machine.powerOn();
    machinePoweredOn = true;


    while (terminal.isRunning()) {

      // update terminal
      terminal.update();

      if (!terminal.isRunning()) {
        break;
      }

      // 2. Keyboard -> UART RX.
      //
      // Терминал передаёт введённые байты
      // эмулируемому компьютеру.

      std::uint8_t input = 0;

      while (terminal.readByte(input)) {
        machine.uart().receiveByte(input);
      }

      // execute cpu instruction per frame
      machine.run(INSTRUCTIONS_PER_FRAME);

      // 4. UART TX -> CRT.
      //
      // Получаем байты, отправленные процессором,
      // и передаём их на экран терминала.

      std::uint8_t output = 0;

      while (machine.uart().readTransmitted(output)) {
        terminal.receiveByte(output);
      }

      // render crt

      terminal.render();

      // 6. Ограничение частоты главного цикла.
      // in fact program has a timer in here for rythm like mechanical watches

      std::this_thread::sleep_for(FRAME_DELAY);
    }

  } catch (const std::exception& error) {

    std::cerr << "Fatal error: "
    << error.what() << '\n';

    exitCode = 1;
  }

  // shutdowning the machine, terminal and exit the program

  if (machinePoweredOn) {
    machine.powerOff();
  }

  terminal.shutdown();

  return exitCode;
}
