cmake_minimum_required(VERSION 3.21)
project(GasLayoutGenerator)

set(CMAKE_CXX_STANDARD 20)

add_library(${PROJECT_NAME} SHARED
    src/main.cpp
    src/Gen.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE src)

# Geode SDK
include($ENV{GEODE_SDK}/cmake/GeodeSDK.cmake)

setup_geode_mod(${PROJECT_NAME})
