cmake_minimum_required(VERSION 3.16)
project(StudentCatalog LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
    add_compile_options(/utf-8)
endif()
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Concurrent)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Concurrent)
add_library(lr1_headers INTERFACE)
target_include_directories(lr1_headers INTERFACE
    lr1
    lr1/BinaryTree
    lr1/containers
    lr1/exceptions
    lr1/smart_pointer
)

add_library(catalog
    src/catalog/Catalog.cpp
    src/catalog/Catalog.h
    src/catalog/StudentRecord.h
    src/search/Dictionary.h
    src/search/Indexes.h
    src/csv/Csv.cpp
    src/csv/Csv.h
    src/benchmark/Benchmark.cpp
    src/benchmark/Benchmark.h
)
target_include_directories(catalog PUBLIC src)
target_link_libraries(catalog PUBLIC lr1_headers Qt${QT_VERSION_MAJOR}::Core)
target_compile_definitions(catalog PUBLIC QT_NO_KEYWORDS)
add_library(catalog_checks tests/Checks.cpp)
target_include_directories(catalog_checks PUBLIC tests)
target_link_libraries(catalog_checks PUBLIC catalog)
add_library(catalog_ui ui/MainWindow.cpp ui/StudentsModel.cpp)
target_include_directories(catalog_ui PUBLIC ui)
target_link_libraries(catalog_ui PUBLIC catalog_checks Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Concurrent)
add_executable(student_catalog ui/main.cpp)
target_link_libraries(student_catalog PRIVATE catalog_ui)
enable_testing()
add_executable(catalog_tests tests/main.cpp)
target_link_libraries(catalog_tests PRIVATE catalog_checks)
add_test(NAME catalog_tests COMMAND catalog_tests)
add_executable(interface_tests tests/InterfaceTests.cpp)
target_link_libraries(interface_tests PRIVATE catalog_ui)
add_test(NAME interface_tests COMMAND interface_tests)
set_tests_properties(interface_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
