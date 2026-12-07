#!/usr/bin/env bash
set -euo pipefail
HI3D_R8_ROOT="$(cd "$(dirname "$0")/.." && pwd -P)"
HI3D_R8_SDK="$HI3D_R8_ROOT/OpenXR_Native_SDK"
mkdir -p "$HI3D_R8_ROOT/tmp" "$HI3D_R8_ROOT/records"
bash "$HI3D_R8_ROOT/tests/hi3d-test-r7.sh"
clang++ -std=c++17 -O2 "$HI3D_R8_ROOT/tests/hi3d-test-media-r8.cpp" -o "$HI3D_R8_ROOT/tmp/hi3d-media-test"
"$HI3D_R8_ROOT/tmp/hi3d-media-test" "$HI3D_R8_SDK/Samples/samples/basicdemo/assets" "$HI3D_R8_ROOT/records/hi3d-audio-preview.wav"
clang++ -std=c++17 -O2 "$HI3D_R8_ROOT/tests/hi3d-test-mr-performance-r8.cpp" -I "$HI3D_R8_SDK/OpenXR" -I "$HI3D_R8_SDK/Samples/3rdParty/khronos/openxr/OpenXR-CTS/src/common" -o "$HI3D_R8_ROOT/tmp/hi3d-mr-performance-test"
"$HI3D_R8_ROOT/tmp/hi3d-mr-performance-test" "$HI3D_R8_ROOT/records/hi3d-cpu-benchmark.jsonl"
"${HI3D_PYTHON:-python3}" "$HI3D_R8_ROOT/tools/hi3d-test-loader.py"
