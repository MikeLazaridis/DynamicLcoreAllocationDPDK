cmake_minimum_required(VERSION 3.16)
project(UniProject C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_EXTENSIONS ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(DPDK REQUIRED libdpdk)

add_executable(UniProject
        main.c
        env.c
        port.c
        app.c
        mapping.c
        stats.c
        forward.c
        worker.c
        gen.c
        latency.c
        sink.c
        cpu.c
)

target_include_directories(UniProject PRIVATE ${DPDK_INCLUDE_DIRS})
target_compile_options(UniProject PRIVATE -O2 -g -Wall -Wextra ${DPDK_CFLAGS})
target_link_libraries(UniProject PRIVATE ${DPDK_LDFLAGS})