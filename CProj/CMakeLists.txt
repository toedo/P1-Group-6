cmake_minimum_required(VERSION 3.14)
project(Cproj)
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_subdirectory(src)

# Don't build Raylib's examples
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

# Add Raylib to our project
add_subdirectory(external/raylib)

# Build code as a static library
add_library(MyProject STATIC
        src/csv_importer.c
        src/graph.c
        src/pathAlgorithms.c
)

# Make headers available
target_include_directories(MyProject PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)
# Link Raylib to your library
target_link_libraries(MyProject PUBLIC raylib)

