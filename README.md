# Concurrency

Learning and practising concurrency in modern C++.

## Requirements

- CMake 3.25+ and Ninja
- A recent compiler. GCC 14+ or Clang 17+ builds as C++26; older ones use the
  newest standard they support.

## Adding a program

Create `src/<section>/<name>.cpp` with its own `main()`, for example
`src/01_threads/hello.cpp`. There is no CMake to edit. Each file is a separate
program.

## Running

```bash
./run.sh 01_threads/hello          # debug
./run.sh 01_threads/hello tsan     # check for data races and deadlocks
./run.sh 01_threads/hello asan     # check for memory errors and undefined behaviour
./run.sh 01_threads/hello release  # optimised, for timing
```

Run with `tsan` often: racy code can look correct on every normal run.
ThreadSanitizer needs GCC or Clang on Linux or macOS (on Windows, use WSL).

`./run.sh 00_setup/check` lists the concurrency features your compiler supports.

## Visual Studio (Windows)

Use **File > Open > Folder**, pick the `debug` preset, select your program next
to the Run button and press Ctrl+F5. After adding a file, use
**Project > Configure Cache** so it shows up in the list.

- `asan` works, but checks memory errors only: MSVC has no UBSan.
- `tsan` stops with an error: MSVC has no ThreadSanitizer. Use `run.sh` in WSL.

## Choosing a compiler

Set `CXX` before the first build. To switch later, delete `build/` first.

```bash
rm -rf build && CXX=g++-14 ./run.sh 00_setup/check
```
