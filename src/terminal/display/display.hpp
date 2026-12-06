

#pragma once

#include <SDL2/SDL.h>

#include <array>
#include <cstdint>

namespace terminal {

class CRT;

class Display {
public:
    static constexpr int SCREEN_WIDTH = 800;
    static constexpr int SCREEN_HEIGHT = 440;

    Display() = default;
    ~Display();

    Display(const Display&) = delete;
    Display& operator=(const Display&) = delete;

    int initial_display();

    int update_display(const std::uint32_t* framebuffer);
    int update_display(const CRT& crt);

    int exit_display();

private:
    SDL_Window* window_ = nullptr;
    SDL_GLContext glContext_ = nullptr;

    unsigned int texture_ = 0;
    unsigned int shaderProgram_ = 0;

    std::array<std::uint32_t,
               SCREEN_WIDTH * SCREEN_HEIGHT> pixels_{};

    bool initialized_ = false;
    bool fullscreen_ = true;

    bool f11WasDown_ = false;
    bool escapeWasDown_ = false;

    void renderCRT(const CRT& crt);
    void updateFullscreenHotkeys();

    bool createShaderProgram();
    void renderTexture(const std::uint32_t* pixels);
};

} // namespace terminal



// #pragma once
// 
// #include <SDL2/SDL.h>
// 
// #include <array>
// #include <cstdint>
// 
// namespace terminal {
// 
// class CRT;
// 
// class Display {
// public:
//     static constexpr int SCREEN_WIDTH = 800;
//     static constexpr int SCREEN_HEIGHT = 440;
// 
//     Display() = default;
//     ~Display();
// 
//     Display(const Display&) = delete;
//     Display& operator=(const Display&) = delete;
// 
//     int initial_display();
// 
//     int update_display(const std::uint32_t* framebuffer);
//     int update_display(const CRT& crt);
// 
//     int exit_display();
// 
// private:
//     SDL_Window* window_ = nullptr;
//     SDL_GLContext glContext_ = nullptr;
// 
//     unsigned int texture_ = 0;
//     unsigned int shaderProgram_ = 0;
// 
//     std::array<std::uint32_t,
//                SCREEN_WIDTH * SCREEN_HEIGHT> pixels_{};
// 
//     bool initialized_ = false;
//     bool fullscreen_ = true;
// 
//     bool f11WasDown_ = false;
//     bool escapeWasDown_ = false;
// 
//     void renderCRT(const CRT& crt);
//     void updateFullscreenHotkeys();
// 
//     int createShaderProgram();
//     void drawTexture(const std::uint32_t* pixels);
// };
// 
// } // namespace terminal



// #pragma once
// 
// #include <SDL2/SDL.h>
// 
// #include <array>
// #include <cstdint>
// 
// namespace terminal {
// 
// class CRT;
// 
// class Display {
// public:
//     static constexpr int SCREEN_WIDTH = 800;
//     static constexpr int SCREEN_HEIGHT = 440;
// 
//     Display() = default;
//     ~Display();
// 
//     Display(const Display&) = delete;
//     Display& operator=(const Display&) = delete;
// 
//     int initial_display();
// 
//     int update_display(const std::uint32_t* framebuffer);
//     int update_display(const CRT& crt);
// 
//     int exit_display();
// 
// private:
//     SDL_Window* window_ = nullptr;
//     SDL_GLContext glContext_ = nullptr;
// 
//     unsigned int texture_ = 0;
//     unsigned int shaderProgram_ = 0;
// 
//     std::array<std::uint32_t,
//                SCREEN_WIDTH * SCREEN_HEIGHT> pixels_{};
// 
//     bool initialized_ = false;
//     bool fullscreen_ = true;
// 
//     bool f11WasDown_ = false;
//     bool escapeWasDown_ = false;
// 
//     void renderCRT(const CRT& crt);
//     void updateFullscreenHotkeys();
// 
//     int createShaderProgram();
//     void drawTexture(const std::uint32_t* pixels);
// };
// 
// } // namespace terminal


// #pragma once
// 
// #include <SDL2/SDL.h>
// 
// #include <array>
// #include <cstdint>
// 
// namespace terminal {
// 
// class CRT;
// 
// class Display {
// public:
//     static constexpr int SCREEN_WIDTH = 800;
//     static constexpr int SCREEN_HEIGHT = 440;
//     static constexpr int WINDOW_SCALE = 1;
// 
//     Display() = default;
//     ~Display();
// 
//     Display(const Display&) = delete;
//     Display& operator=(const Display&) = delete;
// 
//     int initial_display();
// 
//     int update_display(const std::uint32_t* framebuffer);
//     int update_display(const CRT& crt);
// 
//     int exit_display();
// 
// private:
//     SDL_Window* window_ = nullptr;
//     SDL_Renderer* renderer_ = nullptr;
//     SDL_Texture* screen_ = nullptr;
// 
//     std::array<std::uint32_t,
//                SCREEN_WIDTH * SCREEN_HEIGHT> pixels_{};
// 
//     bool initialized_ = false;
//     bool fullscreen_ = true;
// 
//     bool f11WasDown_ = false;
//     bool escapeWasDown_ = false;
// 
//     void renderCRT(const CRT& crt);
//     void updateFullscreenHotkeys();
// };
// 
// } // namespace terminal


// #pragma once
// 
// #include <SDL2/SDL.h>
// 
// #include <array>
// #include <cstdint>
// 
// namespace terminal {
// 
// class CRT;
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
// 
//     // Старый режим: отображение framebuffer компьютера.
//     int update_display(const std::uint32_t* framebuffer);
// 
//     // Новый режим: отображение текстового CRT.
//     int update_display(const CRT& crt);
// 
//     int exit_display();
// 
// private:
//     SDL_Window* window_ = nullptr;
//     SDL_Renderer* renderer_ = nullptr;
//     SDL_Texture* screen_ = nullptr;
// 
//     std::array<std::uint32_t,
//         SCREEN_WIDTH * SCREEN_HEIGHT> pixels_{};
// 
//     bool initialized_ = false;
// 
//     void renderCRT(const CRT& crt);
// };
// 
// } 

