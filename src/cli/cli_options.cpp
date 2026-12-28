#include "cli/cli_options.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

namespace altair {

void printUsage(const char *executable) {
  std::cout
      << "Usage: " << executable << " [options]\n\n"
      << "Options:\n"
      << "  --profile <name>          "
         "legacy|basic-4k|basic-8k|burcon-cpm|altair-cpm\n"
      << "  --basic                   Start the basic-4k profile\n"
      << "  --bootwith <file>         Directly load a BASIC image at 0x0000\n"
      << "  --burcon <disk-image>     Boot the burcon-cpm profile\n"
      << "  --altair-cpm <disk-image> Boot the altair-cpm profile\n"
      << "  --altair-disk1 <image>    Attach drive B to --altair-cpm\n"
      << "  --help, -h                Show this help\n";
}

Options parseArguments(int argc, char *argv[]) {
  Options options;

  for (int i = 1; i < argc; ++i) {
    const std::string argument = argv[i];

    if (argument == "--help" || argument == "-h") {
      printUsage(argv[0]);
      std::exit(0);
    }
    // if (argument == "--profile") {
    //   if (i + 1 >= argc) {
    //     throw std::invalid_argument("--profile requires a profile name");
    //   }
    //   options.profileName = argv[++i];
    //   continue;
    // }
    // if (argument == "--basic") {
    //   options.basicMode = true;
    //   continue;
    // }

    // if (argument == "--burcon" || argument == "--altair-cpm" ||
    //     argument == "--altair-disk1" || argument == "--bootwith") {
    //   if (i + 1 >= argc) {
    //     throw std::invalid_argument(argument + " requires a path");
    //   }
    //   const std::string path = argv[++i];
    //   if (argument == "--burcon") {
    //     options.burconDiskPath = path;
    //   } else if (argument == "--altair-cpm") {
    //     options.altairDiskPath = path;
    //   } else if (argument == "--altair-disk1") {
    //     options.altairDisk1Path = path;
    //   } else {
    //     options.imagePath = path;
    //     options.basicMode = true;
    //   }
    //   continue;
    // }
    if (argument == "--cpm22") {
      if (i + 1 >= argc) {
        throw std::invalid_argument(argument + " requires a path");
      }
      const std::string path = argv[++i];
      if (argument == "--cpm22") {
        options.diskApath = path;
      } else if (argument == "--diskB") {
        options.diskBpath = path;
      }
      continue;
    }

    if (argument == "--custom") {
      // TODO: добавить кастомный режим который принимает  заранее не
      // определлный размер аргументов
      //  options.basicMode = true;
      continue;
    }

    // else{
    //   options.cleanmode = true;
    //   continue;
    // }

    throw std::invalid_argument("unknown argument: " + argument);
  }

  return options;
}

} // namespace altair
