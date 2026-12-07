#!/usr/bin/env bash
set -euo pipefail
HI3D_R12_ROOT="$(cd "$(dirname "$0")/.." && pwd -P)"
HI3D_R12_SDK="$HI3D_R12_ROOT/OpenXR_Native_SDK"
mkdir -p "$HI3D_R12_ROOT/tmp" "$HI3D_R12_ROOT/records"
clang++ -std=c++17 -O2 -Wno-nontrivial-memcall "$HI3D_R12_ROOT/tests/hi3d-test-marine-r12.cpp" -I "$HI3D_R12_SDK/OpenXR" -I "$HI3D_R12_SDK/Samples/3rdParty/tinygltf" -I "$HI3D_R12_SDK/Samples/3rdParty/khronos/openxr/OpenXR-CTS/src/common" -o "$HI3D_R12_ROOT/tmp/hi3d-r12-marine-test"
"$HI3D_R12_ROOT/tmp/hi3d-r12-marine-test" "$HI3D_R12_SDK/Samples/samples/basicdemo/assets/ocean"
clang++ -std=c++17 -O2 "$HI3D_R12_ROOT/tests/hi3d-test-mr-default-r11.cpp" -I "$HI3D_R12_SDK/OpenXR" -o "$HI3D_R12_ROOT/tmp/hi3d-r12-mr-test"
"$HI3D_R12_ROOT/tmp/hi3d-r12-mr-test"
"${HI3D_PYTHON:-python3}" "$HI3D_R12_ROOT/tools/hi3d-test-app-exit-r11.py"

clang++ -std=c++17 -O2 "$HI3D_R12_ROOT/tests/hi3d-test-lighthouse-r12.cpp" -I "$HI3D_R12_SDK/OpenXR" -I "$HI3D_R12_SDK/Samples/3rdParty/khronos/openxr/OpenXR-CTS/src/common" -o "$HI3D_R12_ROOT/tmp/hi3d-r12-lighthouse-test"
"$HI3D_R12_ROOT/tmp/hi3d-r12-lighthouse-test"
