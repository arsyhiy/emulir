#pragma once

#include "s100/s100_bus.hpp"

#include <cstdint>
#include <string>
#include <vector>
#include <functional>

namespace altair {

// Interactive CLI-based front panel for Altair 8800 emulator
// Allows examining/depositing memory, loading programs, and controlling
// execution
class CLIFrontPanel {
public:
  // explicit CLIFrontPanel(s100::S100Bus &bus);
CLIFrontPanel(
    s100::S100Bus &bus,
    std::function<void()> run,
    std::function<void()> stop,
    std::function<void()> step
);

  // Run the interactive CLI loop
  void run();

  // Status reporting
  void printStatus() const;
  void printMemory(std::uint16_t startAddr, std::size_t count) const;

private:
  s100::S100Bus &bus_;
  bool running_{false};

  // CLI helpers
  void printPrompt() const;
  void printHelp() const;
  std::vector<std::string> parseCommand(const std::string &input);
  void executeCommand(const std::vector<std::string> &tokens);

  // Command handlers
  void cmdHelp(const std::vector<std::string> &args);
  void cmdStatus(const std::vector<std::string> &args);
  void cmdDeposit(const std::vector<std::string> &args);
  void cmdExamine(const std::vector<std::string> &args);
  void cmdLoad(const std::vector<std::string> &args);
  void cmdQuit(const std::vector<std::string> &args);



std::function<void()> runCPU_;
std::function<void()> stopCPU_;
std::function<void()> singleStep_;
};

} // namespace altair
