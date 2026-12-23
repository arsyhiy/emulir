#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace altair {

constexpr std::size_t kBasicMaxSize = 0xC000; // 48 KB

// Читает файл целиком в вектор. Бросает std::runtime_error, если файл
// не открывается, пуст или превышает maxSize.
std::vector<std::uint8_t> loadImage(const std::string& path,
                                    std::size_t maxSize = kBasicMaxSize);

} // namespace altair
