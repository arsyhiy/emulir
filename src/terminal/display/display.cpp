#include "display.hpp"
#include "terminal/crt/crt.hpp"

#include <algorithm>
#include <array>
#include <iostream>

namespace terminal {

  namespace {

    constexpr int CELL_WIDTH = 8;
    constexpr int CELL_HEIGHT = 12;
    constexpr int FONT_WIDTH = 5;
    constexpr int FONT_HEIGHT = 7;

    constexpr int SCREEN_OFFSET_Y =
      (Display::SCREEN_HEIGHT - CRT::HEIGHT * CELL_HEIGHT) / 2;

    constexpr std::uint32_t COLOR_BACKGROUND = 0xFF101010;
    constexpr std::uint32_t COLOR_FOREGROUND = 0xFFB8D8B8;

    using Glyph = std::array<std::uint8_t, FONT_HEIGHT>;

    Glyph getGlyph(char character)
    {
      if (character >= 'a' && character <= 'z') {
        character = static_cast<char>(character - 'a' + 'A');
      }

      switch (character) {

      case 'A': return {14, 17, 17, 31, 17, 17, 17};
      case 'B': return {30, 17, 17, 30, 17, 17, 30};
      case 'C': return {14, 17, 16, 16, 16, 17, 14};
      case 'D': return {30, 17, 17, 17, 17, 17, 30};
      case 'E': return {31, 16, 16, 30, 16, 16, 31};
      case 'F': return {31, 16, 16, 30, 16, 16, 16};
      case 'G': return {14, 17, 16, 23, 17, 17, 15};
      case 'H': return {17, 17, 17, 31, 17, 17, 17};
      case 'I': return {14, 4, 4, 4, 4, 4, 14};
      case 'J': return {7, 2, 2, 2, 18, 18, 12};
      case 'K': return {17, 18, 20, 24, 20, 18, 17};
      case 'L': return {16, 16, 16, 16, 16, 16, 31};
      case 'M': return {17, 27, 21, 21, 17, 17, 17};
      case 'N': return {17, 25, 21, 19, 17, 17, 17};
      case 'O': return {14, 17, 17, 17, 17, 17, 14};
      case 'P': return {30, 17, 17, 30, 16, 16, 16};
      case 'Q': return {14, 17, 17, 17, 21, 18, 13};
      case 'R': return {30, 17, 17, 30, 20, 18, 17};
      case 'S': return {15, 16, 16, 14, 1, 1, 30};
      case 'T': return {31, 4, 4, 4, 4, 4, 4};
      case 'U': return {17, 17, 17, 17, 17, 17, 14};
      case 'V': return {17, 17, 17, 17, 17, 10, 4};
      case 'W': return {17, 17, 17, 21, 21, 21, 10};
      case 'X': return {17, 17, 10, 4, 10, 17, 17};
      case 'Y': return {17, 17, 10, 4, 4, 4, 4};
      case 'Z': return {31, 1, 2, 4, 8, 16, 31};

      case '0': return {14, 17, 19, 21, 25, 17, 14};
      case '1': return {4, 12, 4, 4, 4, 4, 14};
      case '2': return {14, 17, 1, 2, 4, 8, 31};
      case '3': return {30, 1, 1, 14, 1, 1, 30};
      case '4': return {2, 6, 10, 18, 31, 2, 2};
      case '5': return {31, 16, 16, 30, 1, 1, 30};
      case '6': return {14, 16, 16, 30, 17, 17, 14};
      case '7': return {31, 1, 2, 4, 8, 8, 8};
      case '8': return {14, 17, 17, 14, 17, 17, 14};
      case '9': return {14, 17, 17, 15, 1, 1, 14};

      case '.': return {0, 0, 0, 0, 0, 6, 6};
      case ',': return {0, 0, 0, 0, 6, 6, 4};
      case ':': return {0, 6, 6, 0, 6, 6, 0};
      case ';': return {0, 6, 6, 0, 6, 6, 4};
      case '-': return {0, 0, 0, 31, 0, 0, 0};
      case '_': return {0, 0, 0, 0, 0, 0, 31};
      case '+': return {0, 4, 4, 31, 4, 4, 0};
      case '=': return {0, 31, 0, 31, 0, 0, 0};
      case '/': return {1, 2, 2, 4, 8, 8, 16};
      case '\\': return {16, 8, 8, 4, 2, 2, 1};
      case '!': return {4, 4, 4, 4, 4, 0, 4};
      case '?': return {14, 17, 1, 2, 4, 0, 4};
      case '(': return {2, 4, 8, 8, 8, 4, 2};
      case ')': return {8, 4, 2, 2, 2, 4, 8};
      case '[': return {14, 8, 8, 8, 8, 8, 14};
      case ']': return {14, 2, 2, 2, 2, 2, 14};
      case '<': return {2, 4, 8, 16, 8, 4, 2};
      case '>': return {8, 4, 2, 1, 2, 4, 8};
      case '*': return {0, 17, 10, 31, 10, 17, 0};
      case '#': return {10, 31, 10, 10, 31, 10, 0};
      case '%': return {17, 2, 4, 8, 17, 0, 0};
      case '\'': return {4, 4, 8, 0, 0, 0, 0};
      case '"': return {10, 10, 20, 0, 0, 0, 0};
      case ' ': return {0, 0, 0, 0, 0, 0, 0};

      default:
        return {14, 17, 1, 2, 4, 0, 4};
      }
    }

  } // namespace

