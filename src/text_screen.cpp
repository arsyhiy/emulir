#include "text_screen.hpp"

namespace homecomputer {

void TextScreen::init(std::uint8_t* memory)
{
    clear(memory);
    writeText(memory, 0, 0, "TRS-80 HOME COMPUTER v0.1");
    writeText(memory, 1, 0, "COPYRIGHT 2026");
    writeText(memory, 3, 0, "READY");
    showPrompt(memory, 4);
}

void TextScreen::writeText(std::uint8_t* memory, int row, int col, const char* text)
{
    if (row < 0 || row >= ROWS || col < 0 || col >= COLUMNS) {
        return;
    }

    std::uint16_t offset = VIDEO_MEMORY_START + row * COLUMNS + col;
    
    for (int i = 0; text[i] && col + i < COLUMNS; ++i) {
        memory[offset + i] = static_cast<std::uint8_t>(text[i]);
    }
}

void TextScreen::clear(std::uint8_t* memory)
{
    std::uint16_t offset = VIDEO_MEMORY_START;
    for (int i = 0; i < COLUMNS * ROWS; ++i) {
        memory[offset + i] = ' ';
    }
}

void TextScreen::showPrompt(std::uint8_t* memory, int row)
{
    writeText(memory, row, 0, ">");
}

} // namespace homecomputer
