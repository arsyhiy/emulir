#include "cli/cli_panel.hpp"
#include <cctype>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace altair {

// CLIFrontPanel::CLIFrontPanel(s100::S100Bus &bus) : bus_(bus), running_(false) {}
CLIFrontPanel::CLIFrontPanel(
    s100::S100Bus &bus,
    std::function<void()> run,
    std::function<void()> stop,
    std::function<void()> step
)
    : bus_(bus),
      running_(false),
      runCPU_(std::move(run)),
      stopCPU_(std::move(stop)),
      singleStep_(std::move(step)) {}

void CLIFrontPanel::run() {
  running_ = true;
  printHelp();

  std::string line;
  while (running_) {
    printPrompt();
    std::getline(std::cin, line);

    if (line.empty()) {
      continue;
    }

    auto tokens = parseCommand(line);
    if (!tokens.empty()) {
      executeCommand(tokens);
    }
  }
}

void CLIFrontPanel::printPrompt() const {
  std::cout << "> ";
  std::cout.flush();
}

void CLIFrontPanel::printHelp() const {
  std::cout << "Altair 8800 Front Panel CLI\n"
            << "Commands:\n"
            << "  d <addr> <byte>  Deposit byte at address\n"
            << "  e <addr> [count] Examine memory\n"
            << "  l <file> <addr>  Load program file\n"
            << "  s                Show status\n"
            << "  h                Help\n"
  << "  q                Quit\n\n"
  << "  run              Run CPU\n"
<< "  stop             Stop CPU\n"
  << "  step             Execute one instruction\n";
}

std::vector<std::string> CLIFrontPanel::parseCommand(const std::string &input) {
  std::vector<std::string> tokens;
  std::istringstream iss(input);
  std::string token;
  while (iss >> token) {
    tokens.push_back(token);
  }
  return tokens;
}

void CLIFrontPanel::executeCommand(const std::vector<std::string> &tokens) {
  if (tokens.empty()) {
    return;
  }

  const std::string &cmd = tokens[0];

  if (cmd == "h" || cmd == "help") {
    cmdHelp(tokens);
  } else if (cmd == "s" || cmd == "status") {
    cmdStatus(tokens);
  } else if (cmd == "d" || cmd == "deposit") {
    cmdDeposit(tokens);
  } else if (cmd == "e" || cmd == "examine") {
    cmdExamine(tokens);
  } else if (cmd == "l" || cmd == "load") {
    cmdLoad(tokens);
  } else if (cmd == "q" || cmd == "quit") {
    cmdQuit(tokens);
} else if (cmd == "run") {
    runCPU_();
    std::cout << "CPU running\n";

} else if (cmd == "stop") {
    stopCPU_();
    std::cout << "CPU stopped\n";

} else if (cmd == "step" || cmd == "singlestep") {
    singleStep_();
    std::cout << "Single step requested\n";
  }else {
    std::cout << "Unknown command: " << cmd << " (type 'h' for help)\n";
  }
}

void CLIFrontPanel::cmdHelp(const std::vector<std::string> &args) {
  (void)args;
  printHelp();
}

void CLIFrontPanel::cmdStatus(const std::vector<std::string> &args) {
  (void)args;
  printStatus();
}

void CLIFrontPanel::printStatus() const {
  std::cout << "S-100 Bus Status:\n";
  std::cout << "  Slots: " << bus_.slotCount() << "\n";
  std::cout << "  Installed cards:\n";

  for (std::size_t i = 0; i < bus_.slotCount(); ++i) {
    if (bus_.cardInSlot(i)) {
      std::cout << "    Slot " << i << ": installed\n";
    }
  }
}

void CLIFrontPanel::cmdDeposit(const std::vector<std::string> &args) {
  if (args.size() < 3) {
    std::cout << "Usage: d <addr (hex)> <byte (hex)>\n";
    return;
  }

  std::uint16_t addr;
  std::uint8_t byte;

  if (std::sscanf(args[1].c_str(), "%hx", &addr) != 1) {
    std::cout << "Invalid address: " << args[1] << "\n";
    return;
  }

  if (std::sscanf(args[2].c_str(), "%hhx", &byte) != 1) {
    std::cout << "Invalid byte: " << args[2] << "\n";
    return;
  }

  bus_.writeMemory(addr, byte);
  std::cout << "Deposited 0x" << std::hex << std::setfill('0') << std::setw(2)
            << (int)byte << " at 0x" << std::setw(4) << addr << std::dec
            << "\n";
}

void CLIFrontPanel::cmdExamine(const std::vector<std::string> &args) {
  if (args.size() < 2) {
    std::cout << "Usage: e <addr (hex)> [count]\n";
    return;
  }

  std::uint16_t addr;
  std::size_t count = 16;

  if (std::sscanf(args[1].c_str(), "%hx", &addr) != 1) {
    std::cout << "Invalid address: " << args[1] << "\n";
    return;
  }

  if (args.size() >= 3) {
    if (std::sscanf(args[2].c_str(), "%zu", &count) != 1) {
      std::cout << "Invalid count: " << args[2] << "\n";
      return;
    }
  }

  printMemory(addr, count);
}

void CLIFrontPanel::printMemory(std::uint16_t startAddr,
                                std::size_t count) const {
  std::cout << std::hex << std::setfill('0');
  for (std::size_t i = 0; i < count; ++i) {
    if (i % 16 == 0) {
      std::cout << "0x" << std::setw(4) << (startAddr + i) << ": ";
    }

    std::uint8_t byte =
        bus_.readMemory(static_cast<std::uint16_t>(startAddr + i));
    std::cout << std::setw(2) << (int)byte << " ";

    if ((i + 1) % 16 == 0) {
      std::cout << "\n";
    }
  }
  if (count % 16 != 0) {
    std::cout << "\n";
  }
  std::cout << std::dec;
}

void CLIFrontPanel::cmdLoad(const std::vector<std::string> &args) {
  if (args.size() < 3) {
    std::cout << "Usage: l <file> <addr (hex)>\n";
    return;
  }

  std::uint16_t addr;
  if (std::sscanf(args[2].c_str(), "%hx", &addr) != 1) {
    std::cout << "Invalid address: " << args[2] << "\n";
    return;
  }

  std::FILE *file = std::fopen(args[1].c_str(), "rb");
  if (!file) {
    std::cout << "Cannot open file: " << args[1] << "\n";
    return;
  }

  std::fseek(file, 0, SEEK_END);
  const long size = std::ftell(file);
  std::fseek(file, 0, SEEK_SET);

  if (size <= 0) {
    std::cout << "File is empty: " << args[1] << "\n";
    std::fclose(file);
    return;
  }

  std::vector<std::uint8_t> buffer(size);
  if (std::fread(buffer.data(), 1, size, file) !=
      static_cast<std::size_t>(size)) {
    std::cout << "Error reading file: " << args[1] << "\n";
    std::fclose(file);
    return;
  }

  std::fclose(file);

  // Load bytes into memory via bus
  for (long i = 0; i < size; ++i) {
    const auto writeAddr = static_cast<std::uint16_t>(addr + i);
    bus_.writeMemory(writeAddr, buffer[i]);
  }

  std::cout << "Loaded " << size << " bytes at 0x" << std::hex
            << std::setfill('0') << std::setw(4) << addr << std::dec << "\n";
}

void CLIFrontPanel::cmdQuit(const std::vector<std::string> &args) {
  (void)args;
  running_ = false;
  std::cout << "Quitting...\n";
}

} // namespace altair
