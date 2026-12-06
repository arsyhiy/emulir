#define GL_GLEXT_PROTOTYPES

#include "display.hpp"
#include "terminal/crt/crt.hpp"

#include <SDL2/SDL_opengl.h>

#include <algorithm>
#include <array>
#include <iostream>
#include <string>

namespace terminal {

namespace {

constexpr int CELL_WIDTH = 8;
constexpr int CELL_HEIGHT = 12;

constexpr int FONT_WIDTH = 5;
constexpr int FONT_HEIGHT = 7;

constexpr int SCREEN_X = 80;
constexpr int SCREEN_Y = 72;

constexpr std::uint32_t COLOR_CASE = 0xFFC5B69A;
constexpr std::uint32_t COLOR_BEZEL = 0xFF746B5D;
constexpr std::uint32_t COLOR_FOREGROUND = 0xFFC5E5E8;

using Glyph = std::array<std::uint8_t, FONT_HEIGHT>;

Glyph getGlyph(char c)
{
    if (c >= 'a' && c <= 'z') {
        c = static_cast<char>(c - 'a' + 'A');
    }

    switch (c) {
    case 'A': return {14,17,17,31,17,17,17};
    case 'B': return {30,17,17,30,17,17,30};
    case 'C': return {14,17,16,16,16,17,14};
    case 'D': return {30,17,17,17,17,17,30};
    case 'E': return {31,16,16,30,16,16,31};
    case 'F': return {31,16,16,30,16,16,16};
    case 'G': return {14,17,16,23,17,17,15};
    case 'H': return {17,17,17,31,17,17,17};
    case 'I': return {14,4,4,4,4,4,14};
    case 'J': return {7,2,2,2,18,18,12};
    case 'K': return {17,18,20,24,20,18,17};
    case 'L': return {16,16,16,16,16,16,31};
    case 'M': return {17,27,21,21,17,17,17};
    case 'N': return {17,25,21,19,17,17,17};
    case 'O': return {14,17,17,17,17,17,14};
    case 'P': return {30,17,17,30,16,16,16};
    case 'Q': return {14,17,17,17,21,18,13};
    case 'R': return {30,17,17,30,20,18,17};
    case 'S': return {15,16,16,14,1,1,30};
    case 'T': return {31,4,4,4,4,4,4};
    case 'U': return {17,17,17,17,17,17,14};
    case 'V': return {17,17,17,17,17,10,4};
    case 'W': return {17,17,17,21,21,21,10};
    case 'X': return {17,17,10,4,10,17,17};
    case 'Y': return {17,17,10,4,4,4,4};
    case 'Z': return {31,1,2,4,8,16,31};

    case '0': return {14,17,19,21,25,17,14};
    case '1': return {4,12,4,4,4,4,14};
    case '2': return {14,17,1,2,4,8,31};
    case '3': return {30,1,1,14,1,1,30};
    case '4': return {2,6,10,18,31,2,2};
    case '5': return {31,16,16,30,1,1,30};
    case '6': return {14,16,16,30,17,17,14};
    case '7': return {31,1,2,4,8,8,8};
    case '8': return {14,17,17,14,17,17,14};
    case '9': return {14,17,17,15,1,1,14};

    case '.': return {0,0,0,0,0,6,6};
    case ',': return {0,0,0,0,6,6,4};
    case ':': return {0,6,6,0,6,6,0};
    case ';': return {0,6,6,0,6,6,4};
    case '-': return {0,0,0,31,0,0,0};
    case '_': return {0,0,0,0,0,0,31};
    case '+': return {0,4,4,31,4,4,0};
    case '=': return {0,31,0,31,0,0,0};
    case '/': return {1,2,2,4,8,8,16};
    case '\\': return {16,8,8,4,2,2,1};
    case '!': return {4,4,4,4,4,0,4};
    case '?': return {14,17,1,2,4,0,4};
    case '(': return {2,4,8,8,8,4,2};
    case ')': return {8,4,2,2,2,4,8};
    case '[': return {14,8,8,8,8,8,14};
    case ']': return {14,2,2,2,2,2,14};
    case '<': return {2,4,8,16,8,4,2};
    case '>': return {8,4,2,1,2,4,8};
    case '*': return {0,17,10,31,10,17,0};
    case '#': return {10,31,10,10,31,10,0};
    case '%': return {17,2,4,8,17,0,0};
    case '\'': return {4,4,8,0,0,0,0};
    case '"': return {10,10,20,0,0,0,0};
    case ' ': return {0,0,0,0,0,0,0};

    default: return {14,17,1,2,4,0,4};
    }
}

const char* VERTEX_SHADER = R"GLSL(
#version 120

varying vec2 uv;

void main()
{
    gl_Position = gl_Vertex;
    uv = gl_MultiTexCoord0.xy;
}
)GLSL";

const char* FRAGMENT_SHADER = R"GLSL(
#version 120

uniform sampler2D screenTexture;
uniform vec2 resolution;

varying vec2 uv;

void main()
{
    vec2 p = uv * 2.0 - 1.0;

    // Небольшая выпуклость кинескопа
    float curvature = 0.035;
    p *= 1.0 + curvature * dot(p, p);

    vec2 curvedUV = p * 0.5 + 0.5;

    if (curvedUV.x < 0.0 || curvedUV.x > 1.0 ||
        curvedUV.y < 0.0 || curvedUV.y > 1.0) {
        gl_FragColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }

    vec3 color = texture2D(screenTexture, curvedUV).rgb;

    // Горизонтальные строки
    float scanline = 0.94 + 0.06 *
        sin(curvedUV.y * resolution.y * 3.14159265);

    color *= scanline;

    // Затемнение краёв
    float vignette = 1.0 - 0.18 *
        dot(p * 0.5, p * 0.5);

    color *= vignette;

    gl_FragColor = vec4(color, 1.0);
}
)GLSL";

GLuint compileShader(GLenum type, const char* source)
{
    GLuint shader = glCreateShader(type);

    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (!success) {
        GLint length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);

        std::string log(static_cast<std::size_t>(length), '\0');
        glGetShaderInfoLog(shader, length, nullptr, log.data());

        std::cerr << "Shader compilation failed:\n"
                  << log << '\n';

        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

} // namespace

Display::~Display()
{
    exit_display();
}

// ------------------------------------------------------------
// OpenGL initialization
// ------------------------------------------------------------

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

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 0);

    // window_ = SDL_CreateWindow(
    //     "ADM-3A CRT",
    //     SDL_WINDOWPOS_CENTERED,
    //     SDL_WINDOWPOS_CENTERED,
    //     1200,
    //     660,
    //     SDL_WINDOW_OPENGL |
    //     SDL_WINDOW_SHOWN |
    //     SDL_WINDOW_FULLSCREEN_DESKTOP
    // );
    // 
    // if (window_) {
    //     fullscreen_ = true;
    // } else {
    //     std::cerr << "Fullscreen creation failed: "
    //               << SDL_GetError() << '\n';
    // 
    //     window_ = SDL_CreateWindow(
    //         "ADM-3A CRT",
    //         SDL_WINDOWPOS_CENTERED,
    //         SDL_WINDOWPOS_CENTERED,
    //         1200,
    //         660,
    //         SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN
    //     );
    // 
    //     fullscreen_ = false;
    // }

window_ = SDL_CreateWindow(
    "ADM-3A CRT",
    SDL_WINDOWPOS_CENTERED,
    SDL_WINDOWPOS_CENTERED,
    1200,
    660,
    SDL_WINDOW_OPENGL |
    SDL_WINDOW_SHOWN |
    SDL_WINDOW_RESIZABLE
);

fullscreen_ = false;

if (!window_) {
    std::cerr << "Window creation failed: "
              << SDL_GetError() << '\n';

    SDL_Quit();
    return -1;
}

    if (!window_) {
        std::cerr << "Window creation failed: "
                  << SDL_GetError() << '\n';
        SDL_Quit();
        return -1;
    }

    glContext_ = SDL_GL_CreateContext(window_);

    if (!glContext_) {
        std::cerr << "OpenGL context creation failed: "
                  << SDL_GetError() << '\n';
        exit_display();
        return -1;
    }

    SDL_GL_MakeCurrent(window_, glContext_);
    SDL_GL_SetSwapInterval(1);

    std::cout << "OpenGL: "
              << glGetString(GL_VERSION) << '\n';

    glViewport(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    glGenTextures(1, &texture_);
    glBindTexture(GL_TEXTURE_2D, texture_);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    if (!createShaderProgram()) {
        exit_display();
        return -1;
    }

    initialized_ = true;
    SDL_StartTextInput();

    return 0;
}

