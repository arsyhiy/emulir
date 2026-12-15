#include "machine/cards/altair_disk_card.hpp"

#include <array>
#include <cassert>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <vector>

namespace {
using altair::s100::AltairDiskCard;

void createImage(const std::filesystem::path& path, std::uint8_t fill) {
    std::vector<std::uint8_t> bytes(AltairDiskCard::ImageSize + 19, fill);
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    assert(output);
    output.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    assert(output);
}

std::array<std::uint8_t, AltairDiskCard::SectorSize> readFirstSector(const std::filesystem::path& path) {
    std::array<std::uint8_t, AltairDiskCard::SectorSize> sector{};
    std::ifstream input(path, std::ios::binary);
    assert(input);
    input.read(reinterpret_cast<char*>(sector.data()), static_cast<std::streamsize>(sector.size()));
    assert(input.gcount() == static_cast<std::streamsize>(sector.size()));
    return sector;
}
}

int main() {
    const auto root = std::filesystem::temp_directory_path();
    const auto imageA = root / "altair_disk_a_test.img";
    const auto imageB = root / "altair_disk_b_test.img";
    createImage(imageA, 0xA1);
    createImage(imageB, 0xB2);

    {
        AltairDiskCard card(imageA, imageB);
        card.output(0x08, 0x01); // Select drive B.
        assert((card.input(0x08) & 0x40) == 0); // Track-zero is active low.
        card.output(0x09, 0x04); // Load head.
        assert(card.input(0x09) == 0xC0); // Select sector zero.
        for (std::size_t i = 0; i < AltairDiskCard::SectorSize; ++i) {
            assert(card.input(0x0A) == 0xB2);
        }
        card.output(0x08, 0x00); // Switch to drive A.
        card.output(0x09, 0x04);
        assert(card.input(0x09) == 0xC0);
        for (std::size_t i = 0; i < AltairDiskCard::SectorSize; ++i) {
            assert(card.input(0x0A) == 0xA1);
        }
        card.output(0x08, 0x01); // Return to drive B; track state is independent.
        card.output(0x09, 0x04);
        assert(card.input(0x09) == 0xC0);
        assert(card.input(0x0A) == 0xB2);

        card.output(0x09, 0x80); // Start a sector write.
        for (std::size_t i = 0; i < AltairDiskCard::SectorSize; ++i) {
            card.output(0x0A, static_cast<std::uint8_t>(i ^ 0x5A));
        }
        // Flush pending partial-sector data by moving to another drive.
        card.output(0x08, 0x00);
    }

    const auto writtenB = readFirstSector(imageB);
    const auto unchangedA = readFirstSector(imageA);
    for (std::size_t i = 0; i < writtenB.size(); ++i) {
        assert(writtenB[i] == static_cast<std::uint8_t>(i ^ 0x5A));
        assert(unchangedA[i] == 0xA1);
    }

    for (const auto& path : {imageA, imageB}) {
        std::filesystem::remove(path);
    }
    return 0;
}
