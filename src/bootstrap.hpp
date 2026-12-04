#pragma once

#include <cstdint>
#include <cstring>

namespace homecomputer {

// Простой bootstrap ROM для TRS-80 style компьютера.
// Инициализирует память, экран и выводит приветствие.
class Bootstrap {
public:
    // Встроенная программа: заглушка для теста.
    // В реальности это будет полный монитор + BASIC интерпретатор.
    static constexpr std::size_t SIZE = 256;
    
    static const std::uint8_t code[SIZE];
};

} // namespace homecomputer