// ------------------------------------------------------------
// Shader program
// ------------------------------------------------------------

bool Display::createShaderProgram()
{
    GLuint vertex = compileShader(GL_VERTEX_SHADER, VERTEX_SHADER);
    if (!vertex) {
        return false;
    }

    GLuint fragment = compileShader(GL_FRAGMENT_SHADER, FRAGMENT_SHADER);
    if (!fragment) {
        glDeleteShader(vertex);
        return false;
    }

    shaderProgram_ = glCreateProgram();

    glAttachShader(shaderProgram_, vertex);
    glAttachShader(shaderProgram_, fragment);
    glLinkProgram(shaderProgram_);

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint success = GL_FALSE;
    glGetProgramiv(shaderProgram_, GL_LINK_STATUS, &success);

    if (!success) {
        GLint length = 0;
        glGetProgramiv(shaderProgram_, GL_INFO_LOG_LENGTH, &length);

        std::string log(static_cast<std::size_t>(length), '\0');
        glGetProgramInfoLog(shaderProgram_, length, nullptr, log.data());

        std::cerr << "Shader linking failed:\n"
                  << log << '\n';

        glDeleteProgram(shaderProgram_);
        shaderProgram_ = 0;
        return false;
    }

    return true;
}

// ------------------------------------------------------------
// Fullscreen controls
// ------------------------------------------------------------

void Display::updateFullscreenHotkeys()
{
    const Uint8* keys = SDL_GetKeyboardState(nullptr);

    const bool f11Down = keys[SDL_SCANCODE_F11];
    const bool escapeDown = keys[SDL_SCANCODE_ESCAPE];

    if (f11Down && !f11WasDown_) {
        fullscreen_ = !fullscreen_;

        if (SDL_SetWindowFullscreen(
                window_,
                fullscreen_ ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0
            ) != 0) {

            std::cerr << "Fullscreen toggle failed: "
                      << SDL_GetError() << '\n';

            fullscreen_ = !fullscreen_;
        }
    }

    if (escapeDown && !escapeWasDown_ && fullscreen_) {
        fullscreen_ = false;

        if (SDL_SetWindowFullscreen(window_, 0) != 0) {
            std::cerr << "Leaving fullscreen failed: "
                      << SDL_GetError() << '\n';
            fullscreen_ = true;
        }
    }

    f11WasDown_ = f11Down;
    escapeWasDown_ = escapeDown;
}

// ------------------------------------------------------------
// OpenGL texture rendering
// ------------------------------------------------------------

void Display::renderTexture(const std::uint32_t* pixels)
{
    if (!pixels) {
        return;
    }

    int width = 0;
    int height = 0;
    SDL_GL_GetDrawableSize(window_, &width, &height);

    glViewport(0, 0, width, height);

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture_);

    // На little-endian системах ARGB8888 в памяти соответствует BGRA.
    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA,
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        0,
        GL_BGRA,
        GL_UNSIGNED_BYTE,
        pixels
    );

    glUseProgram(shaderProgram_);

    GLint textureLocation =
        glGetUniformLocation(shaderProgram_, "screenTexture");

    GLint resolutionLocation =
        glGetUniformLocation(shaderProgram_, "resolution");

    glUniform1i(textureLocation, 0);
    glUniform2f(
        resolutionLocation,
        static_cast<float>(SCREEN_WIDTH),
        static_cast<float>(SCREEN_HEIGHT)
    );

    glEnable(GL_TEXTURE_2D);

    glBegin(GL_QUADS);

    glTexCoord2f(0.0f, 1.0f);
    glVertex2f(-1.0f, -1.0f);

    glTexCoord2f(1.0f, 1.0f);
    glVertex2f(1.0f, -1.0f);

    glTexCoord2f(1.0f, 0.0f);
    glVertex2f(1.0f, 1.0f);

    glTexCoord2f(0.0f, 0.0f);
    glVertex2f(-1.0f, 1.0f);

    glEnd();

    glUseProgram(0);

    SDL_GL_SwapWindow(window_);
}

// ------------------------------------------------------------
// Framebuffer
// ------------------------------------------------------------

int Display::update_display(const std::uint32_t* framebuffer)
{
    if (!initialized_ || !framebuffer) {
        return -1;
    }

    updateFullscreenHotkeys();
    renderTexture(framebuffer);

    return 0;
}

// ------------------------------------------------------------
// CRT rendering
// ------------------------------------------------------------

void Display::renderCRT(const CRT& crt)
{
    pixels_.fill(COLOR_CASE);

    auto setPixel = [&](int x, int y, std::uint32_t color) {
        if (x >= 0 && x < SCREEN_WIDTH &&
            y >= 0 && y < SCREEN_HEIGHT) {
            pixels_[y * SCREEN_WIDTH + x] = color;
        }
    };

    auto fillRect = [&](int x, int y, int w, int h,
                        std::uint32_t color) {
        for (int py = y; py < y + h; ++py) {
            for (int px = x; px < x + w; ++px) {
                setPixel(px, py, color);
            }
        }
    };

    // Рамка экрана
    fillRect(48, 32, 704, 352, COLOR_BEZEL);
    fillRect(60, 44, 680, 328, 0xFF292B27);

    // Стекло
    constexpr int SX = 68;
    constexpr int SY = 52;
    constexpr int SW = 664;
    constexpr int SH = 332;
    constexpr int RADIUS = 48;

    for (int y = SY; y < SY + SH; ++y) {
        for (int x = SX; x < SX + SW; ++x) {

            const int nx = std::clamp(
                x, SX + RADIUS, SX + SW - RADIUS
            );

            const int ny = std::clamp(
                y, SY + RADIUS, SY + SH - RADIUS
            );

            const int dx = x - nx;
            const int dy = y - ny;

            if (dx * dx + dy * dy > RADIUS * RADIUS) {
                continue;
            }

            const float px =
                static_cast<float>(x - (SX + SW / 2)) / (SW / 2);

            const float py =
                static_cast<float>(y - (SY + SH / 2)) / (SH / 2);

            const float distance = std::sqrt(px * px + py * py);

            const int shade = std::clamp(
                137 - static_cast<int>(distance * 18.0f),
                105,
                140
            );

            const std::uint32_t color =
                0xFF000000 |
                (static_cast<std::uint32_t>(shade) << 16) |
                (static_cast<std::uint32_t>(shade + 3) << 8) |
                static_cast<std::uint32_t>(shade + 4);

            setPixel(x, y, color);
        }
    }

    // Символы
    for (std::size_t y = 0; y < CRT::HEIGHT; ++y) {
        for (std::size_t x = 0; x < CRT::WIDTH; ++x) {

            const Glyph glyph = getGlyph(crt.characterAt(x, y));

            const int cellX =
                SCREEN_X + static_cast<int>(x) * CELL_WIDTH;

            const int cellY =
                SCREEN_Y + static_cast<int>(y) * CELL_HEIGHT;

            for (int gy = 0; gy < FONT_HEIGHT; ++gy) {
                for (int gx = 0; gx < FONT_WIDTH; ++gx) {

                    const bool pixel =
                        (glyph[gy] &
                         (1U << (FONT_WIDTH - 1 - gx))) != 0;

                    if (pixel) {
                        setPixel(
                            cellX + gx + 1,
                            cellY + gy + 2,
                            COLOR_FOREGROUND
                        );
                    }
                }
            }

            // Курсор
            if (x == crt.cursorX() && y == crt.cursorY()) {
                const int cursorY = cellY + CELL_HEIGHT - 2;

                for (int gx = 1; gx < CELL_WIDTH - 1; ++gx) {
                    setPixel(
                        cellX + gx,
                        cursorY,
                        COLOR_FOREGROUND
                    );
                }
            }
        }
    }

    fillRect(48, 392, 704, 12, COLOR_BEZEL);
}

// ------------------------------------------------------------
// CRT update
// ------------------------------------------------------------

int Display::update_display(const CRT& crt)
{
    if (!initialized_) {
        return -1;
    }

    updateFullscreenHotkeys();
    renderCRT(crt);
    renderTexture(pixels_.data());

    return 0;
}

// ------------------------------------------------------------
// Shutdown
// ------------------------------------------------------------

