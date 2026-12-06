
#include "hardware/devices/binary_loader.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <vector>

namespace homecomputer {

BinaryLoader::BinaryLoader(std::uint8_t* memory)
    : memory_(memory)
{
}

void BinaryLoader::writeFilenameByte(std::uint8_t value)
{
    if (value == 0) {
        return;
    }

    if (filename_.size() < MAX_FILENAME) {
        filename_.push_back(static_cast<char>(value));
    }
}

void BinaryLoader::setAddressLow(std::uint8_t value)
{
    address_ = (address_ & 0xFF00) | value;
}

void BinaryLoader::setAddressHigh(std::uint8_t value)
{
    address_ = (address_ & 0x00FF) |
               (static_cast<std::uint16_t>(value) << 8);
}

void BinaryLoader::command(std::uint8_t value)
{
    if (value == 0x01) {
        load();
    }
}

std::uint8_t BinaryLoader::status() const noexcept
{
    return status_;
}

std::uint16_t BinaryLoader::lastLoadAddress() const noexcept
{
    return lastAddress_;
}

void BinaryLoader::load()
{
    status_ = 0x02;

    if (!memory_ || filename_.empty()) {
        status_ = 0xFF;
        filename_.clear();
        return;
    }

    const std::filesystem::path name(filename_);

    // Разрешаем только имя файла, без каталогов.
    if (name.has_parent_path() ||
        name.filename() != name ||
        name == "." ||
        name == "..") {
        status_ = 0xFF;
        filename_.clear();
        return;
    }

    std::string extension = name.extension().string();

    std::transform(
        extension.begin(),
        extension.end(),
        extension.begin(),
        [](unsigned char c) {
            return static_cast<char>(std::toupper(c));
        }
    );

    if (extension != ".BIN") {
        status_ = 0xFF;
        filename_.clear();
        return;
    }

    const auto path = std::filesystem::path("programs") / name;

    std::ifstream file(path, std::ios::binary);

    if (!file) {
        status_ = 0xFF;
        filename_.clear();
        return;
    }

    std::vector<std::uint8_t> data(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>()
    );

    filename_.clear();

    if (data.empty()) {
        status_ = 0xFF;
        return;
    }

    if (address_ < RAM_START || address_ >= RAM_END) {
        status_ = 0xFF;
        return;
    }

    const std::size_t available = RAM_END - address_;

    if (data.size() > available) {
        status_ = 0xFF;
        return;
    }

    std::copy(
        data.begin(),
        data.end(),
        memory_ + address_
    );

    lastAddress_ = address_;
    status_ = 0x01;
}

} // namespace homecomputer

// #include "hardware/devices/binary_loader.hpp"
// 
// #include <algorithm>
// #include <cctype>
// #include <filesystem>
// #include <fstream>
// #include <iterator>
// #include <vector>
// 
// namespace homecomputer {
// 
// BinaryLoader::BinaryLoader(std::uint8_t* memory)
//     : memory_(memory)
// {
// }
// 
// void BinaryLoader::writeFilenameByte(std::uint8_t value)
// {
//     if (value == 0) {
//         return;
//     }
// 
//     if (filename_.size() < MAX_FILENAME) {
//         filename_.push_back(static_cast<char>(value));
//     }
// }
// 
// void BinaryLoader::setAddressLow(std::uint8_t value)
// {
//     address_ = (address_ & 0xFF00) | value;
// }
// 
// void BinaryLoader::setAddressHigh(std::uint8_t value)
// {
//     address_ = (address_ & 0x00FF) |
//                (static_cast<std::uint16_t>(value) << 8);
// }
// 
// void BinaryLoader::command(std::uint8_t value)
// {
//     if (value == 0x01) {
//         load();
//     }
// }
// 
// std::uint8_t BinaryLoader::status() const noexcept
// {
//     return status_;
// }
// 
// std::uint16_t BinaryLoader::lastLoadAddress() const noexcept
// {
//     return lastAddress_;
// }
// 
// void BinaryLoader::load()
// {
//     status_ = 0x02;
// 
//     if (!memory_ || filename_.empty()) {
//         filename_.clear();
//         return;
//     }
// 
//     const std::filesystem::path name(filename_);
// 
//     // Разрешаем только имя файла, без каталогов.
//     if (name.has_parent_path() ||
//         name.filename() != name ||
//         name == "." || name == "..") {
//         filename_.clear();
//         return;
//     }
// 
//     std::string extension = name.extension().string();
// 
//     std::transform(
//         extension.begin(),
//         extension.end(),
//         extension.begin(),
//         [](unsigned char c) {
//             return static_cast<char>(std::toupper(c));
//         }
//     );
// 
//     if (extension != ".BIN") {
//         filename_.clear();
//         return;
//     }
// 
//     const auto path = std::filesystem::path("programs") / name;
// 
//     std::ifstream file(path, std::ios::binary);
// 
//     if (!file) {
//         filename_.clear();
//         return;
//     }
// 
//     std::vector<std::uint8_t> data(
//         (std::istreambuf_iterator<char>(file)),
//         std::istreambuf_iterator<char>()
//     );
// 
//     filename_.clear();
// 
//     if (data.empty()) {
//         return;
//     }
// 
//     if (address_ < RAM_START || address_ >= RAM_END) {
//         return;
//     }
// 
//     const std::size_t available = RAM_END - address_;
// 
//     if (data.size() > available) {
//         return;
//     }
// 
//     std::copy(
//         data.begin(),
//         data.end(),
//         memory_ + address_
//     );
// 
//     lastAddress_ = address_;
//     status_ = 0x01;
// }
// 
// }
