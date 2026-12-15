#include "altair_disk_card.hpp"

#include <algorithm>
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

AltairDiskCard::AltairDiskCard(
    const std::filesystem::path& imagePath,
    const std::filesystem::path& secondImagePath)
    : image_(imagePath, std::ios::in | std::ios::out | std::ios::binary) {
    if (!image_) {
        throw std::runtime_error("Unable to open Altair disk image: " + imagePath.string());
    }
    auto validateImage = [](std::fstream& image, const std::filesystem::path& path) {
        image.seekg(0, std::ios::end);
        const auto length = static_cast<std::streamoff>(image.tellg());
        if (length < 0 || static_cast<std::uintmax_t>(length) < ImageSize) {
            throw std::runtime_error("Altair disk image is smaller than the 77x32x137-byte geometry: " + path.string());
        }
    };
    validateImage(image_, imagePath);
    if (!secondImagePath.empty()) {
        secondImage_.open(secondImagePath, std::ios::in | std::ios::out | std::ios::binary);
        if (!secondImage_) {
            throw std::runtime_error("Unable to open Altair drive B image: " + secondImagePath.string());
        }
        validateImage(secondImage_, secondImagePath);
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
        if ((flags_[drive_] & HeadLoaded) == 0) {
            return 0;
        }
        flushSector();
        sectors_[drive_] = static_cast<std::uint8_t>(sectors_[drive_] + 1U);
        if (sectors_[drive_] >= SectorsPerTrack) {
            sectors_[drive_] = 0;
        }
        byteIndices_[drive_] = 0xFF;
        return static_cast<std::uint8_t>(0xC0 | (sectors_[drive_] << 1U));
    }
    if (port == DiskData) {
        if (drive_ > 7 || selectedImage() == nullptr) {
            return 0;
        }
        if (byteIndices_[drive_] < 138) {
            const auto index = byteIndices_[drive_]++;
            return buffer_[index];
        }
        loadSector();
        byteIndices_[drive_] = 1;
        return buffer_[0];
    }
    return 0xFF;
}

void AltairDiskCard::output(std::uint8_t port, std::uint8_t value) {
    if (port == DiskSelect) {
        flushSector();
        drive_ = static_cast<std::uint8_t>(value & 0x0F);
        if (drive_ > 8) {
            drive_ = 8;
        }
        if ((value & 0x80) != 0) {
            flags_[drive_] = 0;
            sectors_[drive_] = 0xFF;
            byteIndices_[drive_] = 0xFF;
            return;
        }
        flags_[drive_] = 0x1A;
        sectors_[drive_] = 0xFF;
        byteIndices_[drive_] = 0xFF;
        if (tracks_[drive_] == 0) {
            flags_[drive_] |= TrackZero;
        }
        return;
    }
    if (port == DiskControl) {
        if (drive_ > 7) {
            return;
        }
        flushSector();
        if ((value & 0x01) != 0 && static_cast<std::size_t>(tracks_[drive_]) + 1U < TrackCount) {
            ++tracks_[drive_];
            sectors_[drive_] = 0xFF;
            byteIndices_[drive_] = 0xFF;
        }
        if ((value & 0x02) != 0) {
            if (tracks_[drive_] > 0) {
                --tracks_[drive_];
                flushSector();
                sectors_[drive_] = 0xFF;
                byteIndices_[drive_] = 0xFF;
            }
            if (tracks_[drive_] == 0) {
                flags_[drive_] |= TrackZero;
            }
        }
        flushSector();
        if ((value & 0x04) != 0) {
            flags_[drive_] |= HeadLoaded | ReadAvailable;
        }
        if ((value & 0x08) != 0) {
            flags_[drive_] &= static_cast<std::uint8_t>(~(HeadLoaded | ReadAvailable));
            sectors_[drive_] = 0xFF;
            byteIndices_[drive_] = 0xFF;
        }
        if ((value & 0x80) != 0) {
            buffer_.fill(0);
            byteIndices_[drive_] = 0;
            flags_[drive_] |= WriteEnabled;
        }
        return;
    }
    if (port == DiskData && drive_ <= 7 && (flags_[drive_] & WriteEnabled) != 0) {
        if (selectedImage() == nullptr) {
            return;
        }
        if (byteIndices_[drive_] > 136) {
            buffer_[byteIndices_[drive_]] = value;
            flushSector();
            return;
        }
        buffer_[byteIndices_[drive_]++] = value;
        writeDirty_ = true;
    }
}
std::uint8_t AltairDiskCard::readStatus() const noexcept {
    std::uint8_t logicalStatus = 0;
    if (drive_ <= 7) {
        logicalStatus |= 0x1A;
        if (tracks_[drive_] == 0) {
            logicalStatus |= TrackZero;
        }
    }
    logicalStatus |= flags_[drive_] & static_cast<std::uint8_t>(HeadLoaded | ReadAvailable | WriteEnabled);
    return static_cast<std::uint8_t>(~logicalStatus);
}

void AltairDiskCard::reset() {
    flushSector();
    tracks_.fill(0);
    sectors_.fill(0xFF);
    byteIndices_.fill(0xFF);
    flags_.fill(0);
    drive_ = 0;
}

std::fstream* AltairDiskCard::selectedImage() noexcept {
    if (drive_ == 0) {
        return &image_;
    }
    return drive_ == 1 && secondImage_.is_open() ? &secondImage_ : nullptr;
}

const std::fstream* AltairDiskCard::selectedImage() const noexcept {
    if (drive_ == 0) {
        return &image_;
    }
    return drive_ == 1 && secondImage_.is_open() ? &secondImage_ : nullptr;
}

std::size_t AltairDiskCard::sectorOffset() const noexcept {
    return (static_cast<std::size_t>(tracks_[drive_]) * SectorsPerTrack + sectors_[drive_]) * SectorSize;
}

void AltairDiskCard::flushSector() {
    std::fstream* image = selectedImage();
    if (!writeDirty_ || image == nullptr || sectors_[drive_] >= SectorsPerTrack) {
        writeDirty_ = false;
        return;
    }
    std::fill_n(buffer_.begin() + byteIndices_[drive_], SectorSize + 1U - byteIndices_[drive_], 0);
    image->seekp(static_cast<std::streamoff>(sectorOffset()), std::ios::beg);
    image->write(reinterpret_cast<const char*>(buffer_.data()), static_cast<std::streamsize>(SectorSize));
    image->flush();
    if (!*image) {
        throw std::runtime_error("Failed to write Altair disk sector");
    }
    writeDirty_ = false;
    flags_[drive_] &= static_cast<std::uint8_t>(~WriteEnabled);
    byteIndices_[drive_] = 0xFF;
}

void AltairDiskCard::loadSector() {
    std::fstream* image = selectedImage();
    if (image == nullptr || sectors_[drive_] >= SectorsPerTrack) {
        buffer_.fill(0xFF);
        return;
    }
    image->clear();
    image->seekg(static_cast<std::streamoff>(sectorOffset()), std::ios::beg);
    image->read(reinterpret_cast<char*>(buffer_.data()), static_cast<std::streamsize>(SectorSize));
    if (image->gcount() != static_cast<std::streamsize>(SectorSize)) {
        throw std::runtime_error("Failed to read Altair disk sector");
    }
}

} // namespace altair::s100
