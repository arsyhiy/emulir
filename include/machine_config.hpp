#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace altair {

struct MachineConfig {
  std::size_t slotCount{8};
  std::uint64_t clockFrequency{2'000'000};

  std::size_t ramSlot{0};
  std::uint16_t ramBase{0x0000};
  std::size_t ramSize{256};

  bool installROM{false};
  std::size_t romSlot{2};
  std::uint16_t romBase{0x0000};
  std::size_t romSize{0};
  std::string romPath;

  bool installUART{true};
  std::size_t uartSlot{1};
  bool mits88SIO{false};
  std::uint8_t uartBasePort{0x50};

  bool installDisk{false};
  std::size_t diskSlot{3};
  std::string diskPath;
  std::string disk1Path;

  bool frontPanel{true};
};

} // namespace altair

// #pragma once
//
// #include <cstddef>
// #include <cstdint>
// #include <string>
//
// namespace altair {
//
// struct MachineConfig {
//   std::size_t slotCount{8};
//   std::uint64_t clockFrequency{2'000'000};
//
//   std::size_t ramSlot{0};
//   std::uint16_t ramBase{0x0000};
//   std::size_t ramSize{256};
//
//   bool installROM{false};
//   std::size_t romSlot{2};
//   std::uint16_t romBase{0x0000};
//   std::size_t romSize{0};
//   std::string romPath;
//
//   bool installUART{true};
//   std::size_t uartSlot{1};
//   bool mits88SIO{false};
//   std::uint8_t uartBasePort{0x50};
//   bool installBurconDisk{false};
//   std::size_t burconDiskSlot{3};
//   std::string burconDiskPath;
//   bool installAltairDisk{false};
//   std::size_t altairDiskSlot{4};
//   std::string altairDiskPath;
//   std::string altairDisk1Path;
//   bool frontPanel{true};
// };
//
// } // namespace altair
