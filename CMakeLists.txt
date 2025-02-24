cmake_minimum_required(VERSION 3.10)

# Project name
project(SATSolver VERSION 1.0 LANGUAGES CXX)

# Use C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Set binary output directory
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Include source directory
include_directories(src)

# Collect all source files
file(GLOB_RECURSE SOURCES "src/*.cpp")


set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O0")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O0")

# Define the executable
add_executable(sat_solver ${SOURCES})
