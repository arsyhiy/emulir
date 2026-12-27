#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>

#include "s100/s100_cards.hpp"

namespace altair::s100 {

class DiskCard final : public IOCard {
public:
  static constexpr std::size_t DriveCount = 2;
  static constexpr std::size_t TrackCount = 77;
  static constexpr std::size_t SectorsPerTrack = 32;
  static constexpr std::size_t SectorSize = 137;

  static constexpr std::size_t ImageSize =
      TrackCount * SectorsPerTrack * SectorSize;

  explicit DiskCard(const std::filesystem::path &imagePath,
                    const std::filesystem::path &secondImagePath = {});

  ~DiskCard() override = default;

  DiskCard(const DiskCard &) = delete;
  DiskCard &operator=(const DiskCard &) = delete;

  [[nodiscard]] bool selectsIO(std::uint8_t port) const noexcept override;

  [[nodiscard]] std::uint8_t input(std::uint8_t port) override;

  void output(std::uint8_t port, std::uint8_t value) override;

  void reset() override;

private:
  static constexpr std::uint8_t PortSelect = 0x08;
  static constexpr std::uint8_t PortControl = 0x09;
  static constexpr std::uint8_t PortData = 0x0A;

  struct Drive {
    std::fstream image;
    std::array<std::uint8_t, SectorSize> buffer{};

    std::uint8_t track{0};
    std::uint8_t sector{0xFF};
    std::size_t dataIndex{0};

    bool selected{false};
    bool headLoaded{false};
    bool writeSequence{false};
    bool sectorLoaded{false};
    bool ioError{false};
  };

  std::array<Drive, DriveCount> drives_{};

  std::uint8_t selectedDrive_{0};

  [[nodiscard]] Drive &currentDrive() noexcept;
  [[nodiscard]] const Drive &currentDrive() const noexcept;

  [[nodiscard]] std::size_t sectorOffset(const Drive &drive) const noexcept;

  [[nodiscard]] bool loadSector(Drive &drive);
  [[nodiscard]] bool storeSector(Drive &drive);

  void advanceSector(Drive &drive) noexcept;

  [[nodiscard]] std::uint8_t readStatus() const noexcept;
};

} // namespace altair::s100
