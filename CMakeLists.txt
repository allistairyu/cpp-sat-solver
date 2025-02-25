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

# Set default build type to Release if not specified
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Enable debug mode only in Debug builds
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_definitions(-DDEBUG_MODE)  # Define DEBUG_MODE globally
    set(SANITIZER_FLAGS "-fsanitize=address,undefined") # Enable AddressSanitizer (ASan) & Undefined Behavior Sanitizer (UBSan)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O0 ${SANITIZER_FLAGS} -g")
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O0 ${SANITIZER_FLAGS} -g")
endif()

# Define the executable
add_executable(sat_solver ${SOURCES})
