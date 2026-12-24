cmake_minimum_required(VERSION 3.20)

project(altair
    VERSION 0.1.0
    DESCRIPTION "Intel 8080-based Altair 8800 emulator"
    LANGUAGES C CXX
)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "" FORCE)
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

enable_testing()

set(PROJECT_INCLUDE_DIR ${PROJECT_SOURCE_DIR}/include)
set(THIRD_PARTY_INCLUDE_DIR ${PROJECT_SOURCE_DIR}/third_party/8080)

# --- Core: bus, cards, clock, power, frontpanel, bridge, machine ---
add_library(altair_core STATIC
    src/altair.cpp
    src/MachineBuilder/MachineBuilder.cpp
    src/profile/profile.cpp
    src/image_loader/image_loader.cpp
    src/cli_options.cpp
    src/runtime/runtime.cpp

    src/s100/s100_bus.cpp
    src/clock/system_clock.cpp
    src/power/power_suply.cpp
    src/frontpanel/frontpanel.cpp
    src/frontpanel/cli_panel.cpp
    src/SerialBridge/serial_bridge.cpp

    src/cards/s100_ram_card.cpp
    src/cards/s100_rom_card.cpp
    src/cards/s100_uart_card.cpp
    src/cards/altair_disk_card.cpp
    src/cards/burcon_dcd.cpp
    src/cpu/cpu.cpp
    third_party/8080/i8080.c
)

target_include_directories(altair_core PUBLIC
    ${PROJECT_INCLUDE_DIR}
    ${THIRD_PARTY_INCLUDE_DIR}
)

target_compile_options(altair_core PUBLIC
    -Wall -Wextra -Wpedantic
)

# --- Main executable ---
add_executable(8080-computer src/main.cpp)
target_link_libraries(8080-computer PRIVATE altair_core)


# --- Optional SDL/OpenGL frontend ---
option(ALTAIR_WITH_SDL "Build SDL2/OpenGL frontend" OFF)
if(ALTAIR_WITH_SDL)
    find_package(SDL2 REQUIRED)
    find_package(OpenGL REQUIRED)
    target_link_libraries(8080-computer PRIVATE SDL2::SDL2 OpenGL::GL)
endif()

# --- Tests ---
add_executable(altair-io-test tests/altair_io_test.cpp)
target_link_libraries(altair-io-test PRIVATE altair_core)
add_test(NAME altair-io-test COMMAND altair-io-test)

add_executable(altair-disk-test tests/altair_disk_test.cpp)
target_link_libraries(altair-disk-test PRIVATE altair_core)
add_test(NAME altair-disk-test COMMAND altair-disk-test)

add_executable(burcon-dcd-test tests/burcon_dcd_test.cpp)
target_link_libraries(burcon-dcd-test PRIVATE altair_core)
add_test(NAME burcon-dcd-test COMMAND burcon-dcd-test)

add_executable(serial-bridge-test tests/serial_bridge_test.cpp)
target_link_libraries(serial-bridge-test PRIVATE altair_core)
add_test(NAME serial-bridge-test COMMAND serial-bridge-test)


# cmake_minimum_required(VERSION 3.20)
# 
# set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# 
# project(8080HomeComputer
#     VERSION 0.1.0
#     DESCRIPTION "Intel 8080-based virtual home computer"
#     LANGUAGES C CXX
# )
# 
# # Dependencies
# find_package(SDL2 REQUIRED)
# find_package(OpenGL REQUIRED)
# 
# # Language standards
# set(CMAKE_C_STANDARD 99)
# set(CMAKE_C_STANDARD_REQUIRED ON)
# 
# set(CMAKE_CXX_STANDARD 20)
# set(CMAKE_CXX_STANDARD_REQUIRED ON)
# set(CMAKE_CXX_EXTENSIONS OFF)
# 
# enable_testing()
# 
# # Common include directories
# set(PROJECT_INCLUDE_DIR
#     ${PROJECT_SOURCE_DIR}/include
# )
# 
# set(THIRD_PARTY_INCLUDE_DIR
#     ${PROJECT_SOURCE_DIR}/third_party/8080
# )
# 
# # Main application
# add_executable(8080-computer
#     src/main.cpp
# 
#     # S-100 bus and prototype machine
#     src/s100/s100_bus.cpp
# 
#     # Machine and system components
#     src/altair.cpp
#     src/clock/system_clock.cpp
#     src/power/power_suply.cpp
#     src/frontpanel/frontpanel.cpp
# 
#     # S-100 cards
#     src/cards/s100_ram_card.cpp
#     src/cards/s100_rom_card.cpp
#     src/cards/s100_uart_card.cpp
#     src/cards/altair_disk_card.cpp
#     src/cards/burcon_dcd.cpp
# 
#     # Front panel CLI
#     src/frontpanel/cli_panel.cpp
# 
#     # CPU
#     src/cpu/cpu.cpp
# 
#     # Terminal/serial bridge
#     src/SerialBridge/serial_bridge.cpp
# 
#     # Intel 8080 emulator
#     third_party/8080/i8080.c
# )
# 
# target_include_directories(8080-computer PRIVATE
#     ${PROJECT_INCLUDE_DIR}
#     ${THIRD_PARTY_INCLUDE_DIR}
# )
# 
# target_link_libraries(8080-computer PRIVATE
#     SDL2::SDL2
#     OpenGL::GL
# )
# 
# # Compiler warnings
# if(MSVC)
#     target_compile_options(8080-computer PRIVATE /W4)
# else()
#     target_compile_options(8080-computer PRIVATE
#         -Wall
#         -Wextra
#         -Wpedantic
#     )
# endif()
# 
# # Altair I/O test
# add_executable(altair-io-test
#     tests/altair_io_test.cpp
#     src/s100/s100_bus.cpp
#     src/cards/s100_uart_card.cpp
# )
# 
# target_include_directories(altair-io-test PRIVATE
#     ${PROJECT_INCLUDE_DIR}
#     ${THIRD_PARTY_INCLUDE_DIR}
# )
# 
# add_test(NAME altair-io-test COMMAND altair-io-test)
# 
# # Altair disk test
# add_executable(altair-disk-test
#     tests/altair_disk_test.cpp
#     src/cards/altair_disk_card.cpp
# )
# 
# target_include_directories(altair-disk-test PRIVATE
#     ${PROJECT_INCLUDE_DIR}
# )
# 
# add_test(NAME altair-disk-test COMMAND altair-disk-test)
# 
# # Burcon DCD test
# add_executable(burcon-dcd-test
#     tests/burcon_dcd_test.cpp
#     src/cards/burcon_dcd.cpp
# )
# 
# target_include_directories(burcon-dcd-test PRIVATE
#     ${PROJECT_INCLUDE_DIR}
# )
# 
# add_test(NAME burcon-dcd-test COMMAND burcon-dcd-test)
# 
# # Serial bridge test
# add_executable(serial-bridge-test
#     tests/serial_bridge_test.cpp
#     src/SerialBridge/serial_bridge.cpp
#     src/cards/s100_uart_card.cpp
# )
# 
# target_include_directories(serial-bridge-test PRIVATE
#     ${PROJECT_INCLUDE_DIR}
# )
# 
# add_test(NAME serial-bridge-test COMMAND serial-bridge-test)
