#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>

#include "../s100/s100_card.hpp"

namespace altair::s100 {

// Single-drive MITS 88-DISK-compatible controller for raw Burcon disk images.
class BurconDCDCard final : public IOCard {
public:
    static constexpr std::size_t TrackCount = 77;
    static constexpr std::size_t SectorsPerTrack = 32;
    static constexpr std::size_t SectorSize = 137;
    static constexpr std::size_t ImageSize = TrackCount * SectorsPerTrack * SectorSize;

    explicit BurconDCDCard(const std::filesystem::path& imagePath);
    ~BurconDCDCard() override = default;

    BurconDCDCard(const BurconDCDCard&) = delete;
    BurconDCDCard& operator=(const BurconDCDCard&) = delete;

    [[nodiscard]] bool selectsIO(std::uint8_t port) const noexcept override;
    [[nodiscard]] std::uint8_t input(std::uint8_t port) override;
    void output(std::uint8_t port, std::uint8_t value) override;
    void reset() override;

private:
    [[nodiscard]] std::size_t sectorOffset() const noexcept;
    [[nodiscard]] bool loadSector();
    [[nodiscard]] bool storeSector();
    void advanceSector() noexcept;
    [[nodiscard]] std::uint8_t readStatus() const noexcept;

    std::fstream image_;
    std::array<std::uint8_t, SectorSize> sectorBuffer_{};
    std::uint8_t track_{0};
    std::uint8_t sector_{0};
    std::size_t dataIndex_{0};
    bool selected_{false};
    bool headLoaded_{false};
    bool writeSequence_{false};
    bool sectorLoaded_{false};
    bool ioError_{false};
};

} // namespace altair::s100