  Display::~Display()
  {
    exit_display();
  }

  int Display::initial_display()
  {
    if (initialized_) {

      return 0;
    }

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER) != 0) {
      std::cerr << "SDL initialization failed: "
      << SDL_GetError() << '\n';
      return -1;
    }

    initialized_ = true;

    window_ = SDL_CreateWindow(
                               "ADM-3A Terminal",
                               SDL_WINDOWPOS_CENTERED,
                               SDL_WINDOWPOS_CENTERED,
                               SCREEN_WIDTH * WINDOW_SCALE,
                               SCREEN_HEIGHT * WINDOW_SCALE,
                               SDL_WINDOW_SHOWN
                               );

    if (!window_) {
      std::cerr << "Window creation failed: "
      << SDL_GetError() << '\n';
      exit_display();
      return -1;
    }

    renderer_ = SDL_CreateRenderer(
                                   window_,
                                   -1,
                                   SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
                                   );

    if (!renderer_) {
      renderer_ = SDL_CreateRenderer(
                                     window_,
                                     -1,
                                     SDL_RENDERER_SOFTWARE
                                     );
    }

    if (!renderer_) {
      std::cerr << "Renderer creation failed: "
      << SDL_GetError() << '\n';
      exit_display();
      return -1;
    }

    SDL_RenderSetLogicalSize(
                             renderer_,
                             SCREEN_WIDTH,
                             SCREEN_HEIGHT
                             );

    screen_ = SDL_CreateTexture(
                                renderer_,
                                SDL_PIXELFORMAT_ARGB8888,
                                SDL_TEXTUREACCESS_STREAMING,
                                SCREEN_WIDTH,
                                SCREEN_HEIGHT
                                );

    if (!screen_) {
      std::cerr << "Texture creation failed: "
      << SDL_GetError() << '\n';
      exit_display();
      return -1;
    }

    initialized_ = true;
    return 0;
  }

  int Display::update_display(const std::uint32_t* framebuffer)
  {
    if (!initialized_ || !framebuffer) {
      return -1;
    }

    SDL_UpdateTexture(
                      screen_,
                      nullptr,
                      framebuffer,
                      SCREEN_WIDTH * static_cast<int>(sizeof(std::uint32_t))
                      );

    SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
    SDL_RenderClear(renderer_);

    SDL_RenderCopy(renderer_, screen_, nullptr, nullptr);
    SDL_RenderPresent(renderer_);

    return 0;
  }

  void Display::renderCRT(const CRT& crt)
  {
    pixels_.fill(COLOR_BACKGROUND);

    for (std::size_t y = 0; y < CRT::HEIGHT; ++y) {
      for (std::size_t x = 0; x < CRT::WIDTH; ++x) {

        const char character = crt.characterAt(x, y);
        const Glyph glyph = getGlyph(character);

        const int cellX = static_cast<int>(x) * CELL_WIDTH;
        const int cellY =
          SCREEN_OFFSET_Y + static_cast<int>(y) * CELL_HEIGHT;

        const bool cursor =
          x == crt.cursorX() && y == crt.cursorY();

        for (int gy = 0; gy < FONT_HEIGHT; ++gy) {
          for (int gx = 0; gx < FONT_WIDTH; ++gx) {

            const bool pixel =
              (glyph[gy] & (1U << (FONT_WIDTH - 1 - gx))) != 0;

            if (!pixel) {
              continue;
            }

            const int px = cellX + gx + 1;
            const int py = cellY + gy + 2;

            if (px >= 0 && px < SCREEN_WIDTH &&
                py >= 0 && py < SCREEN_HEIGHT) {

              pixels_[py * SCREEN_WIDTH + px] =
                COLOR_FOREGROUND;
            }
          }
        }

        // Подчёркивание текущей позиции курсора.
        if (cursor) {
          const int cursorY = cellY + CELL_HEIGHT - 2;

          for (int gx = 1; gx < CELL_WIDTH - 1; ++gx) {
            const int px = cellX + gx;

            if (cursorY >= 0 && cursorY < SCREEN_HEIGHT) {
              pixels_[cursorY * SCREEN_WIDTH + px] =
                COLOR_FOREGROUND;
            }
          }
        }
      }
    }
  }

  int Display::update_display(const CRT& crt)
  {
    if (!initialized_) {
      return -1;
    }

    renderCRT(crt);

    SDL_UpdateTexture(
                      screen_,
                      nullptr,
                      pixels_.data(),
                      SCREEN_WIDTH * static_cast<int>(sizeof(std::uint32_t))
                      );

    SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
    SDL_RenderClear(renderer_);

    SDL_RenderCopy(renderer_, screen_, nullptr, nullptr);
    SDL_RenderPresent(renderer_);

    return 0;
  }

  int Display::exit_display()
  {
    if (screen_) {
      SDL_DestroyTexture(screen_);
      screen_ = nullptr;
    }

    if (renderer_) {
      SDL_DestroyRenderer(renderer_);
      renderer_ = nullptr;
    }

    if (window_) {
      SDL_DestroyWindow(window_);
      window_ = nullptr;
    }

    if (initialized_) {
      SDL_StopTextInput();
      SDL_Quit();
      initialized_ = false;
    }

    return 0;
  }

} // namespace terminal


