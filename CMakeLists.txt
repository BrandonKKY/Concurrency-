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
  if(SANITIZE MATCHES "thread")
    message(FATAL_ERROR "MSVC has no ThreadSanitizer. Run the tsan preset in WSL instead (see README.md).")
  elseif(SANITIZE MATCHES "address")
    # MSVC has AddressSanitizer but not UBSan. It can't be combined with the
    # /RTC runtime checks that CMake turns on in Debug, or incremental linking.
    message(STATUS "MSVC: using AddressSanitizer only (no UBSan)")
    string(REGEX REPLACE "/RTC[1csu]+" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
    target_compile_options(options INTERFACE /fsanitize=address)
    target_link_options(options INTERFACE /INCREMENTAL:NO)
    # Programs need the ASan runtime DLL, which sits next to the compiler.
    cmake_path(GET CMAKE_CXX_COMPILER PARENT_PATH compiler_dir)
    file(GLOB asan_dlls "${compiler_dir}/clang_rt.asan_*dynamic-*.dll")
  elseif(SANITIZE)
    message(FATAL_ERROR "MSVC does not support SANITIZE=${SANITIZE}.")
  endif()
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

  add_executable(${target} "${source}" "src/02_Thread_Management/Launching_and_Running_a_Thread.cpp")
  target_link_libraries(${target} PRIVATE options)
  set_target_properties(${target} PROPERTIES
    OUTPUT_NAME "${name}"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/${section}")
  if(asan_dlls)
    add_custom_command(TARGET ${target} POST_BUILD
      COMMAND "${CMAKE_COMMAND}" -E copy_if_different ${asan_dlls} "$<TARGET_FILE_DIR:${target}>"
      VERBATIM)
  endif()
endforeach()
