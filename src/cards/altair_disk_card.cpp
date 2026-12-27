
#include "cards/altair_disk_card.hpp"

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <string>

namespace altair::s100 {

DiskCard::DiskCard(const std::filesystem::path &imagePath,
                   const std::filesystem::path &secondImagePath) {

    const auto openDrive = [](Drive &drive,
                              const std::filesystem::path &path) {
        drive.image.open(
            path,
            std::ios::in | std::ios::out | std::ios::binary
        );

        if (!drive.image) {
            throw std::runtime_error(
                "Unable to open disk image: " + path.string()
            );
        }

        drive.image.seekg(0, std::ios::end);

        const auto length =
            static_cast<std::streamoff>(drive.image.tellg());

        if (length < 0 ||
            static_cast<std::uintmax_t>(length) < ImageSize) {
            throw std::runtime_error(
                "Disk image is smaller than the "
                "77x32x137-byte geometry: " + path.string()
            );
        }

        drive.image.clear();
    };

    openDrive(drives_[0], imagePath);

    if (!secondImagePath.empty()) {
        openDrive(drives_[1], secondImagePath);
    }

    reset();
}

bool DiskCard::selectsIO(std::uint8_t port) const noexcept {
    return port == PortSelect ||
           port == PortControl ||
           port == PortData;
}

DiskCard::Drive &DiskCard::currentDrive() noexcept {
    return drives_[selectedDrive_];
}

const DiskCard::Drive &DiskCard::currentDrive() const noexcept {
    return drives_[selectedDrive_];
}

std::uint8_t DiskCard::input(std::uint8_t port) {
    Drive &drive = currentDrive();

    if (port == PortSelect) {
        return readStatus();
    }

    if (port == PortControl) {
        if (!drive.selected || !drive.headLoaded) {
            return 0x00;
        }

        // Finish a pending write before moving to the next sector.
        if (drive.writeSequence && drive.sectorLoaded &&
            drive.dataIndex > 0) {

            if (drive.dataIndex < SectorSize) {
                std::fill(
                    drive.buffer.begin() + drive.dataIndex,
                    drive.buffer.end(),
                    0
                );
            }

            (void)storeSector(drive);
            drive.writeSequence = false;
            drive.dataIndex = 0;
            drive.sectorLoaded = false;
        }

        advanceSector(drive);

        return static_cast<std::uint8_t>(
            0xC0 | (drive.sector << 1U)
        );
    }

    if (port == PortData) {
        if (!drive.selected ||
            !drive.headLoaded ||
            drive.writeSequence ||
            drive.ioError) {
            return 0xFF;
        }

        if (!drive.sectorLoaded && !loadSector(drive)) {
            return 0xFF;
        }

        if (drive.dataIndex >= SectorSize) {
            return 0xFF;
        }

        return drive.buffer[drive.dataIndex++];
    }

    return 0xFF;
}

void DiskCard::output(std::uint8_t port, std::uint8_t value) {

    if (port == PortSelect) {
        Drive &oldDrive = currentDrive();

        // Finish pending writes before changing drives or disabling.
        if (oldDrive.writeSequence &&
            oldDrive.sectorLoaded &&
            oldDrive.dataIndex > 0) {

            if (oldDrive.dataIndex < SectorSize) {
                std::fill(
                    oldDrive.buffer.begin() + oldDrive.dataIndex,
                    oldDrive.buffer.end(),
                    0
                );
            }

            (void)storeSector(oldDrive);
        }

        if ((value & 0x80) != 0) {
            oldDrive.selected = false;
            oldDrive.headLoaded = false;
            oldDrive.writeSequence = false;
            oldDrive.sectorLoaded = false;
            oldDrive.dataIndex = 0;
            return;
        }

        // Bit 0 selects drive A or B.
        selectedDrive_ = static_cast<std::uint8_t>(value & 0x01);

        for (auto &drive : drives_) {
            drive.selected = false;
        }

        Drive &drive = currentDrive();

        drive.selected = true;
        drive.headLoaded = false;
        drive.writeSequence = false;
        drive.sector = 0xFF;
        drive.dataIndex = 0;
        drive.sectorLoaded = false;
        drive.ioError = !drive.image.is_open();

        return;
    }

    Drive &drive = currentDrive();

    if (port == PortControl) {
        if (!drive.selected || drive.ioError) {
            return;
        }

        // Finish the previous write before changing controller state.
        if (drive.writeSequence &&
            drive.sectorLoaded &&
            drive.dataIndex > 0) {

            if (drive.dataIndex < SectorSize) {
                std::fill(
                    drive.buffer.begin() + drive.dataIndex,
                    drive.buffer.end(),
                    0
                );
            }

            (void)storeSector(drive);
        }

        drive.writeSequence = false;
        drive.dataIndex = 0;
        drive.sectorLoaded = false;

        // Move one track forward.
        if ((value & 0x01) != 0 &&
            static_cast<std::size_t>(drive.track) + 1U < TrackCount) {

            ++drive.track;
            drive.sector = 0xFF;
        }

        // Move one track backward.
        if ((value & 0x02) != 0 && drive.track > 0) {
            --drive.track;
            drive.sector = 0xFF;
        }

        // Load head.
        if ((value & 0x04) != 0) {
            drive.headLoaded = true;
        }

        // Unload head.
        if ((value & 0x08) != 0) {
            drive.headLoaded = false;
            drive.sector = 0xFF;
            drive.sectorLoaded = false;
            drive.dataIndex = 0;
        }

        // Begin a new write sequence.
        if ((value & 0x80) != 0) {
            drive.writeSequence = true;
            drive.buffer.fill(0);
            drive.dataIndex = 0;
            drive.sectorLoaded = true;
        }

        return;
    }

    if (port == PortData) {
        if (!drive.selected ||
            !drive.headLoaded ||
            !drive.writeSequence ||
            drive.ioError) {
            return;
        }

        if (!drive.sectorLoaded) {
            drive.buffer.fill(0);
            drive.sectorLoaded = true;
            drive.dataIndex = 0;
        }

        if (drive.dataIndex >= SectorSize) {
            return;
        }

        drive.buffer[drive.dataIndex++] = value;
    }
}

void DiskCard::reset() {
    for (auto &drive : drives_) {

        // Preserve pending data when the controller is reset.
        if (drive.writeSequence &&
            drive.sectorLoaded &&
            drive.dataIndex > 0) {

            if (drive.dataIndex < SectorSize) {
                std::fill(
                    drive.buffer.begin() + drive.dataIndex,
                    drive.buffer.end(),
                    0
                );
            }

            (void)storeSector(drive);
        }

        drive.buffer.fill(0);
        drive.track = 0;
        drive.sector = 0xFF;
        drive.dataIndex = 0;

        drive.selected = false;
        drive.headLoaded = false;
        drive.writeSequence = false;
        drive.sectorLoaded = false;
        drive.ioError = false;
    }

    selectedDrive_ = 0;
}

std::size_t DiskCard::sectorOffset(const Drive &drive) const noexcept {
    return (
        static_cast<std::size_t>(drive.track) * SectorsPerTrack +
        drive.sector
    ) * SectorSize;
}

bool DiskCard::loadSector(Drive &drive) {
    if (!drive.image.is_open() ||
        drive.track >= TrackCount ||
        drive.sector >= SectorsPerTrack) {

        drive.ioError = true;
        return false;
    }

    drive.image.clear();

    drive.image.seekg(
        static_cast<std::streamoff>(sectorOffset(drive)),
        std::ios::beg
    );

    drive.image.read(
        reinterpret_cast<char *>(drive.buffer.data()),
        static_cast<std::streamsize>(SectorSize)
    );

    if (drive.image.gcount() !=
        static_cast<std::streamsize>(SectorSize)) {

        drive.ioError = true;
        return false;
    }

    drive.sectorLoaded = true;
    drive.dataIndex = 0;

    return true;
}

bool DiskCard::storeSector(Drive &drive) {
    if (!drive.image.is_open() ||
        drive.track >= TrackCount ||
        drive.sector >= SectorsPerTrack) {

        drive.ioError = true;
        return false;
    }

    drive.image.clear();

    drive.image.seekp(
        static_cast<std::streamoff>(sectorOffset(drive)),
        std::ios::beg
    );

    drive.image.write(
        reinterpret_cast<const char *>(drive.buffer.data()),
        static_cast<std::streamsize>(SectorSize)
    );

    drive.image.flush();

    if (!drive.image) {
        drive.ioError = true;
        return false;
    }

    drive.sectorLoaded = true;

    return true;
}

void DiskCard::advanceSector(Drive &drive) noexcept {
    if (drive.sector == 0xFF ||
        static_cast<std::size_t>(drive.sector) + 1U >= SectorsPerTrack) {

        drive.sector = 0;
    } else {
        ++drive.sector;
    }

    drive.dataIndex = 0;
    drive.sectorLoaded = false;
}

std::uint8_t DiskCard::readStatus() const noexcept {
    const Drive &drive = currentDrive();

    std::uint8_t logicalStatus = 0;

    if (drive.selected) {
        logicalStatus |= 0x1A;

        if (drive.track == 0) {
            logicalStatus |= 0x40;
        }
    }

    if (drive.headLoaded) {
        logicalStatus |= 0x84;
    }

    if (drive.writeSequence) {
        logicalStatus |= 0x01;
    }

    if (drive.ioError) {
        logicalStatus |= 0x02;
    }

    return static_cast<std::uint8_t>(~logicalStatus);
}

} // namespace altair::s100














