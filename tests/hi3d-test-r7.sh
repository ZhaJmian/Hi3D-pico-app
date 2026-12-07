#!/usr/bin/env bash
set -euo pipefail
HI3D_R7_ROOT="$(cd "$(dirname "$0")/.." && pwd -P)"
HI3D_R7_SDK="$HI3D_R7_ROOT/OpenXR_Native_SDK"
HI3D_R7_IMG="$HI3D_R7_SDK/Samples/3rdParty/imgui"
HI3D_R7_LINEAR="$HI3D_R7_SDK/Samples/3rdParty/khronos/openxr/OpenXR-CTS/src/common"
mkdir -p "$HI3D_R7_ROOT/tmp" "$HI3D_R7_ROOT/records"
# These are CPU/state/font checks. They do not emulate a headset or camera.
bash "$HI3D_R7_ROOT/tests/hi3d-test-r6.sh"
clang++ -std=c++17 -O2 "$HI3D_R7_ROOT/tests/hi3d-test-mr-stability-r7.cpp" -I "$HI3D_R7_SDK/OpenXR" -I "$HI3D_R7_LINEAR" -o "$HI3D_R7_ROOT/tmp/hi3d-r7-stability-test"
"$HI3D_R7_ROOT/tmp/hi3d-r7-stability-test"
clang++ -std=c++17 -O2 "$HI3D_R7_ROOT/tests/hi3d-test-return-r7.cpp" -I "$HI3D_R7_SDK/OpenXR" -I "$HI3D_R7_SDK/Samples/3rdParty/tinygltf" -I "$HI3D_R7_LINEAR" -o "$HI3D_R7_ROOT/tmp/hi3d-r7-return-test"
"$HI3D_R7_ROOT/tmp/hi3d-r7-return-test" "$HI3D_R7_SDK/Samples/samples/basicdemo/assets/ocean"
clang++ -std=c++17 -O2 "$HI3D_R7_ROOT/tests/hi3d-test-font-r3.cpp" "$HI3D_R7_IMG/imgui.cpp" "$HI3D_R7_IMG/imgui_draw.cpp" "$HI3D_R7_IMG/imgui_widgets.cpp" "$HI3D_R7_IMG/imgui_tables.cpp" -I "$HI3D_R7_IMG" -I "$HI3D_R7_SDK/Samples/3rdParty/stb" -o "$HI3D_R7_ROOT/tmp/hi3d-r7-font-test"
"$HI3D_R7_ROOT/tmp/hi3d-r7-font-test" "$HI3D_R7_SDK/Samples/samples/basicdemo/assets/hi3d-NotoSansCJKsc-Regular.otf" "$HI3D_R7_ROOT/records/hi3d-r7-cjk-atlas-check.png"
printf 'CPU/state/font checks passed. PICO passthrough, stereo comfort and frame rate require a headset.\n'
