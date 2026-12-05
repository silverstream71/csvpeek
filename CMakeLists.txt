cmake_minimum_required(VERSION 3.10)
project(csvpeek VERSION 1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(csvpeek_lib src/csv.cpp)
target_include_directories(csvpeek_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(csvpeek src/main.cpp)
target_link_libraries(csvpeek PRIVATE csvpeek_lib)

enable_testing()
add_executable(csvpeek_tests tests/test_csv.cpp)
target_link_libraries(csvpeek_tests PRIVATE csvpeek_lib)
add_test(NAME csvpeek_tests COMMAND csvpeek_tests)
