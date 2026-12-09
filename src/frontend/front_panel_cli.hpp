#pragma once

#include "../s100/s100_bus.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace altair::frontend {

// Interactive front panel for CLI/terminal operation
class FrontPanel {
public:
    explicit FrontPanel(s100::S100Bus& bus);

    // Run interactive CLI loop
    void run();

    // Commands
    void showStatus() const;
    void showMemory(std::uint16_t startAddr, std::size_t count) const;
    void showRegisters() const;
    void depositMemory(std::uint16_t address, std::uint8_t value);
    void loadProgram(const std::string& filepath, std::uint16_t address);
    void runProgram(std::uint16_t startAddress);
    void resetMachine();

private:
    s100::S100Bus& bus_;
    bool running_{false};

    // CLI helpers
    void printPrompt() const;
    void printHelp() const;
    std::vector<std::string> parseCommand(const std::string& input);
    void executeCommand(const std::vector<std::string>& tokens);

    // Command handlers
    void cmdHelp(const std::vector<std::string>& args);
    void cmdStatus(const std::vector<std::string>& args);
    void cmdDeposit(const std::vector<std::string>& args);
    void cmdExamine(const std::vector<std::string>& args);
    void cmdLoad(const std::vector<std::string>& args);
    void cmdRun(const std::vector<std::string>& args);
    void cmdReset(const std::vector<std::string>& args);
    void cmdQuit(const std::vector<std::string>& args);
};

} // namespace altair::frontend
