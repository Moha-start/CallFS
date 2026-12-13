cmake_minimum_required(VERSION 3.10)

project(CallFS LANGUAGES C)

# Use C11 (also allows identical typedef redefinitions like `uint` across files)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Create the CallFS executable from CLI.c and str.c
add_executable(CallFS
    main.c
    mouve.c
    CLI.c
    str.c
    file.c
)

# Include headers (CallFS.h, str.h) from the current directory
target_include_directories(CallFS PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# Enable standard compiler warnings
if(MSVC)
    target_compile_options(CallFS PRIVATE /W4)
else()
    target_compile_options(CallFS PRIVATE -Wall -Wextra)
endif()