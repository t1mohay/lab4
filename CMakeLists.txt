cmake_minimum_required(VERSION 3.24)
project(lab4 LANGUAGES CXX)

find_package(Boost 1.82 CONFIG QUIET COMPONENTS container_hash)
if(NOT TARGET Boost::container_hash)
    include(FetchContent)
    set(BOOST_INCLUDE_LIBRARIES container_hash)
    FetchContent_Declare(
        Boost
        URL https://github.com/boostorg/boost/releases/download/boost-1.89.0/boost-1.89.0-cmake.tar.xz
        URL_HASH SHA256=67acec02d0d118b5de9eb441f5fb707b3a1cdd884be00ca24b9a73c995511f74
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(Boost)
endif()

add_library(lab4 INTERFACE)
target_compile_features(lab4 INTERFACE cxx_std_20)
target_include_directories(lab4 INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(lab4 INTERFACE Boost::container_hash)

add_executable(lab4_demo main.cpp)
target_link_libraries(lab4_demo PRIVATE lab4)
set_target_properties(lab4_demo PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/bin/$<CONFIG>"
)

include(CTest)
if(BUILD_TESTING)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    set(gtest_force_shared_crt ON CACHE BOOL "Use the shared MSVC runtime for GoogleTest")
    FetchContent_MakeAvailable(googletest)

    add_executable(lab4_tests tests.cpp)
    target_link_libraries(lab4_tests PRIVATE lab4 GTest::gtest_main)

    include(GoogleTest)
    gtest_discover_tests(lab4_tests)
endif()
