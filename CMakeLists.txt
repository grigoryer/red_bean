cmake_minimum_required(VERSION 4.1)
project(coffee_chess_engine VERSION 0.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_program(CLANG_TIDY_EXE NAMES "clang-tidy")
if(CLANG_TIDY_EXE)
    set(CMAKE_CXX_CLANG_TIDY "${CLANG_TIDY_EXE}")
endif()

file(GLOB SOURCES "src/*")

add_executable(red_bean ${SOURCES})

# The generated file contains only network data; skip source-style linting.
set_source_files_properties(src/nnue_weights.cpp PROPERTIES SKIP_LINTING ON)

target_compile_options(red_bean PRIVATE -fconstexpr-steps=1000000000 -march=native -O3 -flto) #)
