#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>

#include "../s100/s100_card.hpp"

namespace altair::s100 {

class AltairDiskCard final : public IOCard {
public:
    static constexpr std::size_t TrackCount = 77;
    static constexpr std::size_t SectorsPerTrack = 32;
    static constexpr std::size_t SectorSize = 137;
    static constexpr std::size_t ImageSize = TrackCount * SectorsPerTrack * SectorSize;

    explicit AltairDiskCard(const std::filesystem::path& imagePath);

    [[nodiscard]] bool selectsIO(std::uint8_t port) const noexcept override;
    [[nodiscard]] std::uint8_t input(std::uint8_t port) override;
    void output(std::uint8_t port, std::uint8_t value) override;
    void reset() override;

private:
    [[nodiscard]] std::uint8_t readStatus() const noexcept;
    [[nodiscard]] std::size_t sectorOffset() const noexcept;
    void flushSector();
    void loadSector();

    std::fstream image_;
    std::array<std::uint8_t, SectorSize + 1> buffer_{};
    std::uint8_t track_{0};
    std::uint8_t sector_{0xFF};
    std::uint8_t byteIndex_{0xFF};
    std::uint8_t drive_{0};
    std::uint8_t flags_{0};
    bool writeDirty_{false};
};

} // namespace altair::s100
