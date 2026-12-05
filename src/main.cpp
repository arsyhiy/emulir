
#include "hardware/machine.hpp"
#include "terminal/terminal.hpp"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <thread>

namespace {

constexpr std::size_t INSTRUCTIONS_PER_FRAME = 2000;
constexpr auto FRAME_DELAY = std::chrono::milliseconds(16);

// constexpr char BOOT_ROM[] = "firmware/boot/bootstrap.bin";
constexpr char BOOT_ROM[] = "firmware/basic/basic.rom";
constexpr std::uint16_t BOOT_ADDRESS = 0x0000;

} // namespace

int main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;

    homecomputer::Machine machine;
    terminal::Terminal terminal;

    int exitCode = 0;
    bool machinePoweredOn = false;

    try {
        // ----------------------------------------------------
        // Инициализация терминала ADM-3A.
        // ----------------------------------------------------

        if (!terminal.initialize()) {
            throw std::runtime_error(
                "Failed to initialize ADM-3A terminal"
            );
        }

        // ----------------------------------------------------
        // Загрузка ROM компьютера.
        // ----------------------------------------------------

        if (!machine.loadROM(BOOT_ROM, BOOT_ADDRESS)) {
            throw std::runtime_error(
                "Failed to load bootstrap ROM"
            );
        }

        // ----------------------------------------------------
        // Включение компьютера.
        // ----------------------------------------------------

        machine.powerOn();
        machinePoweredOn = true;

        // ----------------------------------------------------
        // Главный цикл.
        // ----------------------------------------------------

        while (terminal.isRunning()) {

            // 1. Обработка событий терминала.
            terminal.update();

            if (!terminal.isRunning()) {
                break;
            }

            // 2. Keyboard -> UART RX.
            //
            // Терминал передаёт введённые байты
            // эмулируемому компьютеру.

            std::uint8_t input = 0;

            while (terminal.readByte(input)) {
                machine.uart().receiveByte(input);
            }

            // 3. Выполнение инструкций Intel 8080.

            machine.run(INSTRUCTIONS_PER_FRAME);

            // 4. UART TX -> CRT.
            //
            // Получаем байты, отправленные процессором,
            // и передаём их на экран терминала.

            std::uint8_t output = 0;

            while (machine.uart().readTransmitted(output)) {
                terminal.receiveByte(output);
            }

            // 5. Отрисовка CRT.

            terminal.render();

            // 6. Ограничение частоты главного цикла.

            std::this_thread::sleep_for(FRAME_DELAY);
        }

    } catch (const std::exception& error) {

        std::cerr << "Fatal error: "
                  << error.what() << '\n';

        exitCode = 1;
    }

    // --------------------------------------------------------
    // Завершение работы.
    // --------------------------------------------------------

    if (machinePoweredOn) {
        machine.powerOff();
    }

    terminal.shutdown();

    return exitCode;
}



