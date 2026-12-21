cmake_minimum_required(VERSION 3.20)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(8080HomeComputer
    VERSION 0.1.0
    DESCRIPTION "Intel 8080-based virtual home computer"
    LANGUAGES C CXX
)

find_package(SDL2 REQUIRED)
find_package(OpenGL REQUIRED)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


enable_testing()
add_executable(8080-computer
    src/main.cpp

    # S-100 bus and prototype machine
    src/machine/s100/s100_bus.cpp

    # Machine and system components
    src/machine/machine.cpp
    src/machine/clock/system_clock.cpp
    src/machine/power/power_suply.cpp
    src/machine/frontpanel/frontpanel.cpp

    # S-100 cards
    src/machine/cards/s100_ram_card.cpp
    src/machine/cards/s100_rom_card.cpp
    src/machine/cards/s100_uart_card.cpp
    src/machine/cards/altair_disk_card.cpp
    src/machine/cards/burcon_dcd.cpp

    # Front panel CLI
    src/machine/frontpanel/cli_panel.cpp

    # CPU
    src/machine/cpu/cpu.cpp

    # Terminal/serial bridge
    src/machine/SerialBridge/serial_bridge.cpp

    # Intel 8080 emulator
    third_party/8080/i8080.c
)

add_executable(altair-io-test
    tests/altair_io_test.cpp
    src/machine/s100/s100_bus.cpp
    src/machine/cards/s100_uart_card.cpp
)
add_executable(altair-disk-test
    tests/altair_disk_test.cpp
    src/machine/cards/altair_disk_card.cpp
)
target_include_directories(altair-disk-test PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)
add_test(NAME altair-disk-test COMMAND altair-disk-test)
add_executable(burcon-dcd-test
    tests/burcon_dcd_test.cpp
    src/machine/cards/burcon_dcd.cpp
)
target_include_directories(burcon-dcd-test PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)
add_test(NAME burcon-dcd-test COMMAND burcon-dcd-test)
add_executable(serial-bridge-test
    tests/serial_bridge_test.cpp
    src/machine/SerialBridge/serial_bridge.cpp
    src/machine/cards/s100_uart_card.cpp
)
target_include_directories(serial-bridge-test PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)
add_test(NAME serial-bridge-test COMMAND serial-bridge-test)
target_include_directories(altair-io-test PRIVATE
    ${PROJECT_SOURCE_DIR}/src
    ${PROJECT_SOURCE_DIR}/third_party/8080
)

target_include_directories(8080-computer PRIVATE
    ${PROJECT_SOURCE_DIR}/src
    ${PROJECT_SOURCE_DIR}/third_party/8080
)

target_link_libraries(8080-computer PRIVATE
    SDL2::SDL2
    OpenGL::GL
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
