#include "hardware/machine.hpp"
#include "text_screen.hpp"
#include "basic.hpp"

#include <SDL2/SDL.h>
#include <SDL2/SDL_syswm.h>

#include <cstdint>
#include <exception>
#include <iostream>
#include <string>
#include <cstring>

namespace {

constexpr int SCREEN_WIDTH = 640;
constexpr int SCREEN_HEIGHT = 320;
constexpr int WINDOW_SCALE = 2;

constexpr std::uint32_t FRAME_DELAY = 16;

} // namespace

int main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;

    // 1. Инициализация SDL2.
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER) != 0) {
        std::cerr << "SDL initialization failed: "
                  << SDL_GetError() << '\n';
        return 1;
    }

    int exitCode = 0;

    try {
        // 2. Создание окна.
        SDL_Window* window = SDL_CreateWindow(
            "8080 Home Computer",
            SDL_WINDOWPOS_CENTERED,
            SDL_WINDOWPOS_CENTERED,
            SCREEN_WIDTH * WINDOW_SCALE,
            SCREEN_HEIGHT * WINDOW_SCALE,
            SDL_WINDOW_SHOWN
        );

        if (!window) {
            throw std::runtime_error(SDL_GetError());
        }

        // 3. Создание renderer.
        SDL_Renderer* renderer = SDL_CreateRenderer(
            window,
            -1,
            SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
        );

        if (!renderer) {
            renderer = SDL_CreateRenderer(
                window,
                -1,
                SDL_RENDERER_SOFTWARE
            );
        }

        if (!renderer) {
            SDL_DestroyWindow(window);
            throw std::runtime_error(SDL_GetError());
        }

        // 4. Создание текстуры для виртуального экрана.
        SDL_Texture* screen = SDL_CreateTexture(
            renderer,
            SDL_PIXELFORMAT_ARGB8888,
            SDL_TEXTUREACCESS_STREAMING,
            SCREEN_WIDTH,
            SCREEN_HEIGHT
        );

        if (!screen) {
            SDL_DestroyRenderer(renderer);
            SDL_DestroyWindow(window);
            throw std::runtime_error(SDL_GetError());
        }

        SDL_RenderSetLogicalSize(
            renderer,
            SCREEN_WIDTH,
            SCREEN_HEIGHT
        );

        // 5. Создание виртуального компьютера.
        homecomputer::Machine machine;
        
        // Загружаем ROM (bootstrap)
        machine.loadROM("firmware/boot/bootstrap.bin", 0x0000);
        machine.powerOn();

        // Инициализируем BASIC интерпретатор.
        homecomputer::BasicInterpreter basic(machine);
        basic.init();

        // 6. Основной цикл с обновлением фреймов.
        bool running = true;
        std::string input;
        bool first_prompt = true;
        
        SDL_StartTextInput();  // Включаем текстовый ввод

        while (running) {
            // Показываем приглашение один раз
            if (first_prompt) {
                basic.showPrompt();
                first_prompt = false;
            }
            
            // Обработка SDL2 событий (неблокирующие).
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                switch (event.type) {
                    case SDL_QUIT:
                        running = false;
                        break;
                    
                    case SDL_TEXTINPUT:
                        input += event.text.text;
                        break;
                    
                    case SDL_KEYDOWN:
                        if (event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_KP_ENTER) {
                            std::cout << input << "\n";
                            basic.executeCommand(input);
                            input.clear();
                            basic.showPrompt();
                        } else if (event.key.keysym.sym == SDLK_BACKSPACE) {
                            if (!input.empty()) {
                                input.pop_back();
                                std::cout << "\b \b";
                                std::cout.flush();
                            }
                        } else if (event.key.keysym.sym == SDLK_d && (event.key.keysym.mod & KMOD_CTRL)) {
                            // Ctrl+D = выход
                            running = false;
                        }
                        break;
                }
            }
            
            // Обновляем видео каждый фрейм.
            machine.render();
            
            // Передаём framebuffer в SDL2.
            SDL_UpdateTexture(
                screen,
                nullptr,
                machine.framebuffer(),
                SCREEN_WIDTH * static_cast<int>(sizeof(std::uint32_t))
            );
            
            // Отображаем кадр.
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
            SDL_RenderClear(renderer);
            
            SDL_RenderCopy(
                renderer,
                screen,
                nullptr,
                nullptr
            );
            
            SDL_RenderPresent(renderer);
            
            // Небольшая задержка для экономии CPU
            SDL_Delay(16);
        }
        
        SDL_StopTextInput();

        // 11. Остановка виртуального компьютера.
        machine.powerOff();

        // 12. Освобождение ресурсов SDL2.
        SDL_DestroyTexture(screen);
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);

    } catch (const std::exception& error) {
        std::cerr << "Fatal error: " << error.what() << '\n';
        exitCode = 1;
    }

    SDL_Quit();

    return exitCode;
}
