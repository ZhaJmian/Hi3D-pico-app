#!/usr/bin/env bash
set -euo pipefail
HI3D_R11_ROOT="$(cd "$(dirname "$0")/.." && pwd -P)"
HI3D_R11_SDK="$HI3D_R11_ROOT/OpenXR_Native_SDK"
HI3D_R11_IMG="$HI3D_R11_SDK/Samples/3rdParty/imgui"
mkdir -p "$HI3D_R11_ROOT/tmp" "$HI3D_R11_ROOT/records"
clang++ -std=c++17 -O2 "$HI3D_R11_ROOT/tests/hi3d-test-mr-default-r11.cpp" -I "$HI3D_R11_SDK/OpenXR" -o "$HI3D_R11_ROOT/tmp/hi3d-mr-default-r11-test"
"$HI3D_R11_ROOT/tmp/hi3d-mr-default-r11-test"
"${HI3D_PYTHON:-python3}" "$HI3D_R11_ROOT/tools/hi3d-test-app-exit-r11.py"
clang++ -std=c++17 -O2 -Wno-nontrivial-memcall "$HI3D_R11_ROOT/tests/hi3d-test-exits-r11.cpp" "$HI3D_R11_IMG/imgui.cpp" "$HI3D_R11_IMG/imgui_draw.cpp" "$HI3D_R11_IMG/imgui_widgets.cpp" "$HI3D_R11_IMG/imgui_tables.cpp" -I "$HI3D_R11_IMG" -I "$HI3D_R11_SDK/OpenXR" -I "$HI3D_R11_SDK/Samples/3rdParty/khronos/openxr/OpenXR-CTS/src/common" -o "$HI3D_R11_ROOT/tmp/hi3d-r11-exits-test"
"$HI3D_R11_ROOT/tmp/hi3d-r11-exits-test"
clang++ -std=c++17 -O2 -Wno-nontrivial-memcall "$HI3D_R11_ROOT/tests/hi3d-test-font-r3.cpp" "$HI3D_R11_IMG/imgui.cpp" "$HI3D_R11_IMG/imgui_draw.cpp" "$HI3D_R11_IMG/imgui_widgets.cpp" "$HI3D_R11_IMG/imgui_tables.cpp" -I "$HI3D_R11_IMG" -I "$HI3D_R11_SDK/Samples/3rdParty/stb" -o "$HI3D_R11_ROOT/tmp/hi3d-r11-font-test"
"$HI3D_R11_ROOT/tmp/hi3d-r11-font-test" "$HI3D_R11_SDK/Samples/samples/basicdemo/assets/hi3d-NotoSansCJKsc-Regular.otf" "$HI3D_R11_ROOT/records/hi3d-r11-cjk-atlas-check.png"
printf 'Default MR and application-exit checks passed; no headset camera/input is simulated.\n'
