cmake_minimum_required(VERSION 3.16)
project(SkyLetters CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)

file(GLOB GAME_SOURCES src/core/*.cpp src/game/*.cpp)

add_executable(skyletters sim/main.cpp ${GAME_SOURCES})
target_compile_options(skyletters PRIVATE -Wall -Wextra)
target_link_libraries(skyletters PRIVATE PkgConfig::SDL2)
