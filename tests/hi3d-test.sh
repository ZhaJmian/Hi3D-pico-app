#!/usr/bin/env bash
set -euo pipefail
HI3D_TEST_ROOT="$(cd "$(dirname "$0")/.." && pwd -P)"
mkdir -p "$HI3D_TEST_ROOT/tmp"
clang++ -std=c++17 -O2 "$HI3D_TEST_ROOT/tests/hi3d-test-return-r2.cpp" -I "$HI3D_TEST_ROOT/OpenXR_Native_SDK/OpenXR" -I "$HI3D_TEST_ROOT/OpenXR_Native_SDK/Samples/3rdParty/tinygltf" -I "$HI3D_TEST_ROOT/OpenXR_Native_SDK/Samples/3rdParty/khronos/openxr/OpenXR-CTS/src/common" -o "$HI3D_TEST_ROOT/tmp/hi3d-return-r2-check"
"$HI3D_TEST_ROOT/tmp/hi3d-return-r2-check" "$HI3D_TEST_ROOT/OpenXR_Native_SDK/Samples/samples/basicdemo/assets/ocean"
