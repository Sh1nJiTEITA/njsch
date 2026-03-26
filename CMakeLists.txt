cmake_minimum_required(VERSION 3.15)
project(njsch CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(BUILD_TESTS "Should build tests" ON)

add_library(sch INTERFACE)
add_library(nj::sch ALIAS sch)

target_include_directories(sch INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include/")

if (BUILD_TESTS)
    find_package(GTest REQUIRED)
    set(TEST_SOURCES 
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/validator_test.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/field_test.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/scheme_test.cpp"
    )
    add_executable(tests ${TEST_SOURCES})
    target_link_libraries(tests PRIVATE nj::sch GTest::gtest_main)
endif()
