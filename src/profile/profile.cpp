#include "profile.hpp"

#include "altair.hpp"
#include "altair_boot_rom.hpp"
#include "cards/altair_disk_card.hpp"
#include "image_louder.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <string_view>

namespace altair {
namespace {

constexpr std::size_t kBurconBootstrapSize = 0x100;
constexpr std::uint16_t kBurconLoadAddress = 0xFF00;
constexpr std::uint16_t kAltairCpmStartAddress = 0xFF00;
constexpr const char *kBurconBootstrapPath = "burcon/dbl.bin";
constexpr std::string_view kBasic40Marker = "4K BASIC 4.0";

bool hasBasic40Marker(const std::vector<std::uint8_t> &image) {
  return std::search(image.begin(), image.end(), kBasic40Marker.begin(),
                     kBasic40Marker.end()) != image.end();
}

void validateOptions(const Options &options) {
  if (!options.profileName.empty() && options.profileName != "legacy" &&
      options.profileName != "basic-4k" && options.profileName != "basic-8k" &&
      options.profileName != "burcon-cpm" &&
      options.profileName != "altair-cpm") {
    throw std::invalid_argument("unknown profile: " + options.profileName);
  }

  if (!options.altairDisk1Path.empty() && options.altairDiskPath.empty()) {
    throw std::invalid_argument("--altair-disk1 requires --altair-cpm");
  }

  if (!options.profileName.empty() && options.profileName == "legacy" &&
      (!options.imagePath.empty() || !options.burconDiskPath.empty() ||
       !options.altairDiskPath.empty() || options.basicMode)) {
    throw std::invalid_argument(
        "legacy profile cannot be combined with boot options");
  }

  if (!options.profileName.empty() &&
      (options.profileName == "burcon-cpm" ||
       options.profileName == "altair-cpm") &&
      (!options.imagePath.empty() || options.basicMode)) {
    throw std::invalid_argument(
        "disk profile cannot be combined with BASIC options");
  }
}

void validateDiskImage(const std::string &path) {
  if (std::filesystem::file_size(path) < s100::DiskCard::ImageSize) {
    throw std::runtime_error(
        "Disk image is smaller than the 77x32x137-byte geometry: " + path);
  }
}

std::filesystem::path copyDiskImage(const std::string &source,
                                    const char *name) {
  const auto sourcePath = std::filesystem::path(source);
  const auto target =
      std::filesystem::temp_directory_path() /
      (std::string("emulir-") + name + "-" + sourcePath.filename().string());

  std::filesystem::copy_file(sourcePath, target,
                             std::filesystem::copy_options::overwrite_existing);

  return target;
}

Profile makeBurconProfile(const Options &options) {
  Profile profile;
  profile.kind = ProfileKind::BurconCpm;
  profile.label = "Burcon CP/M bootstrap";
  profile.image = loadImage(kBurconBootstrapPath);

  if (profile.image.size() != kBurconBootstrapSize) {
    throw std::runtime_error("Burcon bootstrap must be exactly 256 bytes");
  }

  profile.loadAddress = kBurconLoadAddress;
  profile.startAddress = kBurconLoadAddress;
  profile.senseSwitches = 0x00;

  const auto disk = copyDiskImage(options.burconDiskPath, "burcon");
  profile.displayImagePath = disk.string();

  auto &config = profile.config;
  config.ramBase = 0x0000;
  config.ramSize = 0x10000;
  config.uartBasePort = 0x10;
  config.installDisk = true;
  config.diskPath = disk.string();

  return profile;
}

Profile makeAltairCpmProfile(const Options &options) {
  Profile profile;
  profile.kind = ProfileKind::AltairCpm;
  profile.label = "Altair 88-DISK ROM CP/M";

  validateDiskImage(options.altairDiskPath);

  if (!options.altairDisk1Path.empty()) {
    validateDiskImage(options.altairDisk1Path);
  }

  profile.startAddress = kAltairCpmStartAddress;
  profile.senseSwitches = 0x00;

  const auto disk = copyDiskImage(options.altairDiskPath, "altair-a");
  profile.displayImagePath = disk.string();

  auto &config = profile.config;
  config.ramBase = 0x0000;
  config.ramSize = 0x10000;
  config.uartBasePort = 0x10;
  config.installDisk = true;
  config.diskPath = disk.string();

  if (!options.altairDisk1Path.empty()) {
    config.disk1Path =
        copyDiskImage(options.altairDisk1Path, "altair-b").string();
  }

  return profile;
}

Profile makeBasicProfile(const Options &options, bool eightK) {
  Profile profile;
  profile.kind = eightK ? ProfileKind::Basic8k : ProfileKind::Basic4k;
  profile.label = eightK ? "Altair BASIC 8K" : "Altair BASIC 4K";

  if (!options.imagePath.empty()) {
    profile.image = loadImage(options.imagePath);
    const bool detected4k = hasBasic40Marker(profile.image);

    if (detected4k == eightK) {
      throw std::invalid_argument(
          "BASIC image does not match the selected profile");
    }
  }

  profile.loadAddress = 0x0000;
  profile.startAddress = 0x0000;
  profile.senseSwitches = eightK ? 0x38 : 0x00;
  profile.displayImagePath = options.imagePath;

  auto &config = profile.config;
  config.ramBase = 0x0000;
  config.ramSize = eightK ? 0x2000 : 0x1000;
  config.mits88SIO = !eightK;
  config.uartBasePort = eightK ? 0x10 : 0x00;

  return profile;
}

Profile makeLegacyProfile() {
  Profile profile;
  profile.kind = ProfileKind::LegacyFirmware;
  profile.label = "Legacy firmware";
  profile.senseSwitches = 0xFF;

  auto &config = profile.config;
  config.ramBase = 0x3000;
  config.ramSize = 0xD000;
  config.installROM = true;
  config.romSlot = 2;
  config.romBase = 0x0000;
  config.romSize = 0x1000;
  config.romPath = "build/basic.rom";

  return profile;
}

} // namespace

Profile makeProfile(const Options &options) {
  validateOptions(options);

  if (options.profileName == "burcon-cpm" || !options.burconDiskPath.empty()) {
    return makeBurconProfile(options);
  }

  if (options.profileName == "altair-cpm" || !options.altairDiskPath.empty()) {
    return makeAltairCpmProfile(options);
  }

  if (options.profileName == "basic-8k") {
    return makeBasicProfile(options, true);
  }

  if (options.profileName == "basic-4k" || options.basicMode ||
      !options.imagePath.empty()) {
    return makeBasicProfile(options, false);
  }

  return makeLegacyProfile();
}

void applyProfile(Machine &machine, const Profile &profile) {
  if (profile.image.size() > 0x10000ULL - profile.loadAddress) {
    throw std::runtime_error("profile image exceeds 64 KiB address space");
  }

  machine.bus().setSenseSwitches(profile.senseSwitches);

  for (std::size_t i = 0; i < profile.image.size(); ++i) {
    machine.bus().writeMemory(
        static_cast<std::uint16_t>(profile.loadAddress + i), profile.image[i]);
  }

  if (profile.kind == ProfileKind::AltairCpm) {
    auto *card = machine.bus().cardInSlot(profile.config.diskSlot);

    if (dynamic_cast<s100::DiskCard *>(card) == nullptr) {
      throw std::runtime_error(
          "AltairCpm profile requires DiskCard in configured slot");
    }

    for (std::size_t i = 0; i < AltairBootRom.size(); ++i) {
      machine.bus().writeMemory(static_cast<std::uint16_t>(0xFF00U + i),
                                AltairBootRom[i]);
    }
  }
}

} // namespace altair

