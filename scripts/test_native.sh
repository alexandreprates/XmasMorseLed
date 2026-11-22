#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
build_dir=$(mktemp -d)
trap 'rm -rf "$build_dir"' EXIT
sources=(src/MorseTable.cpp src/Settings.cpp src/MorseTransmitter.cpp src/CaptiveDns.cpp src/ConfigurationMode.cpp)
for optional in src/Configuration.cpp src/ConfigApi.cpp; do
  if [[ -f "$optional" ]]; then sources+=("$optional"); fi
done
for test_file in tests/native/test_*.cpp; do
  test_name=$(basename "$test_file" .cpp)
  extra=()
  variants=(default)
  case "$test_name" in
    test_http_transport) extra=(-Itests/fakes src/ConfigurationServer.cpp) ;;
    test_runtime) extra=(-Itests/fakes src/MorseRuntime.cpp); variants=(c6 s3) ;;
    test_preferences_storage) extra=(-Itests/fakes) ;;
  esac
  for variant in "${variants[@]}"; do
    flags=()
    case "$variant" in
      c6) flags=(-DMORSE_OUTPUT_PIN=0) ;;
      s3) flags=(-DMORSE_OUTPUT_PIN=13 -DMORSE_MIRROR_BUILTIN_LED=1) ;;
    esac
    "${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -pedantic -g \
      -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie \
      -Iinclude "${extra[@]}" "${flags[@]}" "${sources[@]}" "$test_file" -o "$build_dir/${test_name}_${variant}"
    "$build_dir/${test_name}_${variant}"
  done
done
