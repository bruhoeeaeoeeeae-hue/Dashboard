cmake_minimum_required(VERSION 3.20)

project(Dashboard VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(Dashboard WIN32
    src/main.cpp
)

target_compile_definitions(Dashboard PRIVATE
    UNICODE
    _UNICODE
    NOMINMAX
    WIN32_LEAN_AND_MEAN
)

if(MSVC)
    target_compile_options(Dashboard PRIVATE /W4 /permissive-)
else()
    target_compile_options(Dashboard PRIVATE -Wall -Wextra)
endif()
