cmake_minimum_required(VERSION 3.16)
project(kyberslash_toy LANGUAGES CXX)

add_library(toy_arithmetic STATIC
    src/baseline.cpp
    src/alternative.cpp
)
target_compile_features(toy_arithmetic PUBLIC cxx_std_17)

add_executable(toy_benchmark src/benchmark.cpp)
target_link_libraries(toy_benchmark PRIVATE toy_arithmetic)
