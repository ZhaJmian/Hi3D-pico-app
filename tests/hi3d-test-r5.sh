#!/usr/bin/env bash
set -euo pipefail
HI3D_REPAIR_ROOT="$(cd "$(dirname "$0")/.." && pwd -P)"
HI3D_REPAIR_SDK="$HI3D_REPAIR_ROOT/OpenXR_Native_SDK"
mkdir -p "$HI3D_REPAIR_ROOT/tmp" "$HI3D_REPAIR_ROOT/records"
clang++ -std=c++17 -O2 "$HI3D_REPAIR_ROOT/tests/hi3d-test-repair-r5.cpp" -I "$HI3D_REPAIR_SDK/OpenXR" -o "$HI3D_REPAIR_ROOT/tmp/hi3d-r5-input-test"
"$HI3D_REPAIR_ROOT/tmp/hi3d-r5-input-test"
clang++ -std=c++17 -O2 "$HI3D_REPAIR_ROOT/tests/hi3d-test-placement-r5.cpp" -I "$HI3D_REPAIR_SDK/OpenXR" -I "$HI3D_REPAIR_SDK/Samples/3rdParty/khronos/openxr/OpenXR-CTS/src/common" -o "$HI3D_REPAIR_ROOT/tmp/hi3d-r5-placement-test"
"$HI3D_REPAIR_ROOT/tmp/hi3d-r5-placement-test" "$HI3D_REPAIR_SDK/Samples/samples/basicdemo/assets/ocean/hi3d-marine-v069.bin" "$HI3D_REPAIR_ROOT/records/hi3d-placement-results.json"
