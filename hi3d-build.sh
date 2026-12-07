#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname "$0")" && pwd -P)"
sdk="${ANDROID_HOME:-${ANDROID_SDK_ROOT:-}}"
if [[ -z "$sdk" ]]; then
  case "$(uname -s)" in
    Darwin) sdk="$HOME/Library/Android/sdk" ;;
    Linux) sdk="$HOME/Android/Sdk" ;;
  esac
fi
if [[ -z "$sdk" || ! -d "$sdk" ]]; then
  printf 'Set ANDROID_HOME to the installed Android SDK.\n' >&2
  exit 1
fi
export ANDROID_HOME="$(cd "$sdk" && pwd -P)"
export ANDROID_SDK_ROOT="$ANDROID_HOME"
export ANDROID_USER_HOME="${ANDROID_USER_HOME:-$root/.android}"
if [[ -n "${HI3D_DEBUG_KEYSTORE:-}" && ( "$HI3D_DEBUG_KEYSTORE" != /* || ! -f "$HI3D_DEBUG_KEYSTORE" ) ]]; then
  printf 'HI3D_DEBUG_KEYSTORE must be an absolute path to an existing debug keystore.\n' >&2
  exit 1
fi
mkdir -p "$ANDROID_USER_HOME" "$root/artifacts"
cd "$root/OpenXR_Native_SDK/Samples"
bash ./gradlew --no-daemon --console=plain :basicdemo:assembleDebug "$@"
apk="samples/basicdemo/project/android/build/outputs/apk/debug/basicdemo-debug.apk"
"$ANDROID_HOME/build-tools/34.0.0/apksigner" verify "$apk"
target="$root/artifacts/hi3d-fantasy-ocean-v069-native-r50-local.apk"
cp "$apk" "$target"
printf '\nAPK: %s\n' "$target"
