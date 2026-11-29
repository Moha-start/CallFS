cmake_minimum_required(VERSION 3.10)

project(CLI LANGUAGES C)

# Use C11 (also allows identical typedef redefinitions like `uint` across files)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Create the CLI executable from CLI.c and str.c
add_executable(CLI
    main.c
    mouve.c
    CLI.c
    str.c
)

# Include headers (CLI.h, str.h) from the current directory
target_include_directories(CLI PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# Enable standard compiler warnings
if(MSVC)
    target_compile_options(CLI PRIVATE /W4)
else()
    target_compile_options(CLI PRIVATE -Wall -Wextra)
endif()