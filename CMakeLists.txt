cmake_minimum_required(VERSION 3.10)
project(PokerPlayground)
set(CMAKE_CXX_STANDARD 23)

# Allow includes from the root of the repo
include_directories(${CMAKE_SOURCE_DIR})

# Put all binaries in the build directory
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

add_subdirectory(games)
add_subdirectory(samples)
add_subdirectory(poker)
