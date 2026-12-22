#include "burcon_dcd.hpp"

#include <stdexcept>
#include <string>

namespace altair::s100 {
namespace {
constexpr std::uint8_t StatusSelected = 0x01;
constexpr std::uint8_t StatusReady = 0x02;
constexpr std::uint8_t StatusError = 0x04;
}

BurconDCDCard::BurconDCDCard(const std::filesystem::path& imagePath)
    : image_(imagePath, std::ios::in | std::ios::out | std::ios::binary) {
    if (!image_) {
        throw std::runtime_error("Unable to open Burcon disk image: " + imagePath.string());
    }
    image_.seekg(0, std::ios::end);
    const auto length = static_cast<std::streamoff>(image_.tellg());
    if (length < 0 || static_cast<std::uintmax_t>(length) < ImageSize) {
        throw std::runtime_error("Burcon disk image is smaller than the 77x32x137-byte geometry");
    }
    reset();
}

bool BurconDCDCard::selectsIO(std::uint8_t port) const noexcept {
    return port == 0x08 || port == 0x09 || port == 0x0A;
}

std::uint8_t BurconDCDCard::input(std::uint8_t port) {
    if (port == 0x08) {
        return readStatus();
    }
    if (port == 0x09) {
        if (!headLoaded_) {
            return 0x00;
        }
        // Approximate rotation by advancing one sector per position poll.
        sector_ = static_cast<std::uint8_t>(
            (sector_ + 1U) % SectorsPerTrack);
        dataIndex_ = 0;
        if (writeSequence_) {
            sectorLoaded_ = false;
        }
        return static_cast<std::uint8_t>(0xC0 | (sector_ << 1U));
    }
    if (port == 0x0A) {
        if (!selected_ || !headLoaded_ || writeSequence_ || ioError_) {
            return 0xFF;
        }
        if (!sectorLoaded_ && !loadSector()) {
            return 0xFF;
        }
        if (dataIndex_ >= SectorSize) {
            return 0xFF;
        }
        return sectorBuffer_[dataIndex_++];
    }
    return 0xFF;
}

void BurconDCDCard::output(std::uint8_t port, std::uint8_t value) {
    if (port == 0x08) {
        if ((value & 0x80) == 0) {
            selected_ = true;
            sector_ = 0xFF;
            dataIndex_ = 0;
            sectorLoaded_ = false;
            ioError_ = false;
        } else {
            selected_ = false;
            headLoaded_ = false;
            writeSequence_ = false;
            sectorLoaded_ = false;
            dataIndex_ = 0;
        }
        return;
    }
    if (port == 0x0A) {
        if (!selected_ || !headLoaded_ || !writeSequence_ || ioError_) {
            return;
        }
        if (!sectorLoaded_) {
            sectorBuffer_.fill(0);
            sectorLoaded_ = true;
            dataIndex_ = 0;
        }
        if (dataIndex_ >= SectorSize) {
            return;
        }
        sectorBuffer_[dataIndex_++] = value;
        if (dataIndex_ == SectorSize) {
            (void)storeSector();
        }
        return;
    }
    if (port != 0x09 || !selected_) {
        return;
    }

    if ((value & 0x01) != 0 && track_ + 1U < TrackCount) {
        ++track_;
        sectorLoaded_ = false;
    }
    if ((value & 0x02) != 0 && track_ > 0) {
        --track_;
        sectorLoaded_ = false;
    }
    if ((value & 0x04) != 0) {
        headLoaded_ = true;
    }
    if ((value & 0x08) != 0) {
        headLoaded_ = false;
        sectorLoaded_ = false;
        dataIndex_ = 0;
    }
    const bool beginWrite = (value & 0x80) != 0;
    if (beginWrite != writeSequence_) {
        writeSequence_ = beginWrite;
        sectorLoaded_ = false;
        dataIndex_ = 0;
    }
}

void BurconDCDCard::reset() {
    track_ = 0;
    sector_ = 0xFF;
    dataIndex_ = 0;
    selected_ = false;
    headLoaded_ = false;
    writeSequence_ = false;
    sectorLoaded_ = false;
    ioError_ = false;
}

std::size_t BurconDCDCard::sectorOffset() const noexcept {
    return (static_cast<std::size_t>(track_) * SectorsPerTrack + sector_) * SectorSize;
}

bool BurconDCDCard::loadSector() {
    image_.clear();
    image_.seekg(static_cast<std::streamoff>(sectorOffset()), std::ios::beg);
    image_.read(reinterpret_cast<char*>(sectorBuffer_.data()), static_cast<std::streamsize>(SectorSize));
    if (image_.gcount() != static_cast<std::streamsize>(SectorSize)) {
        ioError_ = true;
        return false;
    }
    sectorLoaded_ = true;
    dataIndex_ = 0;
    return true;
}

bool BurconDCDCard::storeSector() {
    image_.clear();
    image_.seekp(static_cast<std::streamoff>(sectorOffset()), std::ios::beg);
    image_.write(reinterpret_cast<const char*>(sectorBuffer_.data()), static_cast<std::streamsize>(SectorSize));
    image_.flush();
    if (!image_) {
        ioError_ = true;
        return false;
    }
    return true;
}

void BurconDCDCard::advanceSector() noexcept {
    sector_ = static_cast<std::uint8_t>(sector_ + 1U);
    dataIndex_ = 0;
    sectorLoaded_ = false;
}

std::uint8_t BurconDCDCard::readStatus() const noexcept {
    // SIMH models logical status bits and returns their active-low bus value.
    std::uint8_t logicalStatus = 0;
    if (selected_) {
        logicalStatus |= 0x1A; // head movement allowed; controller enabled
        if (track_ == 0) {
            logicalStatus |= 0x40; // track zero
        }
    }
    if (headLoaded_) {
        logicalStatus |= 0x84; // head loaded and read-data available
    }
    if (writeSequence_) {
        logicalStatus |= 0x01; // write circuit busy
    }
    if (ioError_) {
        logicalStatus |= 0x02;
    }
    return static_cast<std::uint8_t>(~logicalStatus);
}

} // namespace altair::s100
