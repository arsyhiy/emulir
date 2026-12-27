#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>

#include "s100/s100_cards.hpp"

namespace altair::s100 {

class AltairDiskCard final : public IOCard {
public:
  // this 4  varibalse describing 8 inch floppy disk size
  static constexpr std::size_t TrackCount = 77;
  static constexpr std::size_t SectorsPerTrack = 32;
  static constexpr std::size_t SectorSize = 137;
  static constexpr std::size_t ImageSize =
      TrackCount * SectorsPerTrack * SectorSize;

  // for now AltairDiskCard is limited  by two disk drive, e.q A: B:
  explicit AltairDiskCard(const std::filesystem::path &imagePath,
                          const std::filesystem::path &secondImagePath = {});

  [[nodiscard]] bool selectsIO(std::uint8_t port) const noexcept override;
  [[nodiscard]] std::uint8_t input(std::uint8_t port) override;
  void output(std::uint8_t port, std::uint8_t value) override;
  void reset() override;

private:
  [[nodiscard]] std::fstream *selectedImage() noexcept;
  [[nodiscard]] const std::fstream *selectedImage() const noexcept;
  [[nodiscard]] std::uint8_t readStatus() const noexcept;
  [[nodiscard]] std::size_t sectorOffset() const noexcept;
  void flushSector();
  void loadSector();

  std::fstream image_;
  std::fstream secondImage_;
  std::array<std::uint8_t, SectorSize + 1> buffer_{};
  std::array<std::uint8_t, 9> tracks_{};
  std::array<std::uint8_t, 9> sectors_{};
  std::array<std::uint8_t, 9> byteIndices_{};
  std::uint8_t drive_{0};
  std::array<std::uint8_t, 9> flags_{};
  bool writeDirty_{false};
};
} // namespace altair::s100
