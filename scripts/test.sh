#!/usr/bin/env bash
# Build and run all four test executables outside the source tree.
set -euo pipefail

root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
build=$(mktemp -d)
trap 'rm -rf -- "$build"' EXIT
cd "$build"
export LC_ALL=C.UTF-8

flags=(-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror)
cflags=()
if [[ ${SANITIZE:-0} == 1 ]]; then
    flags+=(-g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=all)
    export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1}"
fi
if [[ ${SHORT_WCHAR:-0} == 1 ]]; then
    # Simulate the library's UTF-16 wchar_t path in C. Do not mix this flag
    # with the system C++ std::wstring ABI on Linux.
    cflags+=(-fshort-wchar)
fi

for name in test_C test_json_C; do
    echo "=== $name (${CSTD:-c99}) ==="
    "${CC:-gcc}" "-std=${CSTD:-c99}" "${flags[@]}" "${cflags[@]}" "$root/$name.c" "$root/dpcalls_C.c" -o "$name"
    "./$name"
done

if [[ ${SHORT_WCHAR:-0} != 1 ]]; then
    for name in test test_json; do
        echo "=== $name (${CPPSTD:-c++11}) ==="
        "${CXX:-g++}" "-std=${CPPSTD:-c++11}" "${flags[@]}" "$root/$name.cpp" -o "$name"
        "./$name"
    done
fi
