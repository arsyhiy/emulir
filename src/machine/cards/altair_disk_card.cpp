#include "altair_disk_card.hpp"

#include <stdexcept>

namespace altair::s100 {
namespace {
constexpr std::uint8_t DiskSelect = 0x08;
constexpr std::uint8_t DiskControl = 0x09;
constexpr std::uint8_t DiskData = 0x0A;
constexpr std::uint8_t TrackZero = 0x40;
constexpr std::uint8_t HeadLoaded = 0x04;
constexpr std::uint8_t WriteEnabled = 0x01;
constexpr std::uint8_t ReadAvailable = 0x80;
}

AltairDiskCard::AltairDiskCard(const std::filesystem::path& imagePath)
    : image_(imagePath, std::ios::in | std::ios::out | std::ios::binary) {
    if (!image_) {
        throw std::runtime_error("Unable to open Altair disk image: " + imagePath.string());
    }
    image_.seekg(0, std::ios::end);
    const auto length = static_cast<std::streamoff>(image_.tellg());
    if (length < 0 || static_cast<std::uintmax_t>(length) < ImageSize) {
        throw std::runtime_error("Altair disk image is smaller than the 77x32x137-byte geometry");
    }
    reset();
}

bool AltairDiskCard::selectsIO(std::uint8_t port) const noexcept {
    return port == DiskSelect || port == DiskControl || port == DiskData;
}

std::uint8_t AltairDiskCard::input(std::uint8_t port) {
    if (port == DiskSelect) {
        return readStatus();
    }
    if (port == DiskControl) {
        if ((flags_ & HeadLoaded) == 0) {
            return 0;
        }
        flushSector();
        sector_ = static_cast<std::uint8_t>(sector_ + 1U);
        if (sector_ >= SectorsPerTrack) {
            sector_ = 0;
        }
        byteIndex_ = 0xFF;
        return static_cast<std::uint8_t>(0xC0 | (sector_ << 1U));
    }
    if (port == DiskData) {
        if (drive_ > 7) {
            return 0;
        }
        if (byteIndex_ < 138) {
            const auto index = byteIndex_++;
            return index < SectorSize ? buffer_[index] : 0xFF;
        }
        loadSector();
        byteIndex_ = 1;
        return buffer_[0];
    }
    return 0xFF;
}

void AltairDiskCard::output(std::uint8_t port, std::uint8_t value) {
    if (port == DiskSelect) {
        flushSector();
        drive_ = static_cast<std::uint8_t>(value & 0x0F);
        if ((value & 0x80) != 0) {
            flags_ = 0;
            sector_ = 0xFF;
            byteIndex_ = 0xFF;
            return;
        }
        flags_ = 0x1A;
        sector_ = 0xFF;
        byteIndex_ = 0xFF;
        if (track_ == 0) {
            flags_ |= TrackZero;
        }
        return;
    }
    if (port == DiskControl) {
        if (drive_ > 7) {
            return;
        }
        flushSector();
        if ((value & 0x01) != 0 && static_cast<std::size_t>(track_) + 1U < TrackCount) {
            ++track_;
            sector_ = 0xFF;
            byteIndex_ = 0xFF;
        }
        if ((value & 0x02) != 0) {
            if (track_ > 0) {
                --track_;
                sector_ = 0xFF;
                byteIndex_ = 0xFF;
            }
            if (track_ == 0) {
                flags_ |= TrackZero;
            }
        }
        if ((value & 0x04) != 0) {
            flags_ |= HeadLoaded | ReadAvailable;
        }
        if ((value & 0x08) != 0) {
            flags_ &= static_cast<std::uint8_t>(~(HeadLoaded | ReadAvailable));
            sector_ = 0xFF;
            byteIndex_ = 0xFF;
        }
        if ((value & 0x80) != 0) {
            byteIndex_ = 0;
            flags_ |= WriteEnabled;
        }
        return;
    }
    if (port == DiskData && drive_ <= 7 && (flags_ & WriteEnabled) != 0) {
        if (byteIndex_ > 136) {
            buffer_[byteIndex_] = value;
            writeDirty_ = true;
            return;
        }
        buffer_[byteIndex_++] = value;
        writeDirty_ = true;
        if (byteIndex_ == 138) {
            flushSector();
        }
    }
}

std::uint8_t AltairDiskCard::readStatus() const noexcept {
    std::uint8_t logicalStatus = 0;
    if (drive_ <= 7) {
        logicalStatus |= 0x1A;
        if (track_ == 0) {
            logicalStatus |= TrackZero;
        }
    }
    logicalStatus |= flags_ & static_cast<std::uint8_t>(HeadLoaded | ReadAvailable | WriteEnabled);
    return static_cast<std::uint8_t>(~logicalStatus);
}

void AltairDiskCard::reset() {
    flushSector();
    track_ = 0;
    sector_ = 0xFF;
    byteIndex_ = 0xFF;
    drive_ = 0;
    flags_ = 0;
}

std::size_t AltairDiskCard::sectorOffset() const noexcept {
    return (static_cast<std::size_t>(track_) * SectorsPerTrack + sector_) * SectorSize;
}

void AltairDiskCard::flushSector() {
    if (!writeDirty_ || drive_ > 7 || sector_ >= SectorsPerTrack) {
        writeDirty_ = false;
        return;
    }
    image_.clear();
    image_.seekp(static_cast<std::streamoff>(sectorOffset()), std::ios::beg);
    image_.write(reinterpret_cast<const char*>(buffer_.data()), static_cast<std::streamsize>(SectorSize));
    image_.flush();
    if (!image_) {
        throw std::runtime_error("Failed to write Altair disk sector");
    }
    writeDirty_ = false;
    flags_ &= static_cast<std::uint8_t>(~WriteEnabled);
    byteIndex_ = 0xFF;
}

void AltairDiskCard::loadSector() {
    if (drive_ > 7 || sector_ >= SectorsPerTrack) {
        buffer_.fill(0xFF);
        return;
    }
    image_.clear();
    image_.seekg(static_cast<std::streamoff>(sectorOffset()), std::ios::beg);
    image_.read(reinterpret_cast<char*>(buffer_.data()), static_cast<std::streamsize>(SectorSize));
    if (image_.gcount() != static_cast<std::streamsize>(SectorSize)) {
        throw std::runtime_error("Failed to read Altair disk sector");
    }
}

} // namespace altair::s100
