#include "cards/altair_disk_card.hpp"

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <string>

namespace altair::s100 {

DiskCard::DiskCard(const std::filesystem::path &imagePath,
                   const std::filesystem::path &secondImagePath) {

  const auto openDrive = [](Drive &drive, const std::filesystem::path &path) {
    drive.image.open(path, std::ios::in | std::ios::out | std::ios::binary);

    if (!drive.image) {
      throw std::runtime_error("Unable to open disk image: " + path.string());
    }

    drive.image.seekg(0, std::ios::end);

    const auto length = static_cast<std::streamoff>(drive.image.tellg());

    if (length < 0 || static_cast<std::uintmax_t>(length) < ImageSize) {
      throw std::runtime_error("Disk image is smaller than the "
                               "77x32x137-byte geometry: " +
                               path.string());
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
  return port == PortSelect || port == PortControl || port == PortData;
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
    if (drive.writeSequence && drive.sectorLoaded && drive.dataIndex > 0) {

      if (drive.dataIndex < SectorSize) {
        std::fill(drive.buffer.begin() + drive.dataIndex, drive.buffer.end(),
                  0);
      }

      (void)storeSector(drive);
      drive.writeSequence = false;
      drive.dataIndex = 0;
      drive.sectorLoaded = false;
    }

    advanceSector(drive);

    return static_cast<std::uint8_t>(0xC0 | (drive.sector << 1U));
  }

  if (port == PortData) {
    if (!drive.selected || !drive.headLoaded || drive.writeSequence ||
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
    if (oldDrive.writeSequence && oldDrive.sectorLoaded &&
        oldDrive.dataIndex > 0) {

      if (oldDrive.dataIndex < SectorSize) {
        std::fill(oldDrive.buffer.begin() + oldDrive.dataIndex,
                  oldDrive.buffer.end(), 0);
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
    if (drive.writeSequence && drive.sectorLoaded && drive.dataIndex > 0) {

      if (drive.dataIndex < SectorSize) {
        std::fill(drive.buffer.begin() + drive.dataIndex, drive.buffer.end(),
                  0);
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
    if (!drive.selected || !drive.headLoaded || !drive.writeSequence ||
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
    if (drive.writeSequence && drive.sectorLoaded && drive.dataIndex > 0) {

      if (drive.dataIndex < SectorSize) {
        std::fill(drive.buffer.begin() + drive.dataIndex, drive.buffer.end(),
                  0);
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
  return (static_cast<std::size_t>(drive.track) * SectorsPerTrack +
          drive.sector) *
         SectorSize;
}

bool DiskCard::loadSector(Drive &drive) {
  if (!drive.image.is_open() || drive.track >= TrackCount ||
      drive.sector >= SectorsPerTrack) {

    drive.ioError = true;
    return false;
  }

  drive.image.clear();

  drive.image.seekg(static_cast<std::streamoff>(sectorOffset(drive)),
                    std::ios::beg);

  drive.image.read(reinterpret_cast<char *>(drive.buffer.data()),
                   static_cast<std::streamsize>(SectorSize));

  if (drive.image.gcount() != static_cast<std::streamsize>(SectorSize)) {

    drive.ioError = true;
    return false;
  }

  drive.sectorLoaded = true;
  drive.dataIndex = 0;

  return true;
}

bool DiskCard::storeSector(Drive &drive) {
  if (!drive.image.is_open() || drive.track >= TrackCount ||
      drive.sector >= SectorsPerTrack) {

    drive.ioError = true;
    return false;
  }

  drive.image.clear();

  drive.image.seekp(static_cast<std::streamoff>(sectorOffset(drive)),
                    std::ios::beg);

  drive.image.write(reinterpret_cast<const char *>(drive.buffer.data()),
                    static_cast<std::streamsize>(SectorSize));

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
