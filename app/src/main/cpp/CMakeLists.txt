cmake_minimum_required(VERSION 3.22.1)
project(pmm_engine)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(oboe REQUIRED CONFIG)

add_library(pmm_engine SHARED sampler.cpp)
target_link_libraries(pmm_engine oboe::oboe log)