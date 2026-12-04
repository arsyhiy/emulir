#pragma once

#include <cstdint>
#include <cstring>
#include <array>

namespace homecomputer {

// TRS-80 style текстовый экран: 64x16 символов (или 40x24).
// Видеопамять начинается с 0xF000.
class TextScreen {
public:
    static constexpr int COLUMNS = 64;
    static constexpr int ROWS = 16;
    static constexpr std::uint16_t VIDEO_MEMORY_START = 0xF000;
    
    // Инициализирует экран (очищает видеопамять, выводит приветствие).
    static void init(std::uint8_t* memory);
    
    // Выводит строку на экран в позицию (row, col).
    static void writeText(std::uint8_t* memory, int row, int col, const char* text);
    
    // Очищает экран (заполняет пробелами).
    static void clear(std::uint8_t* memory);
    
    // Выводит приглашение командной строки ">".
    static void showPrompt(std::uint8_t* memory, int row);
};

} // namespace homecomputer
