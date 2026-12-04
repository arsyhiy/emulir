
#include "hardware/machine.hpp"

#include <SDL2/SDL.h>

#include <cstdint>
#include <exception>
#include <iostream>

namespace {

constexpr int SCREEN_WIDTH = 640;
constexpr int SCREEN_HEIGHT = 320;
constexpr int WINDOW_SCALE = 2;

constexpr std::uint32_t FRAME_DELAY = 16;

std::uint8_t translateKey(SDL_Keycode key)
{
    // Обычные ASCII-клавиши.
    if (key >= 0 && key <= 0xFF) {
        return static_cast<std::uint8_t>(key);
    }

    // Специальные клавиши.
    switch (key) {
        case SDLK_RETURN:    return 0x0D;
        case SDLK_BACKSPACE: return 0x08;
        case SDLK_TAB:       return 0x09;
        case SDLK_ESCAPE:    return 0x1B;
        case SDLK_UP:        return 0x80;
        case SDLK_DOWN:      return 0x81;
        case SDLK_LEFT:      return 0x82;
        case SDLK_RIGHT:     return 0x83;
        case SDLK_SPACE:     return 0x20;
        default:             return 0;
    }
}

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

        machine.powerOn();

        std::cout << "8080 Home Computer v0.1\n";
        std::cout << "CPU: Intel 8080\n";
        std::cout << "Video: 640x320\n";
        std::cout << "Press ESC to exit.\n";

        // 6. Основной цикл.
        bool running = true;

        while (running && machine.isRunning()) {
            const Uint64 frameStart = SDL_GetTicks64();

            SDL_Event event;

            // Обработка событий SDL2.
            while (SDL_PollEvent(&event)) {
                switch (event.type) {
                    case SDL_QUIT:
                        running = false;
                        break;

                    case SDL_KEYDOWN:
                        if (event.key.repeat == 0) {
                            if (event.key.keysym.sym == SDLK_ESCAPE) {
                                running = false;
                                break;
                            }

                            const auto code =
                                translateKey(event.key.keysym.sym);

                            if (code != 0) {
                                machine.keyDown(code);
                            }
                        }
                        break;

                    case SDL_KEYUP: {
                        const auto code =
                            translateKey(event.key.keysym.sym);

                        if (code != 0) {
                            machine.keyUp(code);
                        }
                        break;
                    }

                    default:
                        break;
                }
            }

            if (!running) {
                break;
            }

            // 7. Выполнение виртуального компьютера.
            machine.run(2000);

            // 8. Обновление видеоподсистемы.
            machine.render();

            // 9. Передача framebuffer в SDL2.
            SDL_UpdateTexture(
                screen,
                nullptr,
                machine.framebuffer(),
                SCREEN_WIDTH * static_cast<int>(sizeof(std::uint32_t))
            );

            // 10. Отображение кадра.
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
            SDL_RenderClear(renderer);

            SDL_RenderCopy(
                renderer,
                screen,
                nullptr,
                nullptr
            );

            SDL_RenderPresent(renderer);

            // Ограничение частоты кадров при отключённом VSync.
            const Uint64 elapsed = SDL_GetTicks64() - frameStart;

            if (elapsed < FRAME_DELAY) {
                SDL_Delay(
                    static_cast<Uint32>(FRAME_DELAY - elapsed)
                );
            }
        }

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
