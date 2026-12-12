#include "machine/cards/burcon_dcd.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <vector>

int main() {
    using altair::s100::BurconDCDCard;
    const auto path = std::filesystem::temp_directory_path() / "burcon_dcd_test.img";
    const std::size_t tailSize = 23;
    std::vector<std::uint8_t> image(BurconDCDCard::ImageSize + tailSize, 0xE7);
    std::array<std::uint8_t, BurconDCDCard::SectorSize> bootSector{};
    for (std::size_t i = 0; i < bootSector.size(); ++i) {
        bootSector[i] = static_cast<std::uint8_t>((i * 37U + 11U) & 0xFFU);
    }
    std::copy(bootSector.begin(), bootSector.end(), image.begin());
    {
        std::ofstream output(path, std::ios::binary | std::ios::trunc);
        assert(output);
        output.write(reinterpret_cast<const char*>(image.data()), static_cast<std::streamsize>(image.size()));
        assert(output);
    }

    {
        BurconDCDCard card(path);
        assert(card.selectsIO(0x08) && card.selectsIO(0x09) && card.selectsIO(0x0A));
        assert(!card.selectsIO(0x07) && !card.selectsIO(0x0B));
        assert(card.input(0x08) == 0xFF);

        card.output(0x08, 0x00); // Select boot drive 0.
        assert(card.input(0x08) == 0xA5); // Selected, head unloaded, track 0.
        card.output(0x09, 0x04); // Load head for reading.
        assert(card.input(0x09) == 0xC0); // First poll selects sector 0.
        assert(card.input(0x08) == 0x21); // Head loaded and read-data available.
        for (const auto expected : bootSector) {
            assert(card.input(0x0A) == expected);
        }

        std::array<std::uint8_t, BurconDCDCard::SectorSize> replacement{};
        for (std::size_t i = 0; i < replacement.size(); ++i) {
            replacement[i] = static_cast<std::uint8_t>(0xA5U ^ i);
        }
        card.output(0x08, 0x00);
        card.output(0x09, 0x04);
        assert(card.input(0x09) == 0xC0); // Controller starts at sector 0.
        card.output(0x09, 0x80); // Enable writing after sector position.
        for (const auto byte : replacement) {
            card.output(0x0A, byte);
        }
    }

    {
        BurconDCDCard card(path);
        card.output(0x08, 0x00);
        card.output(0x09, 0x04);
        assert(card.input(0x09) == 0xC0);
        for (std::size_t i = 0; i < BurconDCDCard::SectorSize; ++i) {
            assert(card.input(0x0A) == static_cast<std::uint8_t>(0xA5U ^ i));
        }
    }

    {
        std::ifstream input(path, std::ios::binary);
        input.seekg(static_cast<std::streamoff>(BurconDCDCard::ImageSize));
        std::array<std::uint8_t, tailSize> tail{};
        input.read(reinterpret_cast<char*>(tail.data()), static_cast<std::streamsize>(tail.size()));
        assert(input.gcount() == static_cast<std::streamsize>(tail.size()));
        for (const auto byte : tail) {
            assert(byte == 0xE7);
        }
    }
    std::filesystem::remove(path);
    return 0;
}
