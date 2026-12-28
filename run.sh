#!/usr/bin/env bash
# Build and run one program: ./run.sh <section>/<name> [debug|release|tsan|asan]
set -euo pipefail
cd "$(dirname "$0")"

if [[ $# -lt 1 ]]; then
  echo "usage: ./run.sh <section>/<name> [debug|release|tsan|asan]" >&2
  exit 1
fi

program=${1#src/}
program=${program%.cpp}
preset=${2:-debug}

if [[ ! -f "src/$program.cpp" ]]; then
  echo "no such file: src/$program.cpp" >&2
  exit 1
fi

# Build only this program, so unfinished code elsewhere doesn't get in the way.
cmake --preset "$preset" >/dev/null
cmake --build --preset "$preset" --target "$program"
exec "./build/$preset/$program"
