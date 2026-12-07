#!/usr/bin/env bash
set -euo pipefail
HI3D_R6_ROOT="$(cd "$(dirname "$0")/.." && pwd -P)"
HI3D_R6_SDK="$HI3D_R6_ROOT/OpenXR_Native_SDK"
HI3D_R6_IMG="$HI3D_R6_SDK/Samples/3rdParty/imgui"
mkdir -p "$HI3D_R6_ROOT/tmp" "$HI3D_R6_ROOT/records"
clang++ -std=c++17 -O2 "$HI3D_R6_ROOT/tests/hi3d-test-entrances-r6.cpp" "$HI3D_R6_IMG/imgui.cpp" "$HI3D_R6_IMG/imgui_draw.cpp" "$HI3D_R6_IMG/imgui_widgets.cpp" "$HI3D_R6_IMG/imgui_tables.cpp" -I "$HI3D_R6_IMG" -I "$HI3D_R6_SDK/OpenXR" -I "$HI3D_R6_SDK/Samples/3rdParty/khronos/openxr/OpenXR-CTS/src/common" -o "$HI3D_R6_ROOT/tmp/hi3d-r6-entrances-test"
"$HI3D_R6_ROOT/tmp/hi3d-r6-entrances-test"
bash "$HI3D_R6_ROOT/tests/hi3d-test-r5.sh"