// #include "hardware/machine.hpp"
// #include "basic.hpp"
// 
// #include <SDL2/SDL.h>
// 
// #include <cstdint>
// #include <cstddef>
// #include <exception>
// #include <iostream>
// #include <stdexcept>
// 
// namespace {
// 
// constexpr int SCREEN_WIDTH = 640;
// constexpr int SCREEN_HEIGHT = 320;
// constexpr int WINDOW_SCALE = 2;
// 
// constexpr std::uint32_t FRAME_DELAY = 16;
// constexpr std::size_t INSTRUCTIONS_PER_FRAME = 2000;
// 
// } // namespace
// 
// int main(int argc, char* argv[])
// {
//     (void)argc;
//     (void)argv;
// 
//     if (SDL_Init(SDL_INIT_VIDEO |
//                  SDL_INIT_EVENTS |
//                  SDL_INIT_TIMER) != 0) {
//         std::cerr << "SDL initialization failed: "
//                   << SDL_GetError() << '\n';
//         return 1;
//     }
// 
//     int exitCode = 0;
// 
//     SDL_Window* window = nullptr;
//     SDL_Renderer* renderer = nullptr;
//     SDL_Texture* screen = nullptr;
// 
//     bool textInputStarted = false;
//     bool machinePoweredOn = false;
// 
//     try {
//         // Создание окна.
//         window = SDL_CreateWindow(
//             "8080 Home Computer",
//             SDL_WINDOWPOS_CENTERED,
//             SDL_WINDOWPOS_CENTERED,
//             SCREEN_WIDTH * WINDOW_SCALE,
//             SCREEN_HEIGHT * WINDOW_SCALE,
//             SDL_WINDOW_SHOWN
//         );
// 
//         if (!window) {
//             throw std::runtime_error(SDL_GetError());
//         }
// 
//         // Создание renderer.
//         renderer = SDL_CreateRenderer(
//             window,
//             -1,
//             SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
//         );
// 
//         if (!renderer) {
//             renderer = SDL_CreateRenderer(
//                 window,
//                 -1,
//                 SDL_RENDERER_SOFTWARE
//             );
//         }
// 
//         if (!renderer) {
//             throw std::runtime_error(SDL_GetError());
//         }
// 
//         SDL_RenderSetLogicalSize(
//             renderer,
//             SCREEN_WIDTH,
//             SCREEN_HEIGHT
//         );
// 
//         // Создание текстуры.
//         screen = SDL_CreateTexture(
//             renderer,
//             SDL_PIXELFORMAT_ARGB8888,
//             SDL_TEXTUREACCESS_STREAMING,
//             SCREEN_WIDTH,
//             SCREEN_HEIGHT
//         );
// 
//         if (!screen) {
//             throw std::runtime_error(SDL_GetError());
//         }
// 
//         // Создание виртуального компьютера.
//         homecomputer::Machine machine;
// 
//         if (!machine.loadROM(
//                 "firmware/boot/bootstrap.bin",
//                 0x0000)) {
//             throw std::runtime_error(
//                 "Failed to load bootstrap ROM"
//             );
//         }
// 
//         machine.powerOn();
//         machinePoweredOn = true;
// 
//         // Инициализация BASIC.
//         homecomputer::BasicInterpreter basic(machine);
// 
//         basic.init();
//         basic.beginInput();
// 
//         bool running = true;
// 
//         SDL_StartTextInput();
//         textInputStarted = true;
// 
//         // Главный цикл.
//         while (running && basic.isRunning()) {
//             SDL_Event event;
// 
//             // Обработка событий SDL.
//             while (SDL_PollEvent(&event)) {
//                 switch (event.type) {
// 
//                 case SDL_QUIT:
//                     running = false;
//                     break;
// 
//                 case SDL_TEXTINPUT:
//                     if (!basic.programRunning()) {
//                         basic.appendInput(event.text.text);
//                     }
//                     break;
// 
//                 case SDL_KEYDOWN:
//                     if (event.key.repeat != 0) {
//                         break;
//                     }
// 
//                     // Если выполняется машинная программа,
//                     // клавиатурный ввод идёт через UART.
//                     if (basic.programRunning()) {
//                         const auto key = event.key.keysym.sym;
// 
//                         switch (key) {
//                         case SDLK_ESCAPE:
//                             running = false;
//                             break;
// 
//                         case SDLK_RETURN:
//                         case SDLK_KP_ENTER:
//                             machine.uart().receiveByte('\r');
//                             break;
// 
//                         case SDLK_BACKSPACE:
//                             machine.uart().receiveByte(0x08);
//                             break;
// 
//                         default:
//                             break;
//                         }
// 
//                         break;
//                     }
// 
//                     // Обработка клавиш BASIC.
//                     switch (event.key.keysym.sym) {
// 
//                     case SDLK_RETURN:
//                     case SDLK_KP_ENTER:
//                         basic.submitInput();
//                         break;
// 
//                     case SDLK_BACKSPACE:
//                         basic.removeInputCharacter();
//                         break;
// 
//                     case SDLK_UP:
//                         basic.historyUp();
//                         break;
// 
//                     case SDLK_DOWN:
//                         basic.historyDown();
//                         break;
// 
//                     case SDLK_d:
//                         if (event.key.keysym.mod & KMOD_CTRL) {
//                             running = false;
//                         }
//                         break;
// 
//                     case SDLK_ESCAPE:
//                         running = false;
//                         break;
// 
//                     default:
//                         break;
//                     }
// 
//                     break;
// 
//                 default:
//                     break;
//                 }
//             }
// 
//             // Передача текстового ввода запущенной программе
//             // через UART RX.
//             //
//             // SDL_TEXTINPUT используется для UTF-8.
//             // Для эмуляции ADM-3A далее потребуется
//             // преобразование символов в кодировку терминала.
// 
//             // Выполнение программы Intel 8080.
//             if (basic.programRunning()) {
//                 machine.run(INSTRUCTIONS_PER_FRAME);
// 
//                 // Получение вывода процессора через UART TX.
//                 // Пока выводим байты в stdout для проверки UART.
//                 std::uint8_t value = 0;
// 
//                 while (machine.uart().readTransmitted(value)) {
//                     std::cout.put(static_cast<char>(value));
//                 }
// 
//                 std::cout.flush();
// 
//                 if (machine.programHalted()) {
//                     basic.finishProgram();
//                 }
//             }
// 
//             // Обновление видеопамяти.
//             machine.render();
// 
//             // Передача framebuffer в SDL.
//             SDL_UpdateTexture(
//                 screen,
//                 nullptr,
//                 machine.framebuffer(),
//                 SCREEN_WIDTH *
//                     static_cast<int>(sizeof(std::uint32_t))
//             );
// 
//             // Отрисовка.
//             SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
//             SDL_RenderClear(renderer);
// 
//             SDL_RenderCopy(
//                 renderer,
//                 screen,
//                 nullptr,
//                 nullptr
//             );
// 
//             SDL_RenderPresent(renderer);
// 
//             SDL_Delay(FRAME_DELAY);
//         }
// 
//     } catch (const std::exception& error) {
//         std::cerr << "Fatal error: "
//                   << error.what() << '\n';
// 
//         exitCode = 1;
//     }
// 
//     // Завершение SDL text input.
//     if (textInputStarted) {
//         SDL_StopTextInput();
//     }
// 
//     // Остановка компьютера.
//     // Machine должна быть доступна здесь, если нужно
//     // гарантированно вызвать powerOff() после исключения.
//     //
//     // В текущей области видимости machine находится внутри try.
// 
//     // Освобождение SDL.
//     SDL_DestroyTexture(screen);
//     SDL_DestroyRenderer(renderer);
//     SDL_DestroyWindow(window);
// 
//     SDL_Quit();
// 
//     return exitCode;
// }

