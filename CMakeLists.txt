cmake_minimum_required(VERSION 3.16)

project(econ_clickhouse_udf LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(econ_udf
    src/main.cpp
)

target_compile_options(econ_udf PRIVATE -Wall -Wextra -Wpedantic -O2)