int Display::exit_display()
{
    if (glContext_) {
        SDL_GL_MakeCurrent(window_, glContext_);

        if (texture_) {
            glDeleteTextures(1, &texture_);
            texture_ = 0;
        }

        if (shaderProgram_) {
            glDeleteProgram(shaderProgram_);
            shaderProgram_ = 0;
        }

        SDL_GL_DeleteContext(glContext_);
        glContext_ = nullptr;
    }

    if (window_) {
        SDL_DestroyWindow(window_);
        window_ = nullptr;
    }

    if (initialized_ || SDL_WasInit(0) != 0) {
        SDL_StopTextInput();
        SDL_Quit();
    }

    initialized_ = false;

    return 0;
}

} // namespace terminal



// #define GL_GLEXT_PROTOTYPES
// 
// #include "display.hpp"
// #include "terminal/crt/crt.hpp"
// 
// #include <SDL2/SDL_opengl.h>
// 
// #include <algorithm>
// #include <array>
// #include <cmath>
// #include <iostream>
// 
// namespace terminal {
// 
// namespace {
// 
// constexpr int CELL_WIDTH = 8;
// constexpr int CELL_HEIGHT = 12;
// 
// constexpr int FONT_WIDTH = 5;
// constexpr int FONT_HEIGHT = 7;
// 
// constexpr int SCREEN_X = 80;
// constexpr int SCREEN_Y = 72;
// 
// constexpr std::uint32_t COLOR_CASE = 0xFFC5B69A;
// constexpr std::uint32_t COLOR_BEZEL = 0xFF746B5D;
// 
// constexpr std::uint32_t COLOR_FOREGROUND = 0xFFC5E5E8;
// 
// using Glyph = std::array<std::uint8_t, FONT_HEIGHT>;
// 
// Glyph getGlyph(char character)
// {
//     if (character >= 'a' && character <= 'z') {
//         character = static_cast<char>(character - 'a' + 'A');
//     }
// 
//     switch (character) {
// 
//     case 'A': return {14, 17, 17, 31, 17, 17, 17};
//     case 'B': return {30, 17, 17, 30, 17, 17, 30};
//     case 'C': return {14, 17, 16, 16, 16, 17, 14};
//     case 'D': return {30, 17, 17, 17, 17, 17, 30};
//     case 'E': return {31, 16, 16, 30, 16, 16, 31};
//     case 'F': return {31, 16, 16, 30, 16, 16, 16};
//     case 'G': return {14, 17, 16, 23, 17, 17, 15};
//     case 'H': return {17, 17, 17, 31, 17, 17, 17};
//     case 'I': return {14, 4, 4, 4, 4, 4, 14};
//     case 'J': return {7, 2, 2, 2, 18, 18, 12};
//     case 'K': return {17, 18, 20, 24, 20, 18, 17};
//     case 'L': return {16, 16, 16, 16, 16, 16, 31};
//     case 'M': return {17, 27, 21, 21, 17, 17, 17};
//     case 'N': return {17, 25, 21, 19, 17, 17, 17};
//     case 'O': return {14, 17, 17, 17, 17, 17, 14};
//     case 'P': return {30, 17, 17, 30, 16, 16, 16};
//     case 'Q': return {14, 17, 17, 17, 21, 18, 13};
//     case 'R': return {30, 17, 17, 30, 20, 18, 17};
//     case 'S': return {15, 16, 16, 14, 1, 1, 30};
//     case 'T': return {31, 4, 4, 4, 4, 4, 4};
//     case 'U': return {17, 17, 17, 17, 17, 17, 14};
//     case 'V': return {17, 17, 17, 17, 17, 10, 4};
//     case 'W': return {17, 17, 17, 21, 21, 21, 10};
//     case 'X': return {17, 17, 10, 4, 10, 17, 17};
//     case 'Y': return {17, 17, 10, 4, 4, 4, 4};
//     case 'Z': return {31, 1, 2, 4, 8, 16, 31};
// 
//     case '0': return {14, 17, 19, 21, 25, 17, 14};
//     case '1': return {4, 12, 4, 4, 4, 4, 14};
//     case '2': return {14, 17, 1, 2, 4, 8, 31};
//     case '3': return {30, 1, 1, 14, 1, 1, 30};
//     case '4': return {2, 6, 10, 18, 31, 2, 2};
//     case '5': return {31, 16, 16, 30, 1, 1, 30};
//     case '6': return {14, 16, 16, 30, 17, 17, 14};
//     case '7': return {31, 1, 2, 4, 8, 8, 8};
//     case '8': return {14, 17, 17, 14, 17, 17, 14};
//     case '9': return {14, 17, 17, 15, 1, 1, 14};
// 
//     case '.': return {0, 0, 0, 0, 0, 6, 6};
//     case ',': return {0, 0, 0, 0, 6, 6, 4};
//     case ':': return {0, 6, 6, 0, 6, 6, 0};
//     case ';': return {0, 6, 6, 0, 6, 6, 4};
//     case '-': return {0, 0, 0, 31, 0, 0, 0};
//     case '_': return {0, 0, 0, 0, 0, 0, 31};
//     case '+': return {0, 4, 4, 31, 4, 4, 0};
//     case '=': return {0, 31, 0, 31, 0, 0, 0};
//     case '/': return {1, 2, 2, 4, 8, 8, 16};
//     case '\\': return {16, 8, 8, 4, 2, 2, 1};
//     case '!': return {4, 4, 4, 4, 4, 0, 4};
//     case '?': return {14, 17, 1, 2, 4, 0, 4};
//     case '(': return {2, 4, 8, 8, 8, 4, 2};
//     case ')': return {8, 4, 2, 2, 2, 4, 8};
//     case '[': return {14, 8, 8, 8, 8, 8, 14};
//     case ']': return {14, 2, 2, 2, 2, 2, 14};
//     case '<': return {2, 4, 8, 16, 8, 4, 2};
//     case '>': return {8, 4, 2, 1, 2, 4, 8};
//     case '*': return {0, 17, 10, 31, 10, 17, 0};
//     case '#': return {10, 31, 10, 10, 31, 10, 0};
//     case '%': return {17, 2, 4, 8, 17, 0, 0};
//     case '\'': return {4, 4, 8, 0, 0, 0, 0};
//     case '"': return {10, 10, 20, 0, 0, 0, 0};
//     case ' ': return {0, 0, 0, 0, 0, 0, 0};
// 
//     default:
//         return {14, 17, 1, 2, 4, 0, 4};
//     }
// }
// 
// } // namespace
// 
// // ============================================================
// // Destructor
// // ============================================================
// 
// Display::~Display()
// {
//     exit_display();
// }
// 
// // ============================================================
// // Initialize display
// // ============================================================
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
//     const int windowWidth = SCREEN_WIDTH * 3 / 2;
//     const int windowHeight = SCREEN_HEIGHT * 3 / 2;
// 
//     window_ = SDL_CreateWindow(
//         "ADM-3A Terminal",
//         SDL_WINDOWPOS_CENTERED,
//         SDL_WINDOWPOS_CENTERED,
//         windowWidth,
//         windowHeight,
//         SDL_WINDOW_SHOWN | SDL_WINDOW_FULLSCREEN_DESKTOP
//     );
// 
//     if (window_) {
//         fullscreen_ = true;
//     } else {
//         std::cerr << "Fullscreen creation failed: "
//                   << SDL_GetError() << '\n';
// 
//         window_ = SDL_CreateWindow(
//             "ADM-3A Terminal",
//             SDL_WINDOWPOS_CENTERED,
//             SDL_WINDOWPOS_CENTERED,
//             windowWidth,
//             windowHeight,
//             SDL_WINDOW_SHOWN
//         );
// 
//         fullscreen_ = false;
//     }
// 
//     if (!window_) {
//         std::cerr << "Window creation failed: "
//                   << SDL_GetError() << '\n';
//         SDL_Quit();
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
//     SDL_RenderSetIntegerScale(renderer_, SDL_FALSE);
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
//     SDL_SetTextureBlendMode(screen_, SDL_BLENDMODE_NONE);
// 
//     initialized_ = true;
// 
//     SDL_StartTextInput();
// 
//     return 0;
// }
// 
// // ============================================================
// // Fullscreen hotkeys
// // ============================================================
// 
// void Display::updateFullscreenHotkeys()
// {
//     const Uint8* keys = SDL_GetKeyboardState(nullptr);
// 
//     const bool f11Down = keys[SDL_SCANCODE_F11];
//     const bool escapeDown = keys[SDL_SCANCODE_ESCAPE];
// 
//     if (f11Down && !f11WasDown_) {
// 
//         fullscreen_ = !fullscreen_;
// 
//         const Uint32 flags = fullscreen_
//             ? SDL_WINDOW_FULLSCREEN_DESKTOP
//             : 0;
// 
//         if (SDL_SetWindowFullscreen(window_, flags) != 0) {
//             std::cerr << "Fullscreen toggle failed: "
//                       << SDL_GetError() << '\n';
// 
//             fullscreen_ = !fullscreen_;
//         }
//     }
// 
//     if (escapeDown && !escapeWasDown_ && fullscreen_) {
// 
//         fullscreen_ = false;
// 
//         if (SDL_SetWindowFullscreen(window_, 0) != 0) {
//             std::cerr << "Leaving fullscreen failed: "
//                       << SDL_GetError() << '\n';
// 
//             fullscreen_ = true;
//         }
//     }
// 
//     f11WasDown_ = f11Down;
//     escapeWasDown_ = escapeDown;
// }
// 
// // ============================================================
// // Framebuffer display
// // ============================================================
// 
// int Display::update_display(const std::uint32_t* framebuffer)
// {
//     if (!initialized_ || !framebuffer) {
//         return -1;
//     }
// 
//     updateFullscreenHotkeys();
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
//     SDL_RenderCopy(renderer_, screen_, nullptr, nullptr);
//     SDL_RenderPresent(renderer_);
// 
//     return 0;
// }
// 
// 
// 
// 
// Display::~Display()
// {
//     exit_display();
// }
// 
// // ============================================================
// // GLSL shaders
// // ============================================================
// 
// int Display::createShaderProgram()
// {
//     const char* vertexSource = R"(
//         #version 120
// 
//         varying vec2 uv;
// 
//         void main()
//         {
//             gl_Position = gl_Vertex;
//             uv = gl_MultiTexCoord0.xy;
//         }
//     )";
// 
//     const char* fragmentSource = R"(
//         #version 120
// 
//         uniform sampler2D screenTexture;
//         uniform vec2 resolution;
// 
//         varying vec2 uv;
// 
//         void main()
//         {
//             vec2 centered = uv * 2.0 - 1.0;
// 
//             // CRT barrel distortion
//             float curvature = 0.035;
// 
//             vec2 distorted = centered * (
//                 1.0 + curvature *
//                 dot(centered, centered)
//             );
// 
//             vec2 texCoord = distorted * 0.5 + 0.5;
// 
//             // Outside the CRT glass
//             if (
//                 texCoord.x < 0.0 ||
//                 texCoord.x > 1.0 ||
//                 texCoord.y < 0.0 ||
//                 texCoord.y > 1.0
//             ) {
//                 gl_FragColor = vec4(0.0, 0.0, 0.0, 1.0);
//                 return;
//             }
// 
//             vec3 color = texture2D(
//                 screenTexture,
//                 texCoord
//             ).rgb;
// 
//             // Subtle scanlines
//             float scanline = sin(
//                 texCoord.y * resolution.y * 3.14159265
//             );
// 
//             float scanEffect = 0.94 + 0.06 * scanline;
// 
//             color *= scanEffect;
// 
//             // Slight edge darkening
//             float vignette = 1.0 -
//                 0.18 * dot(centered, centered);
// 
//             color *= vignette;
// 
//             gl_FragColor = vec4(color, 1.0);
//         }
//     )";
// 
//     auto compileShader = [](GLenum type, const char* source)
//         -> GLuint
//     {
//         GLuint shader = glCreateShader(type);
// 
//         glShaderSource(shader, 1, &source, nullptr);
//         glCompileShader(shader);
// 
//         GLint success = GL_FALSE;
//         glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
// 
//         if (!success) {
//             char log[2048]{};
//             glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
// 
//             std::cerr << "Shader compilation failed:\n"
//                       << log << '\n';
// 
//             glDeleteShader(shader);
//             return 0;
//         }
// 
//         return shader;
//     };
// 
//     GLuint vertexShader =
//         compileShader(GL_VERTEX_SHADER, vertexSource);
// 
//     if (!vertexShader) {
//         return -1;
//     }
// 
//     GLuint fragmentShader =
//         compileShader(GL_FRAGMENT_SHADER, fragmentSource);
// 
//     if (!fragmentShader) {
//         glDeleteShader(vertexShader);
//         return -1;
//     }
// 
//     shaderProgram_ = glCreateProgram();
// 
//     glAttachShader(shaderProgram_, vertexShader);
//     glAttachShader(shaderProgram_, fragmentShader);
// 
//     glLinkProgram(shaderProgram_);
// 
//     glDeleteShader(vertexShader);
//     glDeleteShader(fragmentShader);
// 
//     GLint success = GL_FALSE;
// 
//     glGetProgramiv(
//         shaderProgram_,
//         GL_LINK_STATUS,
//         &success
//     );
// 
//     if (!success) {
//         char log[2048]{};
// 
//         glGetProgramInfoLog(
//             shaderProgram_,
//             sizeof(log),
//             nullptr,
//             log
//         );
// 
//         std::cerr << "Shader linking failed:\n"
//                   << log << '\n';
// 
//         glDeleteProgram(shaderProgram_);
//         shaderProgram_ = 0;
// 
//         return -1;
//     }
// 
//     return 0;
// }
// 
// // ============================================================
// // Initialize OpenGL
// // ============================================================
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
//     SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
//     SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
//     // SDL_GL_SetAttribute(
//     //     SDL_GL_CONTEXT_PROFILE_MASK,
//     //     SDL_GL_CONTEXT_PROFILE_COMPATIBILITY
//     // );
// 
//     SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
//     SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
//     SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 0);
// 
//     window_ = SDL_CreateWindow(
//         "ADM-3A CRT Terminal",
//         SDL_WINDOWPOS_CENTERED,
//         SDL_WINDOWPOS_CENTERED,
//         1200,
//         660,
//         SDL_WINDOW_OPENGL |
//         SDL_WINDOW_SHOWN |
//         SDL_WINDOW_RESIZABLE
//     );
// 
//     if (!window_) {
//         std::cerr << "Window creation failed: "
//                   << SDL_GetError() << '\n';
//         SDL_Quit();
//         return -1;
//     }
// 
//     glContext_ = SDL_GL_CreateContext(window_);
// 
//     if (!glContext_) {
//         std::cerr << "OpenGL context creation failed: "
//                   << SDL_GetError() << '\n';
//         exit_display();
//         return -1;
//     }
// 
//     SDL_GL_MakeCurrent(window_, glContext_);
//     SDL_GL_SetSwapInterval(1);
// 
//     std::cout << "OpenGL renderer: "
//               << glGetString(GL_RENDERER) << '\n';
// 
//     std::cout << "OpenGL version: "
//               << glGetString(GL_VERSION) << '\n';
// 
//     if (createShaderProgram() != 0) {
//         exit_display();
//         return -1;
//     }
// 
//     glGenTextures(1, &texture_);
//     glBindTexture(GL_TEXTURE_2D, texture_);
// 
//     glTexParameteri(
//         GL_TEXTURE_2D,
//         GL_TEXTURE_MIN_FILTER,
//         GL_LINEAR
//     );
// 
//     glTexParameteri(
//         GL_TEXTURE_2D,
//         GL_TEXTURE_MAG_FILTER,
//         GL_LINEAR
//     );
// 
//     glTexParameteri(
//         GL_TEXTURE_2D,
//         GL_TEXTURE_WRAP_S,
//         GL_CLAMP_TO_EDGE
//     );
// 
//     glTexParameteri(
//         GL_TEXTURE_2D,
//         GL_TEXTURE_WRAP_T,
//         GL_CLAMP_TO_EDGE
//     );
// 
//     glTexImage2D(
//         GL_TEXTURE_2D,
//         0,
//         GL_RGBA,
//         SCREEN_WIDTH,
//         SCREEN_HEIGHT,
//         0,
//         GL_BGRA,
//         GL_UNSIGNED_BYTE,
//         nullptr
//     );
// 
//     initialized_ = true;
// 
//     if (SDL_SetWindowFullscreen(
//             window_,
//             SDL_WINDOW_FULLSCREEN_DESKTOP
//         ) == 0) {
//         fullscreen_ = true;
//     } else {
//         std::cerr << "Fullscreen unavailable: "
//                   << SDL_GetError() << '\n';
//         fullscreen_ = false;
//     }
// 
//     SDL_StartTextInput();
// 
//     return 0;
// }
// 
// // ============================================================
// // Fullscreen controls
// // ============================================================
// 
// void Display::updateFullscreenHotkeys()
// {
//     const Uint8* keys = SDL_GetKeyboardState(nullptr);
// 
//     const bool f11Down = keys[SDL_SCANCODE_F11];
//     const bool escapeDown = keys[SDL_SCANCODE_ESCAPE];
// 
//     if (f11Down && !f11WasDown_) {
// 
//         fullscreen_ = !fullscreen_;
// 
//         const Uint32 flags = fullscreen_
//             ? SDL_WINDOW_FULLSCREEN_DESKTOP
//             : 0;
// 
//         if (SDL_SetWindowFullscreen(window_, flags) != 0) {
//             std::cerr << "Fullscreen toggle failed: "
//                       << SDL_GetError() << '\n';
// 
//             fullscreen_ = !fullscreen_;
//         }
//     }
// 
//     if (escapeDown && !escapeWasDown_ && fullscreen_) {
// 
//         fullscreen_ = false;
// 
//         if (SDL_SetWindowFullscreen(window_, 0) != 0) {
//             std::cerr << "Leaving fullscreen failed: "
//                       << SDL_GetError() << '\n';
// 
//             fullscreen_ = true;
//         }
//     }
// 
//     f11WasDown_ = f11Down;
//     escapeWasDown_ = escapeDown;
// }
// 
// // ============================================================
// // OpenGL texture rendering
// // ============================================================
// 
// void Display::drawTexture(const std::uint32_t* pixels)
// {
//     if (!pixels || !initialized_) {
//         return;
//     }
// 
//     updateFullscreenHotkeys();
// 
//     glViewport(
//         0,
//         0,
//         [] (SDL_Window* window) {
//             int w = 0;
//             int h = 0;
//             SDL_GL_GetDrawableSize(window, &w, &h);
//             return w;
//         }(window_),
//         [] (SDL_Window* window) {
//             int w = 0;
//             int h = 0;
//             SDL_GL_GetDrawableSize(window, &w, &h);
//             return h;
//         }(window_)
//     );
// 
//     glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
//     glClear(GL_COLOR_BUFFER_BIT);
// 
//     glActiveTexture(GL_TEXTURE0);
//     glBindTexture(GL_TEXTURE_2D, texture_);
// 
//     glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
// 
//     glTexSubImage2D(
//         GL_TEXTURE_2D,
//         0,
//         0,
//         0,
//         SCREEN_WIDTH,
//         SCREEN_HEIGHT,
//         GL_BGRA,
//         GL_UNSIGNED_BYTE,
//         pixels
//     );
// 
//     glUseProgram(shaderProgram_);
// 
//     const GLint textureLocation =
//         glGetUniformLocation(shaderProgram_, "screenTexture");
// 
//     const GLint resolutionLocation =
//         glGetUniformLocation(shaderProgram_, "resolution");
// 
//     glUniform1i(textureLocation, 0);
// 
//     glUniform2f(
//         resolutionLocation,
//         static_cast<float>(SCREEN_WIDTH),
//         static_cast<float>(SCREEN_HEIGHT)
//     );
// 
//     glEnable(GL_TEXTURE_2D);
// 
//     glBegin(GL_QUADS);
// 
//         glTexCoord2f(0.0f, 1.0f);
//         glVertex2f(-1.0f, -1.0f);
// 
//         glTexCoord2f(1.0f, 1.0f);
//         glVertex2f(1.0f, -1.0f);
// 
//         glTexCoord2f(1.0f, 0.0f);
//         glVertex2f(1.0f, 1.0f);
// 
//         glTexCoord2f(0.0f, 0.0f);
//         glVertex2f(-1.0f, 1.0f);
// 
//     glEnd();
// 
//     glUseProgram(0);
// 
//     SDL_GL_SwapWindow(window_);
// }
// 
// // ============================================================
// // Framebuffer display
// // ============================================================
// 
// int Display::update_display(const std::uint32_t* framebuffer)
// {
//     if (!initialized_ || !framebuffer) {
//         return -1;
//     }
// 
//     drawTexture(framebuffer);
// 
//     return 0;
// }
// 
// // ============================================================
// // CRT display
// // ============================================================
// 
// int Display::update_display(const CRT& crt)
// {
//     if (!initialized_) {
//         return -1;
//     }
// 
//     renderCRT(crt);
//     drawTexture(pixels_.data());
// 
//     return 0;
// }
// 
// // ============================================================
// // Shutdown
// // ============================================================
// 
// int Display::exit_display()
// {
//     if (glContext_) {
//         SDL_GL_MakeCurrent(window_, glContext_);
// 
//         if (texture_) {
//             glDeleteTextures(1, &texture_);
//             texture_ = 0;
//         }
// 
//         if (shaderProgram_) {
//             glDeleteProgram(shaderProgram_);
//             shaderProgram_ = 0;
//         }
// 
//         SDL_GL_DeleteContext(glContext_);
//         glContext_ = nullptr;
//     }
// 
//     if (window_) {
//         SDL_DestroyWindow(window_);
//         window_ = nullptr;
//     }
// 
//     if (SDL_WasInit(0) != 0) {
//         SDL_StopTextInput();
//         SDL_Quit();
//     }
// 
//     initialized_ = false;
// 
//     return 0;
// }
// 
// 
//   
// // ============================================================
// // Render CRT
// // ============================================================
// 
// void Display::renderCRT(const CRT& crt)
// {
//     pixels_.fill(COLOR_CASE);
// 
//     auto setPixel = [&](int x, int y, std::uint32_t color)
//     {
//         if (x >= 0 && x < SCREEN_WIDTH &&
//             y >= 0 && y < SCREEN_HEIGHT) {
//             pixels_[y * SCREEN_WIDTH + x] = color;
//         }
//     };
// 
//     auto fillRect = [&](int x, int y, int w, int h,
//                         std::uint32_t color)
//     {
//         for (int py = y; py < y + h; ++py) {
//             for (int px = x; px < x + w; ++px) {
//                 setPixel(px, py, color);
//             }
//         }
//     };
// 
//     // --------------------------------------------------------
//     // Bezel
//     // --------------------------------------------------------
// 
//     fillRect(48, 32, 704, 352, COLOR_BEZEL);
//     fillRect(60, 44, 680, 328, 0xFF292B27);
// 
//     // --------------------------------------------------------
//     // CRT glass
//     // --------------------------------------------------------
// 
//     constexpr int SX = 68;
//     constexpr int SY = 52;
//     constexpr int SW = 664;
//     constexpr int SH = 332;
//     constexpr int RADIUS = 48;
// 
//     const int centerX = SX + SW / 2;
//     const int centerY = SY + SH / 2;
// 
//     for (int y = SY; y < SY + SH; ++y) {
//         for (int x = SX; x < SX + SW; ++x) {
// 
//             const int nearestX = std::clamp(
//                 x,
//                 SX + RADIUS,
//                 SX + SW - RADIUS
//             );
// 
//             const int nearestY = std::clamp(
//                 y,
//                 SY + RADIUS,
//                 SY + SH - RADIUS
//             );
// 
//             const int dx = x - nearestX;
//             const int dy = y - nearestY;
// 
//             if (dx * dx + dy * dy > RADIUS * RADIUS) {
//                 continue;
//             }
// 
//             const double nx =
//                 static_cast<double>(x - centerX) / (SW / 2);
// 
//             const double ny =
//                 static_cast<double>(y - centerY) / (SH / 2);
// 
//             const double distance = std::sqrt(nx * nx + ny * ny);
// 
//             int shade = 137 - static_cast<int>(distance * 18.0);
// 
//             shade = std::clamp(shade, 105, 140);
// 
//             const std::uint32_t color =
//                 0xFF000000 |
//                 (static_cast<std::uint32_t>(shade) << 16) |
//                 (static_cast<std::uint32_t>(shade + 3) << 8) |
//                 static_cast<std::uint32_t>(shade + 4);
// 
//             setPixel(x, y, color);
//         }
//     }
// 
//     // --------------------------------------------------------
//     // CRT text
//     // --------------------------------------------------------
// 
//     for (std::size_t y = 0; y < CRT::HEIGHT; ++y) {
//         for (std::size_t x = 0; x < CRT::WIDTH; ++x) {
// 
//             const char character = crt.characterAt(x, y);
//             const Glyph glyph = getGlyph(character);
// 
//             const int cellX =
//                 SCREEN_X + static_cast<int>(x) * CELL_WIDTH;
// 
//             const int cellY =
//                 SCREEN_Y + static_cast<int>(y) * CELL_HEIGHT;
// 
//             for (int gy = 0; gy < FONT_HEIGHT; ++gy) {
//                 for (int gx = 0; gx < FONT_WIDTH; ++gx) {
// 
//                     const bool pixel =
//                         (glyph[gy] &
//                          (1U << (FONT_WIDTH - 1 - gx))) != 0;
// 
//                     if (!pixel) {
//                         continue;
//                     }
// 
//                     const int px = cellX + gx + 1;
//                     const int py = cellY + gy + 2;
// 
//                     // Main phosphor pixel
//                     setPixel(px, py, COLOR_FOREGROUND);
//                 }
//             }
// 
//             // Cursor
//             if (x == crt.cursorX() && y == crt.cursorY()) {
// 
//                 const int cursorY = cellY + CELL_HEIGHT - 2;
// 
//                 for (int gx = 1; gx < CELL_WIDTH - 1; ++gx) {
//                     setPixel(
//                         cellX + gx,
//                         cursorY,
//                         COLOR_FOREGROUND
//                     );
//                 }
//             }
//         }
//     }
// 
//     // --------------------------------------------------------
//     // Lower bezel
//     // --------------------------------------------------------
// 
//     fillRect(48, 392, 704, 12, COLOR_BEZEL);
// }
// 
// // ============================================================
// // CRT display
// // ============================================================
// 
// int Display::update_display(const CRT& crt)
// {
//     if (!initialized_) {
//         return -1;
//     }
// 
//     updateFullscreenHotkeys();
// 
//     renderCRT(crt);
// 
//     SDL_UpdateTexture(
//         screen_,
//         nullptr,
//         pixels_.data(),
//         SCREEN_WIDTH * static_cast<int>(sizeof(std::uint32_t))
//     );
// 
//     SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
//     SDL_RenderClear(renderer_);
// 
//     SDL_RenderCopy(renderer_, screen_, nullptr, nullptr);
//     SDL_RenderPresent(renderer_);
// 
//     return 0;
// }
// 
// // ============================================================
// // Shutdown
// // ============================================================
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
//     if (initialized_ || SDL_WasInit(0) != 0) {
//         SDL_StopTextInput();
//         SDL_Quit();
//         initialized_ = false;
//     }
// 
//     return 0;
// }
// 
// } // namespace terminal