// #include "profile.hpp"
//
// #include "altair.hpp"
// #include "altair_boot_rom.hpp"
// #include "altair_disk_card.hpp"
// #include "image_louder.hpp"
// #include <algorithm>
// #include <cstddef>
// #include <cstdint>
// #include <filesystem>
// #include <stdexcept>
// #include <string>
// #include <string_view>
//
// namespace altair {
// namespace {
//
// constexpr std::size_t kBurconBootstrapSize = 0x100;
// constexpr std::uint16_t kBurconLoadAddress = 0xFF00;
// constexpr std::uint16_t kAltairCpmStartAddress = 0xFF00;
// constexpr const char* kBurconBootstrapPath = "burcon/dbl.bin";
// constexpr std::string_view kBasic40Marker = "4K BASIC 4.0";
//
// bool hasBasic40Marker(const std::vector<std::uint8_t>& image) {
//   return std::search(image.begin(), image.end(), kBasic40Marker.begin(),
//                      kBasic40Marker.end()) != image.end();
// }
//
// void validateOptions(const Options& options) {
//   if (!options.profileName.empty() && options.profileName != "legacy" &&
//       options.profileName != "basic-4k" && options.profileName != "basic-8k"
//       && options.profileName != "burcon-cpm" && options.profileName !=
//       "altair-cpm") {
//     throw std::invalid_argument("unknown profile: " + options.profileName);
//   }
//   if (!options.altairDisk1Path.empty() && options.altairDiskPath.empty()) {
//     throw std::invalid_argument("--altair-disk1 requires --altair-cpm");
//   }
//   if (!options.profileName.empty() && options.profileName == "legacy" &&
//       (!options.imagePath.empty() || !options.burconDiskPath.empty() ||
//        !options.altairDiskPath.empty() || options.basicMode)) {
//     throw std::invalid_argument("legacy profile cannot be combined with boot
//     options");
//   }
//   if (!options.profileName.empty() &&
//       (options.profileName == "burcon-cpm" || options.profileName ==
//       "altair-cpm") &&
//       (!options.imagePath.empty() || options.basicMode)) {
//     throw std::invalid_argument("disk profile cannot be combined with BASIC
//     options");
//   }
// }
//
// void validateAltairDiskImage(const std::string& path) {
//   if (std::filesystem::file_size(path) < s100::AltairDiskCard::ImageSize) {
//     throw std::runtime_error(
//         "Altair disk image is smaller than the 77x32x137-byte geometry: " +
//         path);
//   }
// }
//
// std::filesystem::path copyDiskImage(const std::string& source, const char*
// name) {
//   const auto sourcePath = std::filesystem::path(source);
//   const auto target = std::filesystem::temp_directory_path() /
//                       (std::string("emulir-") + name + "-" +
//                        sourcePath.filename().string());
//   std::filesystem::copy_file(sourcePath, target,
//                              std::filesystem::copy_options::overwrite_existing);
//   return target;
// }
//
// Profile makeBurconProfile(const Options& options) {
//   Profile profile;
//   profile.kind = ProfileKind::BurconCpm;
//   profile.label = "Burcon CP/M bootstrap";
//   profile.image = loadImage(kBurconBootstrapPath);
//   if (profile.image.size() != kBurconBootstrapSize) {
//     throw std::runtime_error("Burcon bootstrap must be exactly 256 bytes");
//   }
//   profile.loadAddress = kBurconLoadAddress;
//   profile.startAddress = kBurconLoadAddress;
//   profile.senseSwitches = 0x00;
//   const auto disk = copyDiskImage(options.burconDiskPath, "burcon");
//   profile.displayImagePath = disk.string();
//   auto& config = profile.config;
//   config.ramBase = 0x0000;
//   config.ramSize = 0x10000;
//   config.uartBasePort = 0x10;
//   config.installBurconDisk = true;
//   config.burconDiskPath = disk.string();
//   return profile;
// }
//
// Profile makeAltairCpmProfile(const Options& options) {
//   Profile profile;
//   profile.kind = ProfileKind::AltairCpm;
//   profile.label = "Altair 88-DISK ROM CP/M";
//   validateAltairDiskImage(options.altairDiskPath);
//   if (!options.altairDisk1Path.empty()) {
//     validateAltairDiskImage(options.altairDisk1Path);
//   }
//   profile.startAddress = kAltairCpmStartAddress;
//   profile.senseSwitches = 0x00;
//   const auto disk = copyDiskImage(options.altairDiskPath, "altair-a");
//   profile.displayImagePath = disk.string();
//   auto& config = profile.config;
//   config.ramBase = 0x0000;
//   config.ramSize = 0x10000;
//   config.uartBasePort = 0x10;
//   config.installAltairDisk = true;
//   config.altairDiskPath = disk.string();
//   if (!options.altairDisk1Path.empty()) {
//     config.altairDisk1Path = copyDiskImage(options.altairDisk1Path,
//     "altair-b").string();
//   }
//   return profile;
// }
//
// Profile makeBasicProfile(const Options& options, bool eightK) {
//   Profile profile;
//   profile.kind = eightK ? ProfileKind::Basic8k : ProfileKind::Basic4k;
//   profile.label = eightK ? "Altair BASIC 8K" : "Altair BASIC 4K";
//   if (!options.imagePath.empty()) {
//     profile.image = loadImage(options.imagePath);
//     const bool detected4k = hasBasic40Marker(profile.image);
//     if (detected4k == eightK) {
//       throw std::invalid_argument("BASIC image does not match the selected
//       profile");
//     }
//   }
//   profile.loadAddress = 0x0000;
//   profile.startAddress = 0x0000;
//   profile.senseSwitches = eightK ? 0x38 : 0x00;
//   profile.displayImagePath = options.imagePath;
//   auto& config = profile.config;
//   config.ramBase = 0x0000;
//   config.ramSize = eightK ? 0x2000 : 0x1000;
//   config.mits88SIO = !eightK;
//   config.uartBasePort = eightK ? 0x10 : 0x00;
//   return profile;
// }
//
// Profile makeLegacyProfile() {
//   Profile profile;
//   profile.kind = ProfileKind::LegacyFirmware;
//   profile.label = "Legacy firmware";
//   profile.senseSwitches = 0xFF;
//   auto& config = profile.config;
//   config.ramBase = 0x3000;
//   config.ramSize = 0xD000;
//   config.installROM = true;
//   config.romSlot = 2;
//   config.romBase = 0x0000;
//   config.romSize = 0x1000;
//   config.romPath = "build/basic.rom";
//   return profile;
// }
//
// } // namespace
//
// Profile makeProfile(const Options& options) {
//   validateOptions(options);
//   if (options.profileName == "burcon-cpm" || !options.burconDiskPath.empty())
//   {
//     return makeBurconProfile(options);
//   }
//   if (options.profileName == "altair-cpm" || !options.altairDiskPath.empty())
//   {
//     return makeAltairCpmProfile(options);
//   }
//   if (options.profileName == "basic-8k") {
//     return makeBasicProfile(options, true);
//   }
//   if (options.profileName == "basic-4k" || options.basicMode ||
//   !options.imagePath.empty()) {
//     return makeBasicProfile(options, false);
//   }
//   return makeLegacyProfile();
// }
//
// void applyProfile(Machine& machine, const Profile& profile) {
//   if (profile.image.size() > 0x10000ULL - profile.loadAddress) {
//     throw std::runtime_error("profile image exceeds 64 KiB address space");
//   }
//   machine.bus().setSenseSwitches(profile.senseSwitches);
//   for (std::size_t i = 0; i < profile.image.size(); ++i) {
//     machine.bus().writeMemory(static_cast<std::uint16_t>(profile.loadAddress
//     + i),
//                               profile.image[i]);
//   }
//   if (profile.kind == ProfileKind::AltairCpm) {
//     auto* card = machine.bus().cardInSlot(profile.config.altairDiskSlot);
//     if (dynamic_cast<s100::AltairDiskCard*>(card) == nullptr) {
//       throw std::runtime_error(
//           "AltairCpm profile requires AltairDiskCard in configured slot");
//     }
//     for (std::size_t i = 0; i < AltairBootRom.size(); ++i) {
//       machine.bus().writeMemory(static_cast<std::uint16_t>(0xFF00U + i),
//                                 AltairBootRom[i]);
//     }
//   }
// }
//
// } // namespace altair