// #include "altair_disk_card.hpp"
// 
// #include <stdexcept>
// #include <string>
// 
// namespace altair::s100 {
// namespace {
// 
// constexpr std::uint8_t StatusSelected = 0x01;
// constexpr std::uint8_t StatusReady = 0x02;
// constexpr std::uint8_t StatusError = 0x04;
// 
// } // namespace
// 
// DiskCard::DiskCard(const std::filesystem::path &imagePath,
//                    const std::filesystem::path &secondImagePath) {
// 
//   const auto openDrive = [](Drive &drive, const std::filesystem::path &path) {
//     drive.image.open(path, std::ios::in | std::ios::out | std::ios::binary);
// 
//     if (!drive.image) {
//       throw std::runtime_error("Unable to open disk image: " + path.string());
//     }
// 
//     drive.image.seekg(0, std::ios::end);
// 
//     const auto length = static_cast<std::streamoff>(drive.image.tellg());
// 
//     if (length < 0 || static_cast<std::uintmax_t>(length) < ImageSize) {
//       throw std::runtime_error("Disk image is smaller than the "
//                                "77x32x137-byte geometry: " +
//                                path.string());
//     }
// 
//     drive.image.clear();
//   };
// 
//   openDrive(drives_[0], imagePath);
// 
//   if (!secondImagePath.empty()) {
//     openDrive(drives_[1], secondImagePath);
//   }
// 
//   reset();
// }
// 
// bool DiskCard::selectsIO(std::uint8_t port) const noexcept {
//   return port == PortSelect || port == PortControl || port == PortData;
// }
// 
// DiskCard::Drive &DiskCard::currentDrive() noexcept {
//   return drives_[selectedDrive_];
// }
// 
// const DiskCard::Drive &DiskCard::currentDrive() const noexcept {
//   return drives_[selectedDrive_];
// }
// 
// std::uint8_t DiskCard::input(std::uint8_t port) {
//   Drive &drive = currentDrive();
// 
//   if (port == PortSelect) {
//     return readStatus();
//   }
// 
//   if (port == PortControl) {
//     if (!drive.selected || !drive.headLoaded) {
//       return 0x00;
//     }
// 
//     advanceSector(drive);
// 
//     return static_cast<std::uint8_t>(0xC0 | (drive.sector << 1U));
//   }
// 
//   if (port == PortData) {
//     if (!drive.selected || !drive.headLoaded || drive.writeSequence ||
//         drive.ioError) {
//       return 0xFF;
//     }
// 
//     if (!drive.sectorLoaded && !loadSector(drive)) {
//       return 0xFF;
//     }
// 
//     if (drive.dataIndex >= SectorSize) {
//       return 0xFF;
//     }
// 
//     return drive.buffer[drive.dataIndex++];
//   }
// 
//   return 0xFF;
// }
// 
// void DiskCard::output(std::uint8_t port, std::uint8_t value) {
//   if (port == PortSelect) {
//     // Bit 7 disables the controller.
//     if ((value & 0x80) != 0) {
//       Drive &drive = currentDrive();
// 
//       drive.selected = false;
//       drive.headLoaded = false;
//       drive.writeSequence = false;
//       drive.sectorLoaded = false;
//       drive.dataIndex = 0;
// 
//       return;
//     }
// 
//     // Bit 0 selects drive A or B.
//     selectedDrive_ = static_cast<std::uint8_t>(value & 0x01);
// 
//     for (auto &drive : drives_) {
//       drive.selected = false;
//     }
// 
//     Drive &drive = currentDrive();
// 
//     drive.selected = true;
//     drive.sector = 0xFF;
//     drive.dataIndex = 0;
//     drive.sectorLoaded = false;
//     drive.ioError = !drive.image.is_open();
// 
//     return;
//   }
// 
//   Drive &drive = currentDrive();
// 
//   if (port == PortControl) {
//     if (!drive.selected || drive.ioError) {
//       return;
//     }
// 
//     // Move one track forward.
//     if ((value & 0x01) != 0 &&
//         static_cast<std::size_t>(drive.track) + 1U < TrackCount) {
//       ++drive.track;
//       drive.sectorLoaded = false;
//     }
// 
//     // Move one track backward.
//     if ((value & 0x02) != 0 && drive.track > 0) {
//       --drive.track;
//       drive.sectorLoaded = false;
//     }
// 
//     // Load head.
//     if ((value & 0x04) != 0) {
//       drive.headLoaded = true;
//     }
// 
//     // Unload head.
//     if ((value & 0x08) != 0) {
//       drive.headLoaded = false;
//       drive.sectorLoaded = false;
//       drive.dataIndex = 0;
//     }
// 
//     // Begin or end write sequence.
//     const bool beginWrite = (value & 0x80) != 0;
// 
//     if (beginWrite != drive.writeSequence) {
//       drive.writeSequence = beginWrite;
//       drive.sectorLoaded = false;
//       drive.dataIndex = 0;
// 
//       if (beginWrite) {
//         drive.buffer.fill(0);
//         drive.sectorLoaded = true;
//       }
//     }
// 
//     return;
//   }
// 
//   if (port == PortData) {
//     if (!drive.selected || !drive.headLoaded || !drive.writeSequence ||
//         drive.ioError) {
//       return;
//     }
// 
//     if (!drive.sectorLoaded) {
//       drive.buffer.fill(0);
//       drive.sectorLoaded = true;
//       drive.dataIndex = 0;
//     }
// 
//     if (drive.dataIndex >= SectorSize) {
//       return;
//     }
// 
//     drive.buffer[drive.dataIndex++] = value;
// 
//     // Store sector after receiving all 137 bytes.
//     if (drive.dataIndex == SectorSize) {
//       (void)storeSector(drive);
//     }
//   }
// }
// 
// void DiskCard::reset() {
//   for (auto &drive : drives_) {
//     drive.buffer.fill(0);
//     drive.track = 0;
//     drive.sector = 0xFF;
//     drive.dataIndex = 0;
// 
//     drive.selected = false;
//     drive.headLoaded = false;
//     drive.writeSequence = false;
//     drive.sectorLoaded = false;
//     drive.ioError = false;
//   }
// 
//   selectedDrive_ = 0;
// }
// 
// std::size_t DiskCard::sectorOffset(const Drive &drive) const noexcept {
// 
//   return (static_cast<std::size_t>(drive.track) * SectorsPerTrack +
//           drive.sector) *
//          SectorSize;
// }
// 
// bool DiskCard::loadSector(Drive &drive) {
//   if (!drive.image.is_open() || drive.track >= TrackCount ||
//       drive.sector >= SectorsPerTrack) {
//     drive.ioError = true;
//     return false;
//   }
// 
//   drive.image.clear();
// 
//   drive.image.seekg(static_cast<std::streamoff>(sectorOffset(drive)),
//                     std::ios::beg);
// 
//   drive.image.read(reinterpret_cast<char *>(drive.buffer.data()),
//                    static_cast<std::streamsize>(SectorSize));
// 
//   if (drive.image.gcount() != static_cast<std::streamsize>(SectorSize)) {
//     drive.ioError = true;
//     return false;
//   }
// 
//   drive.sectorLoaded = true;
//   drive.dataIndex = 0;
// 
//   return true;
// }
// 
// bool DiskCard::storeSector(Drive &drive) {
//   if (!drive.image.is_open() || drive.track >= TrackCount ||
//       drive.sector >= SectorsPerTrack) {
//     drive.ioError = true;
//     return false;
//   }
// 
//   drive.image.clear();
// 
//   drive.image.seekp(static_cast<std::streamoff>(sectorOffset(drive)),
//                     std::ios::beg);
// 
//   drive.image.write(reinterpret_cast<const char *>(drive.buffer.data()),
//                     static_cast<std::streamsize>(SectorSize));
// 
//   drive.image.flush();
// 
//   if (!drive.image) {
//     drive.ioError = true;
//     return false;
//   }
// 
//   drive.sectorLoaded = true;
// 
//   return true;
// }
// 
// void DiskCard::advanceSector(Drive &drive) noexcept {
//   drive.sector = static_cast<std::uint8_t>(drive.sector + 1U);
// 
//   drive.dataIndex = 0;
//   drive.sectorLoaded = false;
// }
// 
// std::uint8_t DiskCard::readStatus() const noexcept {
//   const Drive &drive = currentDrive();
// 
//   std::uint8_t logicalStatus = 0;
// 
//   if (drive.selected) {
//     logicalStatus |= 0x1A;
// 
//     if (drive.track == 0) {
//       logicalStatus |= 0x40;
//     }
//   }
// 
//   if (drive.headLoaded) {
//     logicalStatus |= 0x84;
//   }
// 
//   if (drive.writeSequence) {
//     logicalStatus |= 0x01;
//   }
// 
//   if (drive.ioError) {
//     logicalStatus |= 0x02;
//   }
// 
//   return static_cast<std::uint8_t>(~logicalStatus);
// }
// 
// } // namespace altair::s100













