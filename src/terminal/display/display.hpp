
#pragma once

#include <SDL2/SDL.h>

#include <array>
#include <cstdint>

namespace terminal {

class CRT;

class Display {
public:
    static constexpr int SCREEN_WIDTH = 640;
    static constexpr int SCREEN_HEIGHT = 320;
    static constexpr int WINDOW_SCALE = 2;

    Display() = default;
    ~Display();

    Display(const Display&) = delete;
    Display& operator=(const Display&) = delete;

    int initial_display();

    // Старый режим: отображение framebuffer компьютера.
    int update_display(const std::uint32_t* framebuffer);

    // Новый режим: отображение текстового CRT.
    int update_display(const CRT& crt);

    int exit_display();

private:
    SDL_Window* window_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    SDL_Texture* screen_ = nullptr;

    std::array<std::uint32_t,
        SCREEN_WIDTH * SCREEN_HEIGHT> pixels_{};

    bool initialized_ = false;

    void renderCRT(const CRT& crt);
};

} // namespace terminal


// #pragma once
// 
// #include <SDL2/SDL.h>
// 
// #include <cstdint>
// 
// namespace terminal {
// 
// class Display {
// public:
//     static constexpr int SCREEN_WIDTH = 640;
//     static constexpr int SCREEN_HEIGHT = 320;
//     static constexpr int WINDOW_SCALE = 2;
// 
//     Display() = default;
//     ~Display();
// 
//     Display(const Display&) = delete;
//     Display& operator=(const Display&) = delete;
// 
//     int initial_display();
//     int update_display(const std::uint32_t* framebuffer);
//     int exit_display();
// 
// private:
//     SDL_Window* window_ = nullptr;
//     SDL_Renderer* renderer_ = nullptr;
//     SDL_Texture* screen_ = nullptr;
// 
//     bool initialized_ = false;
// };
// 
// } // namespace terminal;


