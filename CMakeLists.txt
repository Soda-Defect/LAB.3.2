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
    lr1/common
    lr1/smart_pointer
)

add_library(catalog
    src/catalog/Catalog.cpp
    src/catalog/Catalog.h
    src/catalog/StudentRecord.h
    src/search/AvlTree.h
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
include(FetchContent)
FetchContent_Declare(googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.17.0
    GIT_SHALLOW TRUE
)
set(BUILD_GMOCK OFF)
set(INSTALL_GTEST OFF)
set(gtest_force_shared_crt ON)
FetchContent_MakeAvailable(googletest)

add_library(test_runner STATIC tests/TestRunner.cpp)
target_link_libraries(test_runner PUBLIC GTest::gtest PRIVATE Qt${QT_VERSION_MAJOR}::Core)

add_executable(catalog_tests
    tests/main.cpp
    tests/DictionaryTests.cpp
    tests/CatalogTests.cpp
    tests/IndexTests.cpp
    tests/CsvTests.cpp
    tests/BenchmarkTests.cpp
)
target_link_libraries(catalog_tests PRIVATE catalog test_runner)

add_library(catalog_ui ui/MainWindow.cpp ui/StudentsModel.cpp)
target_include_directories(catalog_ui PUBLIC ui)
target_link_libraries(catalog_ui PUBLIC catalog Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Concurrent)
target_compile_definitions(catalog_ui PRIVATE CATALOG_TESTS_FILENAME="$<TARGET_FILE_NAME:catalog_tests>")
add_dependencies(catalog_ui catalog_tests)

add_executable(student_catalog ui/main.cpp)
target_link_libraries(student_catalog PRIVATE catalog_ui)
enable_testing()
add_test(NAME catalog_tests COMMAND catalog_tests)
add_executable(interface_tests tests/InterfaceTests.cpp)
target_link_libraries(interface_tests PRIVATE catalog_ui test_runner)
add_test(NAME interface_tests COMMAND interface_tests)
set_tests_properties(interface_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
