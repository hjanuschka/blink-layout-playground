cmake_minimum_required(VERSION 3.16)
project(blinkie LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_compile_options(-Wall -Wextra -Wpedantic -Werror)

add_library(blinkie STATIC
  src/builder.cc
  src/block_layout_algorithm.cc
  src/inline_layout_algorithm.cc
  src/layout_algorithm.cc
  src/ascii_paint.cc
)
target_include_directories(blinkie PUBLIC ${CMAKE_SOURCE_DIR}/include)

add_executable(blinkie_demo apps/blinkie_demo.cc)
target_link_libraries(blinkie_demo PRIVATE blinkie)

enable_testing()
add_subdirectory(tests)
