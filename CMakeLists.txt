cmake_minimum_required(VERSION 3.16)

project(LumBr VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# O nome do módulo pkg-config do Lua 5.4 varia entre distros: lua5.4 no Debian
# e no Ubuntu, lua54 no Arch. O genérico "lua" fica por último, porque pode
# apontar para outra versão.
find_package(PkgConfig REQUIRED)
pkg_search_module(LUA REQUIRED IMPORTED_TARGET lua5.4 lua-5.4 lua54 lua)

if(LUA_VERSION VERSION_LESS 5.4 OR NOT LUA_VERSION VERSION_LESS 5.5)
    message(FATAL_ERROR
        "O LumBr exige Lua 5.4, mas o pkg-config encontrou a versão ${LUA_VERSION}.")
endif()

add_executable(lumbr
    src/main.c
    src/core/config_path.c
    src/scripting/lua_api.c
    src/scripting/lua_runtime.c
)

target_include_directories(lumbr PRIVATE src)
target_compile_definitions(lumbr PRIVATE LUMBR_VERSION="${PROJECT_VERSION}")
target_compile_options(lumbr PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(lumbr PRIVATE PkgConfig::LUA)

# Demonstração do backend X11, ainda independente do executável principal.
option(LUMBR_BUILD_X11_DEMO "Compila a demonstração do backend X11 (exige XCB)" ON)

if(LUMBR_BUILD_X11_DEMO)
    pkg_check_modules(XCB REQUIRED IMPORTED_TARGET xcb)

    add_executable(lumbr-x11-demo
        examples/x11_demo.c
        src/platform/x11/x11_backend.c
    )

    target_include_directories(lumbr-x11-demo PRIVATE src)
    target_compile_options(lumbr-x11-demo PRIVATE -Wall -Wextra -Wpedantic)
    target_link_libraries(lumbr-x11-demo PRIVATE PkgConfig::XCB)
endif()

enable_testing()
add_subdirectory(tests)
