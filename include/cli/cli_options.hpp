#pragma once

#include <string>

namespace altair {

struct Options {
  bool basicMode = false;
  std::string profileName;
  std::string imagePath;
  std::string burconDiskPath;
  // std::string altairDiskPath;
  // std::string altairDisk1Path;
  std::string diskApath;
  std::string diskBpath;
};

void printUsage(const char *executable);

// Бросает std::invalid_argument на неизвестный аргумент.
// На --help / -h печатает usage и вызывает std::exit(0).
Options parseArguments(int argc, char *argv[]);

} // namespace altair
