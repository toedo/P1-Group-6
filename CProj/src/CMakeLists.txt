add_library(csv_importer csv_importer.c
        graph.c
        graph.h)
add_library(pathAlgorithms pathAlgorithms.c
        graph.c
        graph.h)


target_include_directories(csv_importer PUBLIC csv_importer.h)
add_executable(import_aalborg_data test_import_aalborg_data.c
        graph.c
        graph.h)
target_link_libraries(import_aalborg_data csv_importer)