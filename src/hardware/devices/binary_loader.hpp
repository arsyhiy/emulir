


#pragma once

#include <cstdint>
#include <string>

namespace homecomputer {

class BinaryLoader {
public:
    explicit BinaryLoader(std::uint8_t* memory);

    void writeFilenameByte(std::uint8_t value);
    void setAddressLow(std::uint8_t value);
    void setAddressHigh(std::uint8_t value);

    void command(std::uint8_t value);

    [[nodiscard]] std::uint8_t status() const noexcept;
    [[nodiscard]] std::uint16_t lastLoadAddress() const noexcept;

private:
    static constexpr std::uint16_t RAM_START = 0x3000;
    static constexpr std::uint16_t RAM_END   = 0xF000;
    static constexpr std::size_t MAX_FILENAME = 63;

    std::uint8_t* memory_;
    std::string filename_;

    std::uint16_t address_{0x3000};
    std::uint16_t lastAddress_{0x3000};

    std::uint8_t status_{0};

    void load();
};

}
// #pragma once
// 
// #include <cstdint>
// #include <string>
// 
// namespace homecomputer {
// 
// class BinaryLoader {
// public:
//     explicit BinaryLoader(std::uint8_t* memory);
// 
//     void writeFilenameByte(std::uint8_t value);
//     void setAddressLow(std::uint8_t value);
//     void setAddressHigh(std::uint8_t value);
// 
//     void command(std::uint8_t value);
// 
//     [[nodiscard]] std::uint8_t status() const noexcept;
//     [[nodiscard]] std::uint16_t lastLoadAddress() const noexcept;
// 
// private:
//     static constexpr std::uint16_t RAM_START = 0x3000;
//     static constexpr std::uint16_t RAM_END   = 0xF000;
//     static constexpr std::size_t MAX_FILENAME = 63;
// 
//     std::uint8_t* memory_;
//     std::string filename_;
// 
//     std::uint16_t address_{0x3000};
//     std::uint16_t lastAddress_{0x3000};
// 
//     std::uint8_t status_{0};
// 
//     void load();
// };
// 
// }
