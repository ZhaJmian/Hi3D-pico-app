#!/usr/bin/env bash
set -euo pipefail
HI3D_R10_ROOT="$(cd "$(dirname "$0")/.." && pwd -P)"
HI3D_R10_SDK="$HI3D_R10_ROOT/OpenXR_Native_SDK"
HI3D_R10_IMG="$HI3D_R10_SDK/Samples/3rdParty/imgui"
mkdir -p "$HI3D_R10_ROOT/tmp" "$HI3D_R10_ROOT/records"
clang++ -std=c++17 -O2 "$HI3D_R10_ROOT/tests/hi3d-test-direct-mr-r10.cpp" "$HI3D_R10_IMG/imgui.cpp" "$HI3D_R10_IMG/imgui_draw.cpp" "$HI3D_R10_IMG/imgui_widgets.cpp" "$HI3D_R10_IMG/imgui_tables.cpp" -I "$HI3D_R10_IMG" -I "$HI3D_R10_SDK/OpenXR" -I "$HI3D_R10_SDK/Samples/3rdParty/khronos/openxr/OpenXR-CTS/src/common" -o "$HI3D_R10_ROOT/tmp/hi3d-r10-direct-mr-test"
"$HI3D_R10_ROOT/tmp/hi3d-r10-direct-mr-test"
clang++ -std=c++17 -O2 "$HI3D_R10_ROOT/tests/hi3d-test-font-r3.cpp" "$HI3D_R10_IMG/imgui.cpp" "$HI3D_R10_IMG/imgui_draw.cpp" "$HI3D_R10_IMG/imgui_widgets.cpp" "$HI3D_R10_IMG/imgui_tables.cpp" -I "$HI3D_R10_IMG" -I "$HI3D_R10_SDK/Samples/3rdParty/stb" -o "$HI3D_R10_ROOT/tmp/hi3d-r10-font-test"
"$HI3D_R10_ROOT/tmp/hi3d-r10-font-test" "$HI3D_R10_SDK/Samples/samples/basicdemo/assets/hi3d-NotoSansCJKsc-Regular.otf" "$HI3D_R10_ROOT/records/hi3d-r10-cjk-atlas-check.png"
printf 'Direct MR state, exit interaction, layout and CJK checks passed; headset image/input not simulated.\n'
