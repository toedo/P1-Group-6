cmake_minimum_required(VERSION 3.14)

project(CProj C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Don't build Raylib's examples
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

# Add Raylib first
add_subdirectory(external/raylib)

# Then add our source directory
add_subdirectory(src)