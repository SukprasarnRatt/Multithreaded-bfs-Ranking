cmake_minimum_required(VERSION 3.10)

project(MultithreadedBFSRanking)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include_directories(include)

find_package(Threads REQUIRED)

add_executable(bfs
    src/main.cpp
)

target_compile_options(bfs PRIVATE -O3 -march=native)

target_link_libraries(bfs PRIVATE Threads::Threads)