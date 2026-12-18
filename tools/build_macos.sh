#!/bin/bash
# Native macOS build with Apple Clang and SFML 3; no CMake or generated libraries.
set -euo pipefail
project_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
run_tests=false
if [[ "${1:-}" == "--test" ]]; then
    run_tests=true
elif [[ $# -gt 0 ]]; then
    echo "Usage: $0 [--test]" >&2
    exit 2
fi
if [[ "$(uname -s)" != Darwin ]]; then
    echo "This script builds macOS. On Windows, open GAME_CT.sln." >&2
    exit 1
fi
sfml_prefix="${SFML_PREFIX:-}"
if [[ -z "$sfml_prefix" ]]; then
    for candidate in /opt/homebrew/opt/sfml /usr/local/opt/sfml; do
        if [[ -f "$candidate/include/SFML/Graphics.hpp" ]]; then
            sfml_prefix="$candidate"
            break
        fi
    done
fi
if [[ ! -f "$sfml_prefix/include/SFML/Graphics.hpp" ]]; then
    echo "SFML SDK not found. Install SFML 3 or set SFML_PREFIX to its SDK directory." >&2
    exit 1
fi
compiler="$(xcrun --sdk macosx --find clang++)"
macos_sdk="$(xcrun --sdk macosx --show-sdk-path)"
output_dir="$project_root/build/sfml"
mkdir -p "$output_dir"
build_temp="$(mktemp -d "$output_dir/.macos-build.XXXXXX")"
trap 'rm -rf "$build_temp"' EXIT
core_sources=()
ui_sources=()
while IFS= read -r -d '' file; do core_sources+=("$file"); done < <(find "$project_root/src/core" "$project_root/src/ai" "$project_root/src/storage" -name '*.cpp' -type f -print0)
while IFS= read -r -d '' file; do ui_sources+=("$file"); done < <(find "$project_root/src/ui" -type f \( -name '*.cpp' -o -name '*.mm' \) -print0)
flags=(-isysroot "$macos_sdk" -std=c++17 -O2 -Wall -Wextra -Wpedantic -pthread -I "$project_root/src")
sfml_flags=(-I "$sfml_prefix/include" -L "$sfml_prefix/lib" "-Wl,-rpath,$sfml_prefix/lib" -lsfml-graphics -lsfml-window -lsfml-audio -lsfml-system -framework AppKit)
echo "Building macOS game with Apple Clang and SFML..."
"$compiler" "${flags[@]}" "${core_sources[@]}" "${ui_sources[@]}" "$project_root/src/app/main.cpp" "${sfml_flags[@]}" -o "$build_temp/cotuong"
cp -R "$project_root/assets" "$build_temp/assets"
if [[ "$run_tests" == true ]]; then
    echo "Building and running existing tests..."
    "$compiler" "${flags[@]}" "${core_sources[@]}" "$project_root/tests/CoreTests.cpp" -o "$build_temp/CoreTests"
    "$build_temp/CoreTests"
    "$compiler" "${flags[@]}" "${core_sources[@]}" "${ui_sources[@]}" "$project_root/tests/UITests.cpp" "${sfml_flags[@]}" -o "$build_temp/UITests"
    "$build_temp/UITests" "$build_temp/assets"
fi
mkdir -p "$output_dir/assets"
cp -R "$build_temp/assets/." "$output_dir/assets/"
mv -f "$build_temp/cotuong" "$output_dir/cotuong"
echo "Build complete: $output_dir/cotuong"