// #include "display.hpp"
// 
// #include <iostream>
// 
// namespace terminal {
// 
// Display::~Display()
// {
//     exit_display();
// }
// 
// int Display::initial_display()
// {
//     if (initialized_) {
//         return 0;
//     }
// 
//     if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER) != 0) {
//         std::cerr << "SDL initialization failed: "
//                   << SDL_GetError() << '\n';
//         return -1;
//     }
// 
//     window_ = SDL_CreateWindow(
//         "ADM-3A Terminal",
//         SDL_WINDOWPOS_CENTERED,
//         SDL_WINDOWPOS_CENTERED,
//         SCREEN_WIDTH * WINDOW_SCALE,
//         SCREEN_HEIGHT * WINDOW_SCALE,
//         SDL_WINDOW_SHOWN
//     );
// 
//     if (!window_) {
//         std::cerr << "Window creation failed: "
//                   << SDL_GetError() << '\n';
//         exit_display();
//         return -1;
//     }
// 
//     renderer_ = SDL_CreateRenderer(
//         window_,
//         -1,
//         SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
//     );
// 
//     if (!renderer_) {
//         renderer_ = SDL_CreateRenderer(
//             window_,
//             -1,
//             SDL_RENDERER_SOFTWARE
//         );
//     }
// 
//     if (!renderer_) {
//         std::cerr << "Renderer creation failed: "
//                   << SDL_GetError() << '\n';
//         exit_display();
//         return -1;
//     }
// 
//     SDL_RenderSetLogicalSize(
//         renderer_,
//         SCREEN_WIDTH,
//         SCREEN_HEIGHT
//     );
// 
//     screen_ = SDL_CreateTexture(
//         renderer_,
//         SDL_PIXELFORMAT_ARGB8888,
//         SDL_TEXTUREACCESS_STREAMING,
//         SCREEN_WIDTH,
//         SCREEN_HEIGHT
//     );
// 
//     if (!screen_) {
//         std::cerr << "Texture creation failed: "
//                   << SDL_GetError() << '\n';
//         exit_display();
//         return -1;
//     }
// 
//     initialized_ = true;
//     return 0;
// }
// 
// int Display::update_display(const std::uint32_t* framebuffer)
// {
//     if (!initialized_ || !framebuffer) {
//         return -1;
//     }
// 
//     SDL_UpdateTexture(
//         screen_,
//         nullptr,
//         framebuffer,
//         SCREEN_WIDTH * static_cast<int>(sizeof(std::uint32_t))
//     );
// 
//     SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
//     SDL_RenderClear(renderer_);
// 
//     SDL_RenderCopy(
//         renderer_,
//         screen_,
//         nullptr,
//         nullptr
//     );
// 
//     SDL_RenderPresent(renderer_);
// 
//     return 0;
// }
// 
// int Display::exit_display()
// {
//     if (screen_) {
//         SDL_DestroyTexture(screen_);
//         screen_ = nullptr;
//     }
// 
//     if (renderer_) {
//         SDL_DestroyRenderer(renderer_);
//         renderer_ = nullptr;
//     }
// 
//     if (window_) {
//         SDL_DestroyWindow(window_);
//         window_ = nullptr;
//     }
// 
//     if (initialized_) {
//         SDL_Quit();
//         initialized_ = false;
//     }
// 
//     return 0;
// }
// 
// } // namespace terminal
