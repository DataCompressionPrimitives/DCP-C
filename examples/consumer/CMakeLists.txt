cmake_minimum_required(VERSION 3.16)

project(DCPConsumer LANGUAGES C)

set(CMAKE_C_STANDARD 90)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(DCP CONFIG REQUIRED)

add_executable(consumer consumer.c)
target_link_libraries(consumer PRIVATE DCP::dcp)
