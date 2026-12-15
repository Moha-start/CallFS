cmake_minimum_required(VERSION 3.10)

project(CallFS LANGUAGES C)

# Use C11 (also allows identical typedef redefinitions like `uint` across files)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Shared include directory and compiler warnings for all targets
add_library(callfs_options INTERFACE)
target_include_directories(callfs_options INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
if(MSVC)
    target_compile_options(callfs_options INTERFACE /W4)
else()
    target_compile_options(callfs_options INTERFACE -Wall -Wextra)
endif()

# Small static libraries (one per module)
add_library(str STATIC str.c)
target_link_libraries(str PUBLIC callfs_options)

add_library(file STATIC file.c)
target_link_libraries(file PUBLIC callfs_options str CLI)

add_library(CLI STATIC CLI.c)
target_link_libraries(CLI PUBLIC callfs_options str file)

add_library(mouve STATIC mouve.c)
target_link_libraries(mouve PUBLIC callfs_options CLI file)

# Final executable (only compiles main.c and links the libraries)
add_executable(CallFS main.c)
target_link_libraries(CallFS PRIVATE CLI mouve)