// #include "hardware/machine.hpp"
// #include "basic.hpp" // TODO: перевести так чтобы процессор сам его читал и это была .bin программа 
// 
// #include <SDL2/SDL.h>
// 
// #include <cstdint>
// #include <exception>
// #include <iostream>
// #include <stdexcept>
// 
// namespace {
// 
// // // можно просто превратить константы и по значениям как trs-80
// // constexpr int screen_width = 640;
// // constexpr int screen_height = 320;
// // constexpr int window_scale = 2;
// 
// // // думаю то же можно константы
// // constexpr std::uint32_t FRAME_DELAY = 16;
// // constexpr std::size_t INSTRUCTIONS_PER_FRAME = 2000;
// 
// } // namespace
// 
// int main(int argc, char* argv[])
// {
//     (void)argc;
//     (void)argv;
// 
//     if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER) != 0) {
//         std::cerr << "SDL initialization failed: "
//                   << SDL_GetError() << '\n';
//         return 1;
//     }
// 
//     int exitCode = 0;
// 
//     SDL_Window* window = nullptr;
//     SDL_Renderer* renderer = nullptr;
//     SDL_Texture* screen = nullptr;
// 
//     try {
//         // Создание окна.
//         window = SDL_CreateWindow(
//             "8080 Home Computer",
//             SDL_WINDOWPOS_CENTERED,
//             SDL_WINDOWPOS_CENTERED,
//             SCREEN_WIDTH * WINDOW_SCALE,
//             SCREEN_HEIGHT * WINDOW_SCALE,
//             SDL_WINDOW_SHOWN
//         );
// 
//         if (!window) {
//             throw std::runtime_error(SDL_GetError());
//         }
// 
//         // Создание renderer.
//         renderer = SDL_CreateRenderer(
//             window,
//             -1,
//             SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
//         );
// 
//         if (!renderer) {
//             renderer = SDL_CreateRenderer(
//                 window,
//                 -1,
//                 SDL_RENDERER_SOFTWARE
//             );
//         }
// 
//         if (!renderer) {
//             throw std::runtime_error(SDL_GetError());
//         }
// 
//         SDL_RenderSetLogicalSize(
//             renderer,
//             SCREEN_WIDTH,
//             SCREEN_HEIGHT
//         );
// 
//         // Создание текстуры.
//         screen = SDL_CreateTexture(
//             renderer,
//             SDL_PIXELFORMAT_ARGB8888,
//             SDL_TEXTUREACCESS_STREAMING,
//             SCREEN_WIDTH,
//             SCREEN_HEIGHT
//         );
// 
//         if (!screen) {
//             throw std::runtime_error(SDL_GetError());
//         }
// 
//         // Создание виртуального компьютера.
//         homecomputer::Machine machine;
// 
//         if (!machine.loadROM("firmware/boot/bootstrap.bin", 0x0000)) {
//             throw std::runtime_error("Failed to load bootstrap ROM");
//         }
// 
//         machine.powerOn();
// 
//         // Инициализация BASIC.
//         homecomputer::BasicInterpreter basic(machine);
// 
//         basic.init();
//         basic.beginInput();
// 
//         bool running = true;
// 
//         SDL_StartTextInput();
// 
//         // Главный цикл.
//         while (running && basic.isRunning()) {
//             SDL_Event event;
// 
//             // Обработка событий SDL.
//             while (SDL_PollEvent(&event)) {
//                 switch (event.type) {
//                 case SDL_QUIT:
//                     running = false;
//                     break;
// 
//                 case SDL_TEXTINPUT:
//                     if (!basic.programRunning()) {
//                         basic.appendInput(event.text.text);
//                     }
//                     break;
// 
//                 case SDL_KEYDOWN:
//                     // Передача клавиш запущенной программе.
//                     if (basic.programRunning()) {
//                         if (event.key.repeat == 0) {
//                             switch (event.key.keysym.sym) {
//                             case SDLK_w:
//                                 machine.keyDown('w');
//                                 break;
// 
//                             case SDLK_a:
//                                 machine.keyDown('a');
//                                 break;
// 
//                             case SDLK_s:
//                                 machine.keyDown('s');
//                                 break;
// 
//                             case SDLK_d:
//                                 machine.keyDown('d');
//                                 break;
// 
//                             default:
//                                 break;
//                             }
//                         }
// 
//                         break;
//                     }
// 
//                     // Обработка клавиш BASIC.
//                     switch (event.key.keysym.sym) {
//                     case SDLK_RETURN:
//                     case SDLK_KP_ENTER:
//                         if (event.key.repeat == 0) {
//                             basic.submitInput();
//                         }
//                         break;
// 
//                     case SDLK_BACKSPACE:
//                         basic.removeInputCharacter();
//                         break;
// 
//                     case SDLK_UP:
//                         if (event.key.repeat == 0) {
//                             basic.historyUp();
//                         }
//                         break;
// 
//                     case SDLK_DOWN:
//                         if (event.key.repeat == 0) {
//                             basic.historyDown();
//                         }
//                         break;
// 
//                     case SDLK_d:
//                         if (event.key.keysym.mod & KMOD_CTRL) {
//                             running = false;
//                         }
//                         break;
// 
//                     case SDLK_ESCAPE:
//                         running = false;
//                         break;
// 
//                     default:
//                         break;
//                     }
//                     break;
// 
//                 default:
//                     break;
//                 }
//             }
// 
//             // Выполнение программы Intel 8080.
//             if (basic.programRunning()) {
//                 machine.run(INSTRUCTIONS_PER_FRAME);
// 
//                 if (machine.programHalted()) {
//                     basic.finishProgram();
//                 }
//             }
// 
//             // Обновление видеопамяти.
//             machine.render();
// 
//             // Передача framebuffer в SDL.
//             SDL_UpdateTexture(
//                 screen,
//                 nullptr,
//                 machine.framebuffer(),
//                 SCREEN_WIDTH * static_cast<int>(sizeof(std::uint32_t))
//             );
// 
//             // Отрисовка кадра.
//             SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
//             SDL_RenderClear(renderer);
// 
//             SDL_RenderCopy(
//                 renderer,
//                 screen,
//                 nullptr,
//                 nullptr
//             );
// 
//             SDL_RenderPresent(renderer);
// 
//             SDL_Delay(FRAME_DELAY);
//         }
// 
//         SDL_StopTextInput();
// 
//         // Остановка виртуального компьютера.
//         machine.powerOff();
// 
//     } catch (const std::exception& error) {
//         std::cerr << "Fatal error: " << error.what() << '\n';
//         exitCode = 1;
//     }
// 
//     // Освобождение ресурсов SDL.
//     SDL_DestroyTexture(screen);
//     SDL_DestroyRenderer(renderer);
//     SDL_DestroyWindow(window);
// 
//     SDL_Quit();
// 
//     return exitCode;
// }
// 
// 
// 
// // // #include "hardware/machine.hpp"
// // // #include "text_screen.hpp"
// // // #include "basic.hpp"
// // // 
// // // #include <SDL2/SDL.h>
// // // #include <SDL2/SDL_syswm.h>
// // // 
// // // #include <cstdint>
// // // #include <exception>
// // // #include <iostream>
// // // #include <string>
// // // #include <cstring>
// // // 
// // // namespace {
// // // 
// // // constexpr int SCREEN_WIDTH = 640;
// // // constexpr int SCREEN_HEIGHT = 320;
// // // constexpr int WINDOW_SCALE = 2;
// // // 
// // // constexpr std::uint32_t FRAME_DELAY = 16;
// // // 
// // // } // namespace
// // // 
// // // int main(int argc, char* argv[])
// // // {
// // //     (void)argc;
// // //     (void)argv;
// // // 
// // //     // 1. Инициализация SDL2.
// // //     if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER) != 0) {
// // //         std::cerr << "SDL initialization failed: "
// // //                   << SDL_GetError() << '\n';
// // //         return 1;
// // //     }
// // // 
// // //     int exitCode = 0;
// // // 
// // //     try {
// // //         // 2. Создание окна.
// // //         SDL_Window* window = SDL_CreateWindow(
// // //             "8080 Home Computer",
// // //             SDL_WINDOWPOS_CENTERED,
// // //             SDL_WINDOWPOS_CENTERED,
// // //             SCREEN_WIDTH * WINDOW_SCALE,
// // //             SCREEN_HEIGHT * WINDOW_SCALE,
// // //             SDL_WINDOW_SHOWN
// // //         );
// // // 
// // //         if (!window) {
// // //             throw std::runtime_error(SDL_GetError());
// // //         }
// // // 
// // //         // 3. Создание renderer.
// // //         SDL_Renderer* renderer = SDL_CreateRenderer(
// // //             window,
// // //             -1,
// // //             SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
// // //         );
// // // 
// // //         if (!renderer) {
// // //             renderer = SDL_CreateRenderer(
// // //                 window,
// // //                 -1,
// // //                 SDL_RENDERER_SOFTWARE
// // //             );
// // //         }
// // // 
// // //         if (!renderer) {
// // //             SDL_DestroyWindow(window);
// // //             throw std::runtime_error(SDL_GetError());
// // //         }
// // // 
// // //         // 4. Создание текстуры для виртуального экрана.
// // //         SDL_Texture* screen = SDL_CreateTexture(
// // //             renderer,
// // //             SDL_PIXELFORMAT_ARGB8888,
// // //             SDL_TEXTUREACCESS_STREAMING,
// // //             SCREEN_WIDTH,
// // //             SCREEN_HEIGHT
// // //         );
// // // 
// // //         if (!screen) {
// // //             SDL_DestroyRenderer(renderer);
// // //             SDL_DestroyWindow(window);
// // //             throw std::runtime_error(SDL_GetError());
// // //         }
// // // 
// // //         SDL_RenderSetLogicalSize(
// // //             renderer,
// // //             SCREEN_WIDTH,
// // //             SCREEN_HEIGHT
// // //         );
// // // 
// // //         // 5. Создание виртуального компьютера.
// // //         homecomputer::Machine machine;
// // //         
// // //         // Загружаем ROM (bootstrap)
// // //         machine.loadROM("firmware/boot/bootstrap.bin", 0x0000);
// // //         machine.powerOn();
// // // 
// // //         // Инициализируем BASIC интерпретатор.
// // //         homecomputer::BasicInterpreter basic(machine);
// // //         basic.init();
// // // 
// // //         // 6. Основной цикл с обновлением фреймов.
// // //         bool running = true;
// // //         std::string input;
// // //         bool first_prompt = true;
// // //         
// // //         SDL_StartTextInput();  // Включаем текстовый ввод
// // // 
// // //         while (running) {
// // //             // Показываем приглашение один раз
// // //             if (first_prompt) {
// // //                 basic.showPrompt();
// // //                 first_prompt = false;
// // //             }
// // //             
// // //             // Обработка SDL2 событий (неблокирующие).
// // //             SDL_Event event;
// // //             while (SDL_PollEvent(&event)) {
// // //                 switch (event.type) {
// // //                     case SDL_QUIT:
// // //                         running = false;
// // //                         break;
// // //                     
// // //                     case SDL_TEXTINPUT:
// // //                         input += event.text.text;
// // //                         break;
// // //                     
// // //                     case SDL_KEYDOWN:
// // //                         if (event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_KP_ENTER) {
// // //                             std::cout << input << "\n";
// // //                             basic.executeCommand(input);
// // //                             input.clear();
// // //                             basic.showPrompt();
// // //                         } else if (event.key.keysym.sym == SDLK_BACKSPACE) {
// // //                             if (!input.empty()) {
// // //                                 input.pop_back();
// // //                                 std::cout << "\b \b";
// // //                                 std::cout.flush();
// // //                             }
// // //                         } else if (event.key.keysym.sym == SDLK_d && (event.key.keysym.mod & KMOD_CTRL)) {
// // //                             // Ctrl+D = выход
// // //                             running = false;
// // //                         }
// // //                         break;
// // //                 }
// // //             }
// // //             
// // //             // Обновляем видео каждый фрейм.
// // //             machine.render();
// // //             
// // //             // Передаём framebuffer в SDL2.
// // //             SDL_UpdateTexture(
// // //                 screen,
// // //                 nullptr,
// // //                 machine.framebuffer(),
// // //                 SCREEN_WIDTH * static_cast<int>(sizeof(std::uint32_t))
// // //             );
// // //             
// // //             // Отображаем кадр.
// // //             SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
// // //             SDL_RenderClear(renderer);
// // //             
// // //             SDL_RenderCopy(
// // //                 renderer,
// // //                 screen,
// // //                 nullptr,
// // //                 nullptr
// // //             );
// // //             
// // //             SDL_RenderPresent(renderer);
// // //             
// // //             // Небольшая задержка для экономии CPU
// // //             SDL_Delay(16);
// // //         }
// // //         
// // //         SDL_StopTextInput();
// // // 
// // //         // 11. Остановка виртуального компьютера.
// // //         machine.powerOff();
// // // 
// // //         // 12. Освобождение ресурсов SDL2.
// // //         SDL_DestroyTexture(screen);
// // //         SDL_DestroyRenderer(renderer);
// // //         SDL_DestroyWindow(window);
// // // 
// // //     } catch (const std::exception& error) {
// // //         std::cerr << "Fatal error: " << error.what() << '\n';
// // //         exitCode = 1;
// // //     }
// // // 
// // //     SDL_Quit();
// // // 
// // //     return exitCode;
// // // }
// // 
// // 
// // 
// // #include "hardware/machine.hpp"
// // #include "text_screen.hpp"
// // #include "basic.hpp"
// // 
// // #include <SDL2/SDL.h>
// // #include <SDL2/SDL_syswm.h>
// // 
// // #include <cstdint>
// // #include <exception>
// // #include <iostream>
// // #include <string>
// // #include <cstring>
// // 
// // namespace {
// // 
// // constexpr int SCREEN_WIDTH = 640;
// // constexpr int SCREEN_HEIGHT = 320;
// // constexpr int WINDOW_SCALE = 2;
// // 
// // constexpr std::uint32_t FRAME_DELAY = 16;
// // 
// // } // namespace
// // 
// // int main(int argc, char* argv[])
// // {
// //     (void)argc;
// //     (void)argv;
// // 
// //     // 1. Инициализация SDL2.
// //     if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER) != 0) {
// //         std::cerr << "SDL initialization failed: "
// //                   << SDL_GetError() << '\n';
// //         return 1;
// //     }
// // 
// //     int exitCode = 0;
// // 
// //     try {
// //         // 2. Создание окна.
// //         SDL_Window* window = SDL_CreateWindow(
// //             "8080 Home Computer",
// //             SDL_WINDOWPOS_CENTERED,
// //             SDL_WINDOWPOS_CENTERED,
// //             SCREEN_WIDTH * WINDOW_SCALE,
// //             SCREEN_HEIGHT * WINDOW_SCALE,
// //             SDL_WINDOW_SHOWN
// //         );
// // 
// //         if (!window) {
// //             throw std::runtime_error(SDL_GetError());
// //         }
// // 
// //         // 3. Создание renderer.
// //         SDL_Renderer* renderer = SDL_CreateRenderer(
// //             window,
// //             -1,
// //             SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
// //         );
// // 
// //         if (!renderer) {
// //             renderer = SDL_CreateRenderer(
// //                 window,
// //                 -1,
// //                 SDL_RENDERER_SOFTWARE
// //             );
// //         }
// // 
// //         if (!renderer) {
// //             SDL_DestroyWindow(window);
// //             throw std::runtime_error(SDL_GetError());
// //         }
// // 
// //         // 4. Создание текстуры для виртуального экрана.
// //         SDL_Texture* screen = SDL_CreateTexture(
// //             renderer,
// //             SDL_PIXELFORMAT_ARGB8888,
// //             SDL_TEXTUREACCESS_STREAMING,
// //             SCREEN_WIDTH,
// //             SCREEN_HEIGHT
// //         );
// // 
// //         if (!screen) {
// //             SDL_DestroyRenderer(renderer);
// //             SDL_DestroyWindow(window);
// //             throw std::runtime_error(SDL_GetError());
// //         }
// // 
// //         SDL_RenderSetLogicalSize(
// //             renderer,
// //             SCREEN_WIDTH,
// //             SCREEN_HEIGHT
// //         );
// // 
// //     //     // 5. Создание виртуального компьютера.
// //     //     homecomputer::Machine machine;
// //     //     
// //     //     // Загружаем ROM (bootstrap)
// //     //     machine.loadROM("firmware/boot/bootstrap.bin", 0x0000);
// //     //     machine.powerOn();
// //     // 
// //     //     // Инициализируем BASIC интерпретатор.
// //     //     homecomputer::BasicInterpreter basic(machine);
// //     //     basic.init();
// //     // 
// //     //     // 6. Основной цикл с обновлением фреймов.
// //     //     bool running = true;
// //     //     std::string input;
// //     //     bool first_prompt = true;
// //     //     
// //     //     SDL_StartTextInput();  // Включаем текстовый ввод
// //     // 
// //     //     while (running) {
// //     //         // Показываем приглашение один раз
// //     //         if (first_prompt) {
// //     //             basic.showPrompt();
// //     //             first_prompt = false;
// //     //         }
// //     //         
// //     //         // Обработка SDL2 событий (неблокирующие).
// //     //         SDL_Event event;
// //     //         while (SDL_PollEvent(&event)) {
// //     //             switch (event.type) {
// //     //                 case SDL_QUIT:
// //     //                     running = false;
// //     //                     break;
// //     //                 
// //     //                 case SDL_TEXTINPUT:
// //     //                     input += event.text.text;
// //     //                     break;
// //     //                 
// //     //                 case SDL_KEYDOWN:
// //     //                     if (event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_KP_ENTER) {
// //     //                         std::cout << input << "\n";
// //     //                         basic.executeCommand(input);
// //     //                         input.clear();
// //     //                         basic.showPrompt();
// //     //                     } else if (event.key.keysym.sym == SDLK_BACKSPACE) {
// //     //                         if (!input.empty()) {
// //     //                             input.pop_back();
// //     //                             std::cout << "\b \b";
// //     //                             std::cout.flush();
// //     //                         }
// //     //                     } else if (event.key.keysym.sym == SDLK_d && (event.key.keysym.mod & KMOD_CTRL)) {
// //     //                         // Ctrl+D = выход
// //     //                         running = false;
// //     //                     }
// //     //                     break;
// //     //             }
// //     //         }
// //     //         
// //     //         // Обновляем видео каждый фрейм.
// //     //         machine.render();
// //     //         
// //     //         // Передаём framebuffer в SDL2.
// //     //         SDL_UpdateTexture(
// //     //             screen,
// //     //             nullptr,
// //     //             machine.framebuffer(),
// //     //             SCREEN_WIDTH * static_cast<int>(sizeof(std::uint32_t))
// //     //         );
// //     //         
// //     //         // Отображаем кадр.
// //     //         SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
// //     //         SDL_RenderClear(renderer);
// //     //         
// //     //         SDL_RenderCopy(
// //     //             renderer,
// //     //             screen,
// //     //             nullptr,
// //     //             nullptr
// //     //         );
// //     //         
// //     //         SDL_RenderPresent(renderer);
// //     //         
// //     //         // Небольшая задержка для экономии CPU
// //     //         SDL_Delay(16);
// //     //     }
// //     //     
// //     //     SDL_StopTextInput();
// //     // 
// //     //     // 11. Остановка виртуального компьютера.
// //     //     machine.powerOff();
// //     // 
// //     //     // 12. Освобождение ресурсов SDL2.
// //     //     SDL_DestroyTexture(screen);
// //     //     SDL_DestroyRenderer(renderer);
// //     //     SDL_DestroyWindow(window);
// //     // 
// //     // } catch (const std::exception& error) {
// //     //     std::cerr << "Fatal error: " << error.what() << '\n';
// //     //     exitCode = 1;
// //     // }
// //     // 
// //     // SDL_Quit();
// // 
// // // Создание виртуального компьютера.
// // homecomputer::Machine machine;
// // 
// // machine.loadROM("firmware/boot/bootstrap.bin", 0x0000);
// // machine.powerOn();
// // 
// // // Инициализация BASIC.
// // homecomputer::BasicInterpreter basic(machine);
// // basic.init();
// // basic.beginInput();
// // 
// // bool running = true;
// // 
// // SDL_StartTextInput();
// // 
// // while (running && basic.isRunning()) {
// //     SDL_Event event;
// // 
// //     while (SDL_PollEvent(&event)) {
// //         switch (event.type) {
// //         case SDL_QUIT:
// //             running = false;
// //             break;
// // 
// //         case SDL_TEXTINPUT:
// //             basic.appendInput(event.text.text);
// //             break;
// // 
// //         case SDL_KEYDOWN:
// //             switch (event.key.keysym.sym) {
// //             case SDLK_RETURN:
// //             case SDLK_KP_ENTER:
// //                 if (event.key.repeat == 0) {
// //                     basic.submitInput();
// //                 }
// //                 break;
// // 
// //             case SDLK_BACKSPACE:
// //                 basic.removeInputCharacter();
// //                 break;
// // 
// //             case SDLK_UP:
// //                 if (event.key.repeat == 0) {
// //                     basic.historyUp();
// //                 }
// //                 break;
// // 
// //             case SDLK_DOWN:
// //                 if (event.key.repeat == 0) {
// //                     basic.historyDown();
// //                 }
// //                 break;
// // 
// //             case SDLK_d:
// //                 if (event.key.keysym.mod & KMOD_CTRL) {
// //                     running = false;
// //                 }
// //                 break;
// // 
// //             case SDLK_ESCAPE:
// //                 running = false;
// //                 break;
// // 
// //             default:
// //                 break;
// //             }
// //             break;
// // 
// //         default:
// //             break;
// //         }
// //     }
// // 
// //     machine.render();
// // 
// //     SDL_UpdateTexture(
// //         screen,
// //         nullptr,
// //         machine.framebuffer(),
// //         SCREEN_WIDTH * static_cast<int>(sizeof(std::uint32_t))
// //     );
// // 
// //     SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
// //     SDL_RenderClear(renderer);
// // 
// //     SDL_RenderCopy(renderer, screen, nullptr, nullptr);
// //     SDL_RenderPresent(renderer);
// // 
// //     SDL_Delay(FRAME_DELAY);
// // }
// // 
// // SDL_StopTextInput();
// // machine.powerOff();
// // 
// // 
// //     return exitCode;
// // }
// 
// 
// // #include "hardware/machine.hpp"
// // #include "basic.hpp"
// // 
// // #include <SDL2/SDL.h>
// // 
// // #include <cstdint>
// // #include <exception>
// // #include <iostream>
// // #include <stdexcept>
// // 
// // namespace {
// // 
// //   constexpr int SCREEN_WIDTH = 640;
// //   constexpr int SCREEN_HEIGHT = 320;
// //   constexpr int WINDOW_SCALE = 2;
// // 
// //   constexpr std::uint32_t FRAME_DELAY = 16;
// // 
// // } // namespace
// // 
// // int main(int argc, char* argv[])
// // {
// //   (void)argc;
// //   (void)argv;
// // 
// //   if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER) != 0) {
// //     std::cerr << "SDL initialization failed: "
// //     << SDL_GetError() << '\n';
// //     return 1;
// //   }
// // 
// //   int exitCode = 0;
// // 
// //   SDL_Window* window = nullptr;
// //   SDL_Renderer* renderer = nullptr;
// //   SDL_Texture* screen = nullptr;
// // 
// //   try {
// //     // Создание окна.
// //     window = SDL_CreateWindow(
// //                               "8080 Home Computer",
// //                               SDL_WINDOWPOS_CENTERED,
// //                               SDL_WINDOWPOS_CENTERED,
// //                               SCREEN_WIDTH * WINDOW_SCALE,
// //                               SCREEN_HEIGHT * WINDOW_SCALE,
// //                               SDL_WINDOW_SHOWN
// //                               );
// // 
// //     if (!window) {
// //       throw std::runtime_error(SDL_GetError());
// //     }
// // 
// //     // Создание renderer.
// //     renderer = SDL_CreateRenderer(
// //                                   window,
// //                                   -1,
// //                                   SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
// //                                   );
// // 
// //     if (!renderer) {
// //       renderer = SDL_CreateRenderer(
// //                                     window,
// //                                     -1,
// //                                     SDL_RENDERER_SOFTWARE
// //                                     );
// //     }
// // 
// //     if (!renderer) {
// //       throw std::runtime_error(SDL_GetError());
// //     }
// // 
// //     SDL_RenderSetLogicalSize(
// //                              renderer,
// //                              SCREEN_WIDTH,
// //                              SCREEN_HEIGHT
// //                              );
// // 
// //     // Создание текстуры.
// //     screen = SDL_CreateTexture(
// //                                renderer,
// //                                SDL_PIXELFORMAT_ARGB8888,
// //                                SDL_TEXTUREACCESS_STREAMING,
// //                                SCREEN_WIDTH,
// //                                SCREEN_HEIGHT
// //                                );
// // 
// //     if (!screen) {
// //       throw std::runtime_error(SDL_GetError());
// //     }
// // 
// //     // Создание виртуального компьютера.
// //     homecomputer::Machine machine;
// // 
// //     machine.loadROM("firmware/boot/bootstrap.bin", 0x0000);
// //     machine.powerOn();
// // 
// //     // Инициализация BASIC.
// //     homecomputer::BasicInterpreter basic(machine);
// //     basic.init();
// //     basic.beginInput();
// // 
// //     bool running = true;
// // 
// //     SDL_StartTextInput();
// // 
// //     // Главный цикл.
// //     while (running && basic.isRunning()) {
// //       SDL_Event event;
// // 
// //       while (SDL_PollEvent(&event)) {
// //         switch (event.type) {
// //         case SDL_QUIT:
// //           running = false;
// //           break;
// // 
// //         // case SDL_TEXTINPUT:
// //         //     basic.appendInput(event.text.text);
// //         //     break;
// //         case SDL_TEXTINPUT:
// //           if (!basic.programRunning()) {
// //             basic.appendInput(event.text.text);
// //           }
// //           break;
// // 
// //         case SDL_KEYDOWN:
// //           if (basic.programRunning()) {
// //             if (event.key.repeat == 0) {
// //               switch (event.key.keysym.sym) {
// //               case SDLK_w:
// //                 machine.keyDown('w');
// //                 break;
// //               case SDLK_a:
// //                 machine.keyDown('a');
// //                 break;
// //               case SDLK_s:
// //                 machine.keyDown('s');
// //                 break;
// //               case SDLK_d:
// //                 machine.keyDown('d');
// //                 break;
// //               default:
// //                 break;
// //               }
// //             }
// //             break;
// //           }
// // 
// //           switch (event.key.keysym.sym) {
// //           case SDLK_RETURN:
// //           case SDLK_KP_ENTER:
// //             if (event.key.repeat == 0) {
// //               basic.submitInput();
// //             }
// //             break;
// // 
// //           case SDLK_BACKSPACE:
// //             basic.removeInputCharacter();
// //             break;
// // 
// //           case SDLK_UP:
// //             if (event.key.repeat == 0) {
// //               basic.historyUp();
// //             }
// //             break;
// // 
// //           case SDLK_DOWN:
// //             if (event.key.repeat == 0) {
// //               basic.historyDown();
// //             }
// //             break;
// // 
// //           case SDLK_d:
// //             if (event.key.keysym.mod & KMOD_CTRL) {
// //               running = false;
// //             }
// //             break;
// // 
// //           case SDLK_ESCAPE:
// //             running = false;
// //             break;
// // 
// //           default:
// //             break;
// //           }
// //           break;
// // 
// //         default:
// //           break;
// //         }
// //       }
// // 
// //       // Обновление видеопамяти.
// //       machine.render();
// // 
// //       // Передача framebuffer в SDL.
// //       SDL_UpdateTexture(
// //                         screen,
// //                         nullptr,
// //                         machine.framebuffer(),
// //                         SCREEN_WIDTH * static_cast<int>(sizeof(std::uint32_t))
// //                         );
// // 
// //       // Отрисовка кадра.
// //       SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
// //       SDL_RenderClear(renderer);
// // 
// //       SDL_RenderCopy(
// //                      renderer,
// //                      screen,
// //                      nullptr,
// //                      nullptr
// //                      );
// // 
// //       SDL_RenderPresent(renderer);
// // 
// //       SDL_Delay(FRAME_DELAY);
// //     }
// // 
// //     SDL_StopTextInput();
// // 
// //     // Остановка виртуального компьютера.
// //     machine.powerOff();
// // 
// //   } catch (const std::exception& error) {
// //     std::cerr << "Fatal error: " << error.what() << '\n';
// //     exitCode = 1;
// //   }
// // 
// //   // Освобождение ресурсов SDL.
// //   SDL_DestroyTexture(screen);
// //   SDL_DestroyRenderer(renderer);
// //   SDL_DestroyWindow(window);
// // 
// //   SDL_Quit();
// // 
// //   return exitCode;
// // }
