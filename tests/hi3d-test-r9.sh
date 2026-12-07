#!/usr/bin/env bash
set -euo pipefail
HI3D_MR_ROOT="$(cd "$(dirname "$0")/.." && pwd -P)"
HI3D_MR_SDK="$HI3D_MR_ROOT/OpenXR_Native_SDK"
HI3D_MR_IMG="$HI3D_MR_SDK/Samples/3rdParty/imgui"
mkdir -p "$HI3D_MR_ROOT/tmp" "$HI3D_MR_ROOT/records"
"${HI3D_PYTHON:-python3}" "$HI3D_MR_ROOT/tools/hi3d-test-mr-properties.py"
clang++ -std=c++17 -O2 "$HI3D_MR_ROOT/tests/hi3d-test-font-r3.cpp" "$HI3D_MR_IMG/imgui.cpp" "$HI3D_MR_IMG/imgui_draw.cpp" "$HI3D_MR_IMG/imgui_widgets.cpp" "$HI3D_MR_IMG/imgui_tables.cpp" -I "$HI3D_MR_IMG" -I "$HI3D_MR_SDK/Samples/3rdParty/stb" -o "$HI3D_MR_ROOT/tmp/hi3d-r9-font-test"
"$HI3D_MR_ROOT/tmp/hi3d-r9-font-test" "$HI3D_MR_SDK/Samples/samples/basicdemo/assets/hi3d-NotoSansCJKsc-Regular.otf" "$HI3D_MR_ROOT/records/hi3d-r9-cjk-atlas-check.png"
printf 'MR query and CJK checks passed; no headset or camera is simulated.\n'
