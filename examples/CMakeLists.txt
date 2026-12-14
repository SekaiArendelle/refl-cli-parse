cmake_minimum_required(VERSION 4.2)
project(refl_cli_examples LANGUAGES CXX)

set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(CMAKE_CXX_EXTENSIONS OFF)
if(PROJECT_IS_TOP_LEVEL)
    add_subdirectory(.. library)
endif()

add_executable(mycli src/mycli.cc)
target_link_libraries(mycli PRIVATE refl_cli_parse::refl_cli_parse)
target_compile_options(mycli PRIVATE -Wall -Wextra -Werror=switch -fno-exceptions)
