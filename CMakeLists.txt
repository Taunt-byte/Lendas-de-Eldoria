cmake_minimum_required(VERSION 3.16)

project(LendasDeEldoria VERSION 0.1.0 LANGUAGES C)

# ---------------------------------------------------------------
# Padrao da linguagem
# ---------------------------------------------------------------
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # ajuda o IntelliSense do VS Code

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Tipo de build" FORCE)
endif()

# ---------------------------------------------------------------
# Dependencias (MSYS2 UCRT64 fornece os arquivos de config do CMake)
# ---------------------------------------------------------------
find_package(SDL2       REQUIRED CONFIG)
find_package(SDL2_image REQUIRED CONFIG)
find_package(SDL2_ttf   REQUIRED CONFIG)
find_package(SDL2_mixer REQUIRED CONFIG)

# ---------------------------------------------------------------
# Executavel
# ---------------------------------------------------------------
file(GLOB_RECURSE ELDORIA_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/*.c")

add_executable(LendasDeEldoria ${ELDORIA_SOURCES})

target_include_directories(LendasDeEldoria PRIVATE "${CMAKE_SOURCE_DIR}/include")

# SDL2main precisa vir antes de SDL2 no Windows/MinGW
if(TARGET SDL2::SDL2main)
    target_link_libraries(LendasDeEldoria PRIVATE SDL2::SDL2main)
endif()

target_link_libraries(LendasDeEldoria PRIVATE
    SDL2::SDL2
    SDL2_image::SDL2_image
    SDL2_ttf::SDL2_ttf
    SDL2_mixer::SDL2_mixer
)

if(NOT WIN32)
    target_link_libraries(LendasDeEldoria PRIVATE m)
endif()

if(MSVC)
    target_compile_options(LendasDeEldoria PRIVATE /W4)
else()
    target_compile_options(LendasDeEldoria PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Em Release no Windows, abre sem a janela de console
if(WIN32 AND CMAKE_BUILD_TYPE STREQUAL "Release")
    set_target_properties(LendasDeEldoria PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

# ---------------------------------------------------------------
# Copia assets/ e config/ para junto do executavel
# ---------------------------------------------------------------
add_custom_command(TARGET LendasDeEldoria POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:LendasDeEldoria>/assets"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/config" "$<TARGET_FILE_DIR:LendasDeEldoria>/config"
    COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:LendasDeEldoria>/saves"
    COMMENT "Copiando assets e config para a pasta do executavel"
)
