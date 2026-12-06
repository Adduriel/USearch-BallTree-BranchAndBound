
cmake_minimum_required(VERSION 3.20)

project(USearchBallTreeBranchAndBound LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

find_package(Threads REQUIRED)

set(PROJECT_INCLUDE_DIRS
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/numkong/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/stringzilla/include"
)

foreach(dep numkong stringzilla)
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${dep}/include")
        message(FATAL_ERROR
            "Falta ${dep}. Ejecuta: git submodule update --init --recursive"
        )
    endif()
endforeach()

function(configure_benchmark target)
    target_include_directories(${target}
        PRIVATE ${PROJECT_INCLUDE_DIRS}
    )
    target_link_libraries(${target}
        PRIVATE Threads::Threads
    )
endfunction()

add_executable(benchmark_hnsw_k50
    experiment/balltree/benchmark_hnsw_k50.cpp
)
configure_benchmark(benchmark_hnsw_k50)

add_executable(benchmark_us_k50
    experiment/balltree/benchmark_us_k50.cpp
)
configure_benchmark(benchmark_us_k50)

target_compile_definitions(benchmark_us_k50
    PRIVATE USEARCH_REPLACE_HNSW_WITH_BALLTREE
)

add_executable(test_punto_especifico
    experiment/balltree/test_punto_especifico.cpp
)
configure_benchmark(test_punto_especifico)

target_compile_definitions(test_punto_especifico
    PRIVATE USEARCH_REPLACE_HNSW_WITH_BALLTREE
)

add_custom_target(run_point_test
    COMMAND $<TARGET_FILE:test_punto_especifico>
    DEPENDS test_punto_especifico
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    USES_TERMINAL
)

add_custom_target(run_sift_small
    COMMAND $<TARGET_FILE:benchmark_us_k50>
            sift128 10000 20 50
    COMMAND $<TARGET_FILE:benchmark_hnsw_k50>
            sift128 10000 20 50 64
    DEPENDS benchmark_us_k50 benchmark_hnsw_k50
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    USES_TERMINAL
)

add_custom_target(run_sift_full
    COMMAND $<TARGET_FILE:benchmark_us_k50>
            sift128 1000000 50 50
    COMMAND $<TARGET_FILE:benchmark_hnsw_k50>
            sift128 1000000 50 50 64
    DEPENDS benchmark_us_k50 benchmark_hnsw_k50
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    USES_TERMINAL
)

add_custom_target(run_glove_full
    COMMAND $<TARGET_FILE:benchmark_us_k50>
            glove100 1183514 50 50
    COMMAND $<TARGET_FILE:benchmark_hnsw_k50>
            glove100 1183514 50 50 64
    DEPENDS benchmark_us_k50 benchmark_hnsw_k50
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    USES_TERMINAL
)
