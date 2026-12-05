cmake_minimum_required(VERSION 3.20)

project(8080HomeComputer
    VERSION 0.1.0
    DESCRIPTION "Intel 8080-based virtual home computer"
    LANGUAGES C CXX
)

find_package(SDL2 REQUIRED)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


add_executable(8080-computer
    src/main.cpp
    src/bootstrap.cpp
    src/text_screen.cpp
    src/basic.cpp

    # Machine
    src/hardware/machine.cpp

    # CPU
    src/hardware/cpu/cpu.cpp

    # Bus
    src/hardware/bus/bus.cpp

    # Memory
    src/hardware/memory/memory.cpp
    src/hardware/memory/rom.cpp
    src/hardware/memory/ram.cpp

    # Video
    src/hardware/video/video.cpp
    src/hardware/video/framebuffer.cpp

    # Input
    src/hardware/input/keyboard.cpp

    # Serial communication
    src/hardware/devices/uart.cpp

    # Storage
    src/hardware/storage/storage.cpp
    src/hardware/storage/cassette.cpp
    src/hardware/storage/disk.cpp

    # Sound
    src/hardware/sound/sound.cpp

    # Timer
    src/hardware/timer/timer.cpp

    # Interrupts
    src/hardware/interrupt/interrupt.cpp

    # Intel 8080 emulator
    third_party/8080/i8080.c

# Terminal
src/terminal/terminal.cpp
src/terminal/display/display.cpp
src/terminal/keyboard/keyboard.cpp
src/terminal/crt/crt.cpp

)


target_include_directories(8080-computer PRIVATE
    ${PROJECT_SOURCE_DIR}/src
    ${PROJECT_SOURCE_DIR}/third_party/8080
)


target_link_libraries(8080-computer PRIVATE
    SDL2::SDL2
)


if(MSVC)
    target_compile_options(8080-computer PRIVATE /W4)
else()
    target_compile_options(8080-computer PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()

# cmake_minimum_required(VERSION 3.20)
# 
# project(8080HomeComputer
#     VERSION 0.1.0
#     DESCRIPTION "Intel 8080-based virtual home computer"
#     LANGUAGES C CXX
# )
# 
# find_package(SDL2 REQUIRED)
# 
# set(CMAKE_C_STANDARD 99)
# set(CMAKE_C_STANDARD_REQUIRED ON)
# 
# set(CMAKE_CXX_STANDARD 20)
# set(CMAKE_CXX_STANDARD_REQUIRED ON)
# set(CMAKE_CXX_EXTENSIONS OFF)
# 
# 
# add_executable(8080-computer
#     src/main.cpp
#     src/bootstrap.cpp
#     src/text_screen.cpp
#     src/basic.cpp
#     src/hardware/machine.cpp
#     src/hardware/cpu/cpu.cpp
#     src/hardware/bus/bus.cpp
# 
#     src/hardware/memory/memory.cpp
#     src/hardware/memory/rom.cpp
#     src/hardware/memory/ram.cpp
# 
#     src/hardware/video/video.cpp
#     src/hardware/video/framebuffer.cpp
#     src/hardware/input/keyboard.cpp
# 
#     src/hardware/storage/storage.cpp
#     src/hardware/storage/cassette.cpp
#     src/hardware/storage/disk.cpp
# 
#     src/hardware/sound/sound.cpp
#     src/hardware/timer/timer.cpp
#     src/hardware/interrupt/interrupt.cpp
# 
#     third_party/8080/i8080.c
# )
# 
# target_include_directories(8080-computer PRIVATE
#     ${PROJECT_SOURCE_DIR}/src
#     ${PROJECT_SOURCE_DIR}/third_party/8080
# )
# 
# target_link_libraries(8080-computer PRIVATE SDL2::SDL2)
# 
# if(MSVC)
#     target_compile_options(8080-computer PRIVATE /W4)
# else()
#     target_compile_options(8080-computer PRIVATE -Wall -Wextra -Wpedantic)
# endif()