// #include "altair_disk_card.hpp"
//
// #include <algorithm>
// #include <stdexcept>
//
// namespace altair::s100 {
// namespace {
// // набор hex значений
// // TODO: узнать то что но ли это по спицифкации altair floppy driver
// constexpr std::uint8_t DiskSelect = 0x08;
// constexpr std::uint8_t DiskControl = 0x09;
// constexpr std::uint8_t DiskData = 0x0A;
// constexpr std::uint8_t TrackZero = 0x40;
// constexpr std::uint8_t HeadLoaded = 0x04;
// constexpr std::uint8_t WriteEnabled = 0x01;
// constexpr std::uint8_t ReadAvailable = 0x80;
// } // namespace
//
// AltairDiskCard::AltairDiskCard(const std::filesystem::path &imagePath,
//                                const std::filesystem::path &secondImagePath)
//     : image_(imagePath, std::ios::in | std::ios::out | std::ios::binary) {
//   if (!image_) {
//     throw std::runtime_error("Unable to open Altair disk image: " +
//                              imagePath.string());
//   }
//   auto validateImage = [](std::fstream &image,
//                           const std::filesystem::path &path) {
//     image.seekg(0, std::ios::end);
//     const auto length = static_cast<std::streamoff>(image.tellg());
//     if (length < 0 || static_cast<std::uintmax_t>(length) < ImageSize) {
//       throw std::runtime_error(
//           "Altair disk image is smaller than the 77x32x137-byte "
//           "geometry: " + // just like 8 inch geometry
//           path.string());
//     }
//   };
//   validateImage(image_, imagePath);
//   if (!secondImagePath.empty()) {
//     secondImage_.open(secondImagePath,
//                       std::ios::in | std::ios::out | std::ios::binary);
//     if (!secondImage_) {
//       throw std::runtime_error("Unable to open Altair drive B image: " +
//                                secondImagePath.string());
//     }
//     validateImage(secondImage_, secondImagePath);
//   }
//   reset();
// }
//
// bool AltairDiskCard::selectsIO(std::uint8_t port) const noexcept {
//   return port == DiskSelect || port == DiskControl || port == DiskData;
// }
//
// std::uint8_t AltairDiskCard::input(std::uint8_t port) {
//   if (port == DiskSelect) {
//     return readStatus();
//   }
//   if (port == DiskControl) {
//     if ((flags_[drive_] & HeadLoaded) == 0) {
//       return 0;
//     }
//     flushSector();
//     sectors_[drive_] = static_cast<std::uint8_t>(sectors_[drive_] + 1U);
//     if (sectors_[drive_] >= SectorsPerTrack) {
//       sectors_[drive_] = 0;
//     }
//     byteIndices_[drive_] = 0xFF;
//     return static_cast<std::uint8_t>(0xC0 | (sectors_[drive_] << 1U));
//   }
//   if (port == DiskData) {
//     if (drive_ > 7 || selectedImage() == nullptr) {
//       return 0;
//     }
//     if (byteIndices_[drive_] < 138) {
//       const auto index = byteIndices_[drive_]++;
//       return buffer_[index];
//     }
//     loadSector();
//     byteIndices_[drive_] = 1;
//     return buffer_[0];
//   }
//   return 0xFF;
// }
//
// void AltairDiskCard::output(std::uint8_t port, std::uint8_t value) {
//   if (port == DiskSelect) {
//     flushSector();
//     drive_ = static_cast<std::uint8_t>(value & 0x0F);
//     if (drive_ > 8) {
//       drive_ = 8;
//     }
//     if ((value & 0x80) != 0) {
//       flags_[drive_] = 0;
//       sectors_[drive_] = 0xFF;
//       byteIndices_[drive_] = 0xFF;
//       return;
//     }
//     flags_[drive_] = 0x1A;
//     sectors_[drive_] = 0xFF;
//     byteIndices_[drive_] = 0xFF;
//     if (tracks_[drive_] == 0) {
//       flags_[drive_] |= TrackZero;
//     }
//     return;
//   }
//   if (port == DiskControl) {
//     if (drive_ > 7) {
//       return;
//     }
//     flushSector();
//     if ((value & 0x01) != 0 &&
//         static_cast<std::size_t>(tracks_[drive_]) + 1U < TrackCount) {
//       ++tracks_[drive_];
//       sectors_[drive_] = 0xFF;
//       byteIndices_[drive_] = 0xFF;
//     }
//     if ((value & 0x02) != 0) {
//       if (tracks_[drive_] > 0) {
//         --tracks_[drive_];
//         flushSector();
//         sectors_[drive_] = 0xFF;
//         byteIndices_[drive_] = 0xFF;
//       }
//       if (tracks_[drive_] == 0) {
//         flags_[drive_] |= TrackZero;
//       }
//     }
//     flushSector();
//     if ((value & 0x04) != 0) {
//       flags_[drive_] |= HeadLoaded | ReadAvailable;
//     }
//     if ((value & 0x08) != 0) {
//       flags_[drive_] &=
//           static_cast<std::uint8_t>(~(HeadLoaded | ReadAvailable));
//       sectors_[drive_] = 0xFF;
//       byteIndices_[drive_] = 0xFF;
//     }
//     if ((value & 0x80) != 0) {
//       buffer_.fill(0);
//       byteIndices_[drive_] = 0;
//       flags_[drive_] |= WriteEnabled;
//     }
//     return;
//   }
//   if (port == DiskData && drive_ <= 7 && (flags_[drive_] & WriteEnabled) !=
//   0) {
//     if (selectedImage() == nullptr) {
//       return;
//     }
//     if (byteIndices_[drive_] > 136) {
//       buffer_[byteIndices_[drive_]] = value;
//       flushSector();
//       return;
//     }
//     buffer_[byteIndices_[drive_]++] = value;
//     writeDirty_ = true;
//   }
// }
// std::uint8_t AltairDiskCard::readStatus() const noexcept {
//   std::uint8_t logicalStatus = 0;
//   if (drive_ <= 7) {
//     logicalStatus |= 0x1A;
//     if (tracks_[drive_] == 0) {
//       logicalStatus |= TrackZero;
//     }
//   }
//   logicalStatus |=
//       flags_[drive_] &
//       static_cast<std::uint8_t>(HeadLoaded | ReadAvailable | WriteEnabled);
//   return static_cast<std::uint8_t>(~logicalStatus);
// }
//
// void AltairDiskCard::reset() {
//   flushSector();
//   tracks_.fill(0);
//   sectors_.fill(0xFF);
//   byteIndices_.fill(0xFF);
//   flags_.fill(0);
//   drive_ = 0;
// }
//
// std::fstream *AltairDiskCard::selectedImage() noexcept {
//   if (drive_ == 0) {
//     return &image_;
//   }
//   return drive_ == 1 && secondImage_.is_open() ? &secondImage_ : nullptr;
// }
//
// const std::fstream *AltairDiskCard::selectedImage() const noexcept {
//   if (drive_ == 0) {
//     return &image_;
//   }
//   return drive_ == 1 && secondImage_.is_open() ? &secondImage_ : nullptr;
// }
//
// std::size_t AltairDiskCard::sectorOffset() const noexcept {
//   return (static_cast<std::size_t>(tracks_[drive_]) * SectorsPerTrack +
//           sectors_[drive_]) *
//          SectorSize;
// }
//
// void AltairDiskCard::flushSector() {
//   std::fstream *image = selectedImage();
//   if (!writeDirty_ || image == nullptr || sectors_[drive_] >=
//   SectorsPerTrack) {
//     writeDirty_ = false;
//     return;
//   }
//   std::fill_n(buffer_.begin() + byteIndices_[drive_],
//               SectorSize + 1U - byteIndices_[drive_], 0);
//   image->seekp(static_cast<std::streamoff>(sectorOffset()), std::ios::beg);
//   image->write(reinterpret_cast<const char *>(buffer_.data()),
//                static_cast<std::streamsize>(SectorSize));
//   image->flush();
//   if (!*image) {
//     throw std::runtime_error("Failed to write Altair disk sector");
//   }
//   writeDirty_ = false;
//   flags_[drive_] &= static_cast<std::uint8_t>(~WriteEnabled);
//   byteIndices_[drive_] = 0xFF;
// }
//
// void AltairDiskCard::loadSector() {
//   std::fstream *image = selectedImage();
//   if (image == nullptr || sectors_[drive_] >= SectorsPerTrack) {
//     buffer_.fill(0xFF);
//     return;
//   }
//   image->clear();
//   image->seekg(static_cast<std::streamoff>(sectorOffset()), std::ios::beg);
//   image->read(reinterpret_cast<char *>(buffer_.data()),
//               static_cast<std::streamsize>(SectorSize));
//   if (image->gcount() != static_cast<std::streamsize>(SectorSize)) {
//     throw std::runtime_error("Failed to read Altair disk sector");
//   }
// }
//
// } // namespace altair::s100
