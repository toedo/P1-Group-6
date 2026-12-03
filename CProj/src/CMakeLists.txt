add_library(csv_importer csv_importer.c)
add_library(pathAlgorithms pathAlgorithms.c)
add_library(graph graph.c)


target_include_directories(csv_importer PUBLIC csv_importer.h)
target_include_directories(pathAlgorithms PUBLIC pathAlgorithms.h)
target_include_directories(graph PUBLIC graph.h)

add_executable(import_aalborg_data test_import_aalborg_data.c)
target_link_libraries(import_aalborg_data csv_importer
        graph
        pathAlgorithms)