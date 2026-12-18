# Make the src directory available for header files
set(SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR})

# Graph library
add_library(graph graph.c)

target_include_directories(graph PUBLIC
        ${SRC_DIR}
)

target_link_libraries(graph PUBLIC raylib)


# CSV importer library
add_library(csv_importer csv_importer.c)

target_include_directories(csv_importer PUBLIC
        ${SRC_DIR}
)

target_link_libraries(csv_importer PUBLIC graph)


# Path algorithms library
add_library(pathAlgorithms pathAlgorithms.c)

target_include_directories(pathAlgorithms PUBLIC
        ${SRC_DIR}
)

target_link_libraries(pathAlgorithms PUBLIC graph)


# Integration test for importing
add_executable(import_aalborg_data
        test_import_aalborg_data.c
)

target_link_libraries(import_aalborg_data PRIVATE
        csv_importer
        graph
        pathAlgorithms
)

# Integration test for trimming and pathfinding
add_executable(cassiopeia
        test_trim_and_path_cassiopeia.c
)

target_link_libraries(cassiopeia PRIVATE
        csv_importer
        graph
        pathAlgorithms
)

# Testing Dijkstra
add_executable(test_dijkstra test_dijkstra.c)
target_link_libraries(test_dijkstra PRIVATE pathAlgorithms graph)

# Testing AStar
add_executable(testAStar testAStar.c)
target_link_libraries(testAStar PRIVATE pathAlgorithms graph)

# Testing DCPP
add_executable(test_DCPP
        test_directed_CPP.c
)

target_link_libraries(test_DCPP PRIVATE
        csv_importer
        graph
        pathAlgorithms
)

#Testing time to run algorithms
add_executable(test_time
        test_time.c
)

target_link_libraries(test_time PRIVATE
        csv_importer
        graph
        pathAlgorithms
)

add_executable(test_random_paths_compare
        test_random_paths_compare.c
)

target_link_libraries(test_random_paths_compare PRIVATE
        csv_importer
        graph
        pathAlgorithms
)

add_executable(test_AAL
        test_DCPP_AAL.c
)

target_link_libraries(test_AAL PRIVATE
        csv_importer
        graph
        pathAlgorithms
)