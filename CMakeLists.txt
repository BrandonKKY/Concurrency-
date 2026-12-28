cmake_minimum_required(VERSION 3.25)
project(concurrency LANGUAGES CXX)

# Use the newest standard this compiler supports. The flags are tested directly
# because CMake's own list of standards can lag behind the compiler.
include(CheckCXXCompilerFlag)
if(MSVC)
  set(standard_flag /std:c++latest)
else()
  foreach(standard 26 23 2b 20)
    check_cxx_compiler_flag(-std=c++${standard} HAS_CXX${standard})
    if(HAS_CXX${standard})
      set(standard_flag -std=c++${standard})
      break()
    endif()
  endforeach()
endif()
if(NOT standard_flag)
  message(FATAL_ERROR "This compiler has no C++20 support. Please install a newer one.")
endif()
message(STATUS "Using ${standard_flag}")

set(CMAKE_EXPORT_COMPILE_COMMANDS ON) # for clangd / editor autocomplete

set(SANITIZE "" CACHE STRING "Value for -fsanitize=, e.g. thread or address,undefined")

find_package(Threads REQUIRED)
find_package(TBB QUIET) # optional: libstdc++ needs it for std::execution::par

add_library(options INTERFACE)
target_compile_options(options INTERFACE ${standard_flag})
target_link_libraries(options INTERFACE Threads::Threads)
if(TBB_FOUND)
  target_link_libraries(options INTERFACE TBB::tbb)
endif()

if(MSVC)
  target_compile_options(options INTERFACE /W4 /permissive- /Zc:__cplusplus)
else()
  target_compile_options(options INTERFACE -Wall -Wextra -Wpedantic -Wshadow)
  if(SANITIZE)
    target_compile_options(options INTERFACE -fsanitize=${SANITIZE} -fno-omit-frame-pointer)
    target_link_options(options INTERFACE -fsanitize=${SANITIZE})
  endif()
endif()

# Every src/<section>/<name>.cpp is its own program with its own main(),
# built to <build dir>/<section>/<name>. New files are picked up automatically.
file(GLOB_RECURSE sources CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/*.cpp")
foreach(source IN LISTS sources)
  cmake_path(RELATIVE_PATH source BASE_DIRECTORY "${CMAKE_SOURCE_DIR}/src" OUTPUT_VARIABLE path)
  cmake_path(GET path PARENT_PATH section)
  cmake_path(GET path STEM LAST_ONLY name)
  string(MAKE_C_IDENTIFIER "ex_${section}_${name}" target)

  add_executable(${target} "${source}")
  target_link_libraries(${target} PRIVATE options)
  set_target_properties(${target} PROPERTIES
    OUTPUT_NAME "${name}"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/${section}")
endforeach()