// #include "display.hpp"
// #include "terminal/crt/crt.hpp"
// 
// #include <algorithm>
// #include <array>
// #include <iostream>
// #include <cmath>
// 
// namespace terminal {
// 
// namespace {
// 
//     constexpr int CELL_WIDTH = 8;
//     constexpr int CELL_HEIGHT = 12;
// 
//     constexpr int FONT_WIDTH = 5;
//     constexpr int FONT_HEIGHT = 7;
// 
//     constexpr int SCREEN_X = 80;
//     constexpr int SCREEN_Y = 72;
// 
// constexpr std::uint32_t COLOR_CASE = 0xFFC5B69A;
// constexpr std::uint32_t COLOR_BEZEL = 0xFF746B5D;
// 
// constexpr std::uint32_t COLOR_GLASS = 0xFF555B5D;
// constexpr std::uint32_t COLOR_FOREGROUND = 0xFFC5E5E8;
// constexpr std::uint32_t COLOR_GLOW = 0xFF829FA3;
// 
//     using Glyph = std::array<std::uint8_t, FONT_HEIGHT>;
// 
//     Glyph getGlyph(char character)
//     {
//       if (character >= 'a' && character <= 'z') {
//         character = static_cast<char>(character - 'a' + 'A');
//       }
// 
//       switch (character) {
// 
//       case 'A': return {14, 17, 17, 31, 17, 17, 17};
//       case 'B': return {30, 17, 17, 30, 17, 17, 30};
//       case 'C': return {14, 17, 16, 16, 16, 17, 14};
//       case 'D': return {30, 17, 17, 17, 17, 17, 30};
//       case 'E': return {31, 16, 16, 30, 16, 16, 31};
//       case 'F': return {31, 16, 16, 30, 16, 16, 16};
//       case 'G': return {14, 17, 16, 23, 17, 17, 15};
//       case 'H': return {17, 17, 17, 31, 17, 17, 17};
//       case 'I': return {14, 4, 4, 4, 4, 4, 14};
//       case 'J': return {7, 2, 2, 2, 18, 18, 12};
//       case 'K': return {17, 18, 20, 24, 20, 18, 17};
//       case 'L': return {16, 16, 16, 16, 16, 16, 31};
//       case 'M': return {17, 27, 21, 21, 17, 17, 17};
//       case 'N': return {17, 25, 21, 19, 17, 17, 17};
//       case 'O': return {14, 17, 17, 17, 17, 17, 14};
//       case 'P': return {30, 17, 17, 30, 16, 16, 16};
//       case 'Q': return {14, 17, 17, 17, 21, 18, 13};
//       case 'R': return {30, 17, 17, 30, 20, 18, 17};
//       case 'S': return {15, 16, 16, 14, 1, 1, 30};
//       case 'T': return {31, 4, 4, 4, 4, 4, 4};
//       case 'U': return {17, 17, 17, 17, 17, 17, 14};
//       case 'V': return {17, 17, 17, 17, 17, 10, 4};
//       case 'W': return {17, 17, 17, 21, 21, 21, 10};
//       case 'X': return {17, 17, 10, 4, 10, 17, 17};
//       case 'Y': return {17, 17, 10, 4, 4, 4, 4};
//       case 'Z': return {31, 1, 2, 4, 8, 16, 31};
// 
//       case '0': return {14, 17, 19, 21, 25, 17, 14};
//       case '1': return {4, 12, 4, 4, 4, 4, 14};
//       case '2': return {14, 17, 1, 2, 4, 8, 31};
//       case '3': return {30, 1, 1, 14, 1, 1, 30};
//       case '4': return {2, 6, 10, 18, 31, 2, 2};
//       case '5': return {31, 16, 16, 30, 1, 1, 30};
//       case '6': return {14, 16, 16, 30, 17, 17, 14};
//       case '7': return {31, 1, 2, 4, 8, 8, 8};
//       case '8': return {14, 17, 17, 14, 17, 17, 14};
//       case '9': return {14, 17, 17, 15, 1, 1, 14};
// 
//       case '.': return {0, 0, 0, 0, 0, 6, 6};
//       case ',': return {0, 0, 0, 0, 6, 6, 4};
//       case ':': return {0, 6, 6, 0, 6, 6, 0};
//       case ';': return {0, 6, 6, 0, 6, 6, 4};
//       case '-': return {0, 0, 0, 31, 0, 0, 0};
//       case '_': return {0, 0, 0, 0, 0, 0, 31};
//       case '+': return {0, 4, 4, 31, 4, 4, 0};
//       case '=': return {0, 31, 0, 31, 0, 0, 0};
//       case '/': return {1, 2, 2, 4, 8, 8, 16};
//       case '\\': return {16, 8, 8, 4, 2, 2, 1};
//       case '!': return {4, 4, 4, 4, 4, 0, 4};
//       case '?': return {14, 17, 1, 2, 4, 0, 4};
//       case '(': return {2, 4, 8, 8, 8, 4, 2};
//       case ')': return {8, 4, 2, 2, 2, 4, 8};
//       case '[': return {14, 8, 8, 8, 8, 8, 14};
//       case ']': return {14, 2, 2, 2, 2, 2, 14};
//       case '<': return {2, 4, 8, 16, 8, 4, 2};
//       case '>': return {8, 4, 2, 1, 2, 4, 8};
//       case '*': return {0, 17, 10, 31, 10, 17, 0};
//       case '#': return {10, 31, 10, 10, 31, 10, 0};
//       case '%': return {17, 2, 4, 8, 17, 0, 0};
//       case '\'': return {4, 4, 8, 0, 0, 0, 0};
//       case '"': return {10, 10, 20, 0, 0, 0, 0};
//       case ' ': return {0, 0, 0, 0, 0, 0, 0};
// 
//       default:
//         return {14, 17, 1, 2, 4, 0, 4};
//       }
//     }
// 
//   } // namespace
// 
//   Display::~Display()
//   {
//     exit_display();
//   }
// 
//   int Display::initial_display()
//   {
//     if (initialized_) {
// 
//       return 0;
//     }
// 
//     if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER) != 0) {
//       std::cerr << "SDL initialization failed: "
//       << SDL_GetError() << '\n';
//       return -1;
//     }
// 
//     initialized_ = true;
// 
//     window_ = SDL_CreateWindow(
//                                "ADM-3A Terminal",
//                                SDL_WINDOWPOS_CENTERED,
//                                SDL_WINDOWPOS_CENTERED,
//                                SCREEN_WIDTH * WINDOW_SCALE,
//                                SCREEN_HEIGHT * WINDOW_SCALE,
//                                SDL_WINDOW_SHOWN
//                                );
// 
//     if (!window_) {
//       std::cerr << "Window creation failed: "
//       << SDL_GetError() << '\n';
//       exit_display();
//       return -1;
//     }
// 
//     renderer_ = SDL_CreateRenderer(
//                                    window_,
//                                    -1,
//                                    SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
//                                    );
// 
//     if (!renderer_) {
//       renderer_ = SDL_CreateRenderer(
//                                      window_,
//                                      -1,
//                                      SDL_RENDERER_SOFTWARE
//                                      );
//     }
// 
//     if (!renderer_) {
//       std::cerr << "Renderer creation failed: "
//       << SDL_GetError() << '\n';
//       exit_display();
//       return -1;
//     }
// 
//     SDL_RenderSetLogicalSize(
//                              renderer_,
//                              SCREEN_WIDTH,
//                              SCREEN_HEIGHT
//                              );
// 
//     screen_ = SDL_CreateTexture(
//                                 renderer_,
//                                 SDL_PIXELFORMAT_ARGB8888,
//                                 SDL_TEXTUREACCESS_STREAMING,
//                                 SCREEN_WIDTH,
//                                 SCREEN_HEIGHT
//                                 );
// 
//     if (!screen_) {
//       std::cerr << "Texture creation failed: "
//       << SDL_GetError() << '\n';
//       exit_display();
//       return -1;
//     }
// 
//     initialized_ = true;
//     return 0;
//   }
// 
//   int Display::update_display(const std::uint32_t* framebuffer)
//   {
//     if (!initialized_ || !framebuffer) {
//       return -1;
//     }
// 
//     SDL_UpdateTexture(
//                       screen_,
//                       nullptr,
//                       framebuffer,
//                       SCREEN_WIDTH * static_cast<int>(sizeof(std::uint32_t))
//                       );
// 
//     SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
//     SDL_RenderClear(renderer_);
// 
//     SDL_RenderCopy(renderer_, screen_, nullptr, nullptr);
//     SDL_RenderPresent(renderer_);
// 
//     return 0;
//   }
// 
//   // void Display::renderCRT(const CRT& crt)
//   // {
//   //   pixels_.fill(COLOR_BACKGROUND);
//   // 
//   //   for (std::size_t y = 0; y < CRT::HEIGHT; ++y) {
//   //     for (std::size_t x = 0; x < CRT::WIDTH; ++x) {
//   // 
//   //       const char character = crt.characterAt(x, y);
//   //       const Glyph glyph = getGlyph(character);
//   // 
//   //       const int cellX = static_cast<int>(x) * CELL_WIDTH;
//   //       const int cellY =
//   //         SCREEN_OFFSET_Y + static_cast<int>(y) * CELL_HEIGHT;
//   // 
//   //       const bool cursor =
//   //         x == crt.cursorX() && y == crt.cursorY();
//   // 
//   //       for (int gy = 0; gy < FONT_HEIGHT; ++gy) {
//   //         for (int gx = 0; gx < FONT_WIDTH; ++gx) {
//   // 
//   //           const bool pixel =
//   //             (glyph[gy] & (1U << (FONT_WIDTH - 1 - gx))) != 0;
//   // 
//   //           if (!pixel) {
//   //             continue;
//   //           }
//   // 
//   //           const int px = cellX + gx + 1;
//   //           const int py = cellY + gy + 2;
//   // 
//   //           if (px >= 0 && px < SCREEN_WIDTH &&
//   //               py >= 0 && py < SCREEN_HEIGHT) {
//   // 
//   //             pixels_[py * SCREEN_WIDTH + px] =
//   //               COLOR_FOREGROUND;
//   //           }
//   //         }
//   //       }
//   // 
//   //       // Подчёркивание текущей позиции курсора.
//   //       if (cursor) {
//   //         const int cursorY = cellY + CELL_HEIGHT - 2;
//   // 
//   //         for (int gx = 1; gx < CELL_WIDTH - 1; ++gx) {
//   //           const int px = cellX + gx;
//   // 
//   //           if (cursorY >= 0 && cursorY < SCREEN_HEIGHT) {
//   //             pixels_[cursorY * SCREEN_WIDTH + px] =
//   //               COLOR_FOREGROUND;
//   //           }
//   //         }
//   //       }
//   //     }
//   //   }
//   // }
// 
// // void Display::renderCRT(const CRT& crt)
// // {
// //     pixels_.fill(COLOR_CASE);
// // 
// //     auto fillRect = [&](int x, int y, int w, int h,
// //                         std::uint32_t color)
// //     {
// //         for (int py = y; py < y + h; ++py) {
// //             for (int px = x; px < x + w; ++px) {
// //                 if (px >= 0 && px < SCREEN_WIDTH &&
// //                     py >= 0 && py < SCREEN_HEIGHT) {
// //                     pixels_[py * SCREEN_WIDTH + px] = color;
// //                 }
// //             }
// //         }
// //     };
// // 
// //     // Внешняя рамка кинескопа
// //     fillRect(48, 32, 704, 352, COLOR_BEZEL);
// // 
// //     // Внутренняя рамка
// //     fillRect(60, 44, 680, 328, 0xFF292B27);
// // 
// //     // Стекло CRT
// //     fillRect(
// //         SCREEN_X - 4,
// //         SCREEN_Y - 4,
// //         CRT::WIDTH * CELL_WIDTH + 8,
// //         CRT::HEIGHT * CELL_HEIGHT + 8,
// //         COLOR_GLASS
// //     );
// // 
// //     // Текстовый экран
// //     for (std::size_t y = 0; y < CRT::HEIGHT; ++y) {
// //         for (std::size_t x = 0; x < CRT::WIDTH; ++x) {
// // 
// //             const char character = crt.characterAt(x, y);
// //             const Glyph glyph = getGlyph(character);
// // 
// //             const int cellX = SCREEN_X + static_cast<int>(x) * CELL_WIDTH;
// //             const int cellY = SCREEN_Y + static_cast<int>(y) * CELL_HEIGHT;
// // 
// //             for (int gy = 0; gy < FONT_HEIGHT; ++gy) {
// //                 for (int gx = 0; gx < FONT_WIDTH; ++gx) {
// // 
// //                     const bool pixel =
// //                         (glyph[gy] & (1U << (FONT_WIDTH - 1 - gx))) != 0;
// // 
// //                     if (!pixel) {
// //                         continue;
// //                     }
// // 
// //                     const int px = cellX + gx + 1;
// //                     const int py = cellY + gy + 2;
// // 
// //                     pixels_[py * SCREEN_WIDTH + px] =
// //                         COLOR_FOREGROUND;
// //                 }
// //             }
// // 
// //             // Курсор
// //             if (x == crt.cursorX() && y == crt.cursorY()) {
// //                 const int cursorY = cellY + CELL_HEIGHT - 2;
// // 
// //                 for (int gx = 1; gx < CELL_WIDTH - 1; ++gx) {
// //                     pixels_[cursorY * SCREEN_WIDTH + cellX + gx] =
// //                         COLOR_FOREGROUND;
// //                 }
// //             }
// //         }
// //     }
// // 
// //     // Нижняя панель корпуса
// //     fillRect(48, 392, 704, 12, COLOR_BEZEL);
// // }
// 
// void Display::renderCRT(const CRT& crt)
// {
//     pixels_.fill(COLOR_CASE);
// 
//     auto fillRect = [&](int x, int y, int w, int h,
//                         std::uint32_t color)
//     {
//         for (int py = y; py < y + h; ++py) {
//             for (int px = x; px < x + w; ++px) {
//                 if (px >= 0 && px < SCREEN_WIDTH &&
//                     py >= 0 && py < SCREEN_HEIGHT) {
//                     pixels_[py * SCREEN_WIDTH + px] = color;
//                 }
//             }
//         }
//     };
// 
//     auto setPixel = [&](int x, int y, std::uint32_t color)
//     {
//         if (x >= 0 && x < SCREEN_WIDTH &&
//             y >= 0 && y < SCREEN_HEIGHT) {
//             pixels_[y * SCREEN_WIDTH + x] = color;
//         }
//     };
// 
//     // Внешняя рамка кинескопа — оставляем прежнюю
//     fillRect(48, 32, 704, 352, COLOR_BEZEL);
//     fillRect(60, 44, 680, 328, 0xFF292B27);
// 
//     // Геометрия экрана
//     constexpr int SX = 68;
//     constexpr int SY = 52;
//     constexpr int SW = 664;
//     constexpr int SH = 332;
//     constexpr int RADIUS = 48;
// 
//     const int centerX = SX + SW / 2;
//     const int centerY = SY + SH / 2;
// 
//     // Фон кинескопа со скруглёнными углами
//     for (int y = SY; y < SY + SH; ++y) {
//         for (int x = SX; x < SX + SW; ++x) {
// 
//             const int nearestX =
//                 std::clamp(x, SX + RADIUS, SX + SW - RADIUS);
// 
//             const int nearestY =
//                 std::clamp(y, SY + RADIUS, SY + SH - RADIUS);
// 
//             const int dx = x - nearestX;
//             const int dy = y - nearestY;
// 
//             if (dx * dx + dy * dy > RADIUS * RADIUS) {
//                 continue;
//             }
// 
//             const double nx =
//                 static_cast<double>(x - centerX) / (SW / 2);
// 
//             const double ny =
//                 static_cast<double>(y - centerY) / (SH / 2);
// 
//             const double distance =
//                 std::sqrt(nx * nx + ny * ny);
// 
//             int shade = 94 - static_cast<int>(distance * 18.0);
// 
//             // Небольшое затемнение по краям
//             if (y % 3 == 0) {
//                 shade -= 5;
//             }
// 
//             shade = std::clamp(shade, 55, 100);
// 
//             const std::uint32_t color =
//                 0xFF000000 |
//                 (static_cast<std::uint32_t>(shade) << 16) |
//                 (static_cast<std::uint32_t>(shade + 3) << 8) |
//                 static_cast<std::uint32_t>(shade + 4);
// 
//             setPixel(x, y, color);
//         }
//     }
// 
//     // Текст
//     for (std::size_t y = 0; y < CRT::HEIGHT; ++y) {
//         for (std::size_t x = 0; x < CRT::WIDTH; ++x) {
// 
//             const char character = crt.characterAt(x, y);
//             const Glyph glyph = getGlyph(character);
// 
//             const int cellX =
//                 SCREEN_X + static_cast<int>(x) * CELL_WIDTH;
// 
//             const int cellY =
//                 SCREEN_Y + static_cast<int>(y) * CELL_HEIGHT;
// 
//             for (int gy = 0; gy < FONT_HEIGHT; ++gy) {
//                 for (int gx = 0; gx < FONT_WIDTH; ++gx) {
// 
//                     const bool pixel =
//                         (glyph[gy] &
//                          (1U << (FONT_WIDTH - 1 - gx))) != 0;
// 
//                     if (!pixel) {
//                         continue;
//                     }
// 
//                     const int px = cellX + gx + 1;
//                     const int py = cellY + gy + 2;
// 
//                     // Мягкое свечение вокруг символа
//                     setPixel(px - 1, py, COLOR_GLOW);
//                     setPixel(px + 1, py, COLOR_GLOW);
//                     setPixel(px, py - 1, COLOR_GLOW);
//                     setPixel(px, py + 1, COLOR_GLOW);
// 
//                     // Основной пиксель символа
//                     setPixel(px, py, COLOR_FOREGROUND);
//                 }
//             }
// 
//             // Курсор
//             if (x == crt.cursorX() && y == crt.cursorY()) {
//                 const int cursorY = cellY + CELL_HEIGHT - 2;
// 
//                 for (int gx = 1; gx < CELL_WIDTH - 1; ++gx) {
//                     setPixel(cellX + gx, cursorY, COLOR_FOREGROUND);
//                 }
//             }
//         }
//     }
// 
//     // Нижняя панель корпуса
//     fillRect(48, 392, 704, 12, COLOR_BEZEL);
// }
// 
//   int Display::update_display(const CRT& crt)
//   {
//     if (!initialized_) {
//       return -1;
//     }
// 
//     renderCRT(crt);
// 
//     SDL_UpdateTexture(
//                       screen_,
//                       nullptr,
//                       pixels_.data(),
//                       SCREEN_WIDTH * static_cast<int>(sizeof(std::uint32_t))
//                       );
// 
//     SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
//     SDL_RenderClear(renderer_);
// 
//     SDL_RenderCopy(renderer_, screen_, nullptr, nullptr);
//     SDL_RenderPresent(renderer_);
// 
//     return 0;
//   }
// 
//   int Display::exit_display()
//   {
//     if (screen_) {
//       SDL_DestroyTexture(screen_);
//       screen_ = nullptr;
//     }
// 
//     if (renderer_) {
//       SDL_DestroyRenderer(renderer_);
//       renderer_ = nullptr;
//     }
// 
//     if (window_) {
//       SDL_DestroyWindow(window_);
//       window_ = nullptr;
//     }
// 
//     if (initialized_) {
//       SDL_StopTextInput();
//       SDL_Quit();
//       initialized_ = false;
//     }
// 
//     return 0;
//   }
// 
// } // namespace terminal
// 
// 
// // #include "display.hpp"
// // 
// // #include <iostream>
// // 
// // namespace terminal {
// // 
// // Display::~Display()
// // {
// //     exit_display();
// // }
// // 
// // int Display::initial_display()
// // {
// //     if (initialized_) {
// //         return 0;
// //     }
// // 
// //     if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER) != 0) {
// //         std::cerr << "SDL initialization failed: "
// //                   << SDL_GetError() << '\n';
// //         return -1;
// //     }
// // 
// //     window_ = SDL_CreateWindow(
// //         "ADM-3A Terminal",
// //         SDL_WINDOWPOS_CENTERED,
// //         SDL_WINDOWPOS_CENTERED,
// //         SCREEN_WIDTH * WINDOW_SCALE,
// //         SCREEN_HEIGHT * WINDOW_SCALE,
// //         SDL_WINDOW_SHOWN
// //     );
// // 
// //     if (!window_) {
// //         std::cerr << "Window creation failed: "
// //                   << SDL_GetError() << '\n';
// //         exit_display();
// //         return -1;
// //     }
// // 
// //     renderer_ = SDL_CreateRenderer(
// //         window_,
// //         -1,
// //         SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
// //     );
// // 
// //     if (!renderer_) {
// //         renderer_ = SDL_CreateRenderer(
// //             window_,
// //             -1,
// //             SDL_RENDERER_SOFTWARE
// //         );
// //     }
// // 
// //     if (!renderer_) {
// //         std::cerr << "Renderer creation failed: "
// //                   << SDL_GetError() << '\n';
// //         exit_display();
// //         return -1;
// //     }
// // 
// //     SDL_RenderSetLogicalSize(
// //         renderer_,
// //         SCREEN_WIDTH,
// //         SCREEN_HEIGHT
// //     );
// // 
// //     screen_ = SDL_CreateTexture(
// //         renderer_,
// //         SDL_PIXELFORMAT_ARGB8888,
// //         SDL_TEXTUREACCESS_STREAMING,
// //         SCREEN_WIDTH,
// //         SCREEN_HEIGHT
// //     );
// // 
// //     if (!screen_) {
// //         std::cerr << "Texture creation failed: "
// //                   << SDL_GetError() << '\n';
// //         exit_display();
// //         return -1;
// //     }
// // 
// //     initialized_ = true;
// //     return 0;
// // }
// // 
// // int Display::update_display(const std::uint32_t* framebuffer)
// // {
// //     if (!initialized_ || !framebuffer) {
// //         return -1;
// //     }
// // 
// //     SDL_UpdateTexture(
// //         screen_,
// //         nullptr,
// //         framebuffer,
// //         SCREEN_WIDTH * static_cast<int>(sizeof(std::uint32_t))
// //     );
// // 
// //     SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
// //     SDL_RenderClear(renderer_);
// // 
// //     SDL_RenderCopy(
// //         renderer_,
// //         screen_,
// //         nullptr,
// //         nullptr
// //     );
// // 
// //     SDL_RenderPresent(renderer_);
// // 
// //     return 0;
// // }
// // 
// // int Display::exit_display()
// // {
// //     if (screen_) {
// //         SDL_DestroyTexture(screen_);
// //         screen_ = nullptr;
// //     }
// // 
// //     if (renderer_) {
// //         SDL_DestroyRenderer(renderer_);
// //         renderer_ = nullptr;
// //     }
// // 
// //     if (window_) {
// //         SDL_DestroyWindow(window_);
// //         window_ = nullptr;
// //     }
// // 
// //     if (initialized_) {
// //         SDL_Quit();
// //         initialized_ = false;
// //     }
// // 
// //     return 0;
// // }
// // 
// // } // namespace terminal
