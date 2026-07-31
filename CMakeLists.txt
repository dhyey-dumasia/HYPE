cmake_minimum_required(VERSION 3.18)
project(LogStreamAnalytics LANGUAGES CXX CUDA)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_STANDARD 17)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)

# Minimum compute capability 6.0 (required for float atomicAdd).
set(CMAKE_CUDA_ARCHITECTURES 60)

add_executable(log_analytics
    main.cu
    parser_kernel.cu
    log_generator.cpp
    log_parser.cpp
)

target_include_directories(log_analytics PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_compile_options(log_analytics PRIVATE
    $<$<COMPILE_LANGUAGE:CUDA>:-O3 --expt-relaxed-constexpr>
    $<$<COMPILE_LANGUAGE:CXX>:-O3>
)

# Enable separable compilation if the project grows beyond a single TU.
set_target_properties(log_analytics PROPERTIES
    CUDA_SEPARABLE_COMPILATION ON
)
