cmake_minimum_required(VERSION 3.20)
project(PokerPlayground LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(CTest)

# Allow includes from the root of the repo
include_directories(${CMAKE_SOURCE_DIR})

# Put all binaries in the build directory
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

add_subdirectory(games)
add_subdirectory(poker)
add_subdirectory(samples)
