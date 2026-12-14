cmake_minimum_required(VERSION 4.2)
project(refl_cli_parse VERSION 0.1.0 LANGUAGES CXX)

include(cmake/reflection.cmake)
add_library(refl_cli_parse INTERFACE)
add_library(refl_cli_parse::refl_cli_parse ALIAS refl_cli_parse)
target_include_directories(refl_cli_parse INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(refl_cli_parse INTERFACE cxx_std_26)
target_compile_options(refl_cli_parse INTERFACE $<$<COMPILE_LANGUAGE:CXX>:-freflection>)

if(PROJECT_IS_TOP_LEVEL)
    enable_testing()
    add_subdirectory(tests)
endif()
