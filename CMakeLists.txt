cmake_minimum_required(VERSION 3.25)

project(
    fash
    VERSION 0.0.1
)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON CACHE INTERNAL "")
if(CMAKE_EXPORT_COMPILE_COMMANDS)
    set(CMAKE_C_STANDARD_INCLUDE_DIRECTORIES
        ${CMAKE_C_IMPLICIT_INCLUDE_DIRECTORIES})
endif()

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/BLAKE3")

add_executable(fash "src/build.c")
target_include_directories(fash PRIVATE "src")
target_link_libraries(fash PRIVATE blake3)
set_property(TARGET fash PROPERTY C_STANDARD 99)
