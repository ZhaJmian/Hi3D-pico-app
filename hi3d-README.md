# 一灯归航 · R50 定版源码

这是已交付 R50 安装包对应的项目源码快照。应用基于 **原生 Android（NativeActivity）+ C++17 + OpenXR**，不是 Unity 或 WebXR 项目。

| 标识 | 值 |
| --- | --- |
| 应用包名 | `com.hi3d.pico.fantasyocean.nativev069` |
| 版本名 / 版本代码 | `0.6.9-native.50-recovery` / `6950` |
| 架构 | `arm64-v8a` |
| 原生入口 | `OpenXR_Native_SDK/Samples/samples/basicdemo/cpp/hi3d-DigitalPhysical.cpp` |
| Android Studio 打开目录 | `OpenXR_Native_SDK/Samples` |

## 构建 APK

准备 JDK 17 或兼容的 JDK（本包在 JDK 21 上复验）、Android SDK Platform 32、Build Tools 34.0.0、NDK 26.1.10909125 和 CMake 3.22.1。工程自带 Gradle 8.6 Wrapper，AGP 固定为 8.4.0。首次构建需安装 SDK 组件，Gradle 可联网下载尚未缓存的依赖。

macOS / Linux 可从本说明所在目录执行：

```sh
sdkmanager "platforms;android-32" "build-tools;34.0.0" "ndk;26.1.10909125" "cmake;3.22.1"
# 如 SDK 安装在非默认位置，先设置 ANDROID_HOME 为 SDK 的绝对路径。
bash hi3d-build.sh
```

生成的本地调试安装包位于 `artifacts/hi3d-fantasy-ocean-v069-native-r50-local.apk`。依赖已缓存时可用 `bash hi3d-build.sh --offline`。Windows 可在 Android Studio 打开上述目录后构建 `basicdemo`，或在该目录运行 `gradlew.bat :basicdemo:assembleDebug`。

**签名与升级：** ZIP 不含签名私钥。首次本地构建默认使用本机调试签名。如果设备上的旧包签名不同，本地构建的 APK 不能直接覆盖。拥有原调试签名且确需升级时，可在本机用 `HI3D_DEBUG_KEYSTORE` 指向原调试密钥的绝对路径，或用已交付的原签名 R50 安装包。用于其他签名配置时，请在本机配置相应密钥与口令。源码定版不等同于已完成应用商店签名或发布。

## 从哪里修改

- 应用入口和玩法在 `OpenXR_Native_SDK/Samples/samples/basicdemo/cpp/`。`hi3d-SceneNavigation.h`、`hi3d-LoadPlan.h` 管理航线和加载；`hi3d-TrackedInput.h`、`hi3d-PanelIntent.h` 管理手柄、注视与输入恢复；`hi3d-Marine.h`、`hi3d-GraspFrame.h`、`hi3d-Contact.h` 管理动物、抓取和避让；`hi3d-VoiceGuide.h`、`hi3d-AudioMixer.h` 管理语音及混音。
- Android 清单和 Gradle 模块在 `samples/basicdemo/project/android/`，Java 音频桥在 `samples/basicdemo/java/`，图标在 `samples/basicdemo/res/`（均相对于 `OpenXR_Native_SDK/Samples/`）。
- 运行资源位于 `samples/basicdemo/assets/` 与 `framework/asset/`，共 116 项，含 13 个 GLB、93 个 WAV、字体和其他资源。小镇、水世界、天宫及角色的交付资产保持 R50 版本。GLB 是应用实际使用的模型（包括已有绑定和动画）；本包不混入早期 Blender 或网页工程。
- OpenXR 头文件、PICO loader、样例框架以及 CMake 引用的第三方库随工程保留；版权声明及许可文件沿用原件。`tools/` 是可选的素材处理和诊断工具，不是构建 APK 的前置步骤。

## 回归验收

装有 Python 3 和支持 C++17 的 `clang++` 后，从源码根目录运行：

```sh
python3 tests/hi3d-run-r50-tests.py
```

默认运行 10 组定版回归，也可在命令末尾指定单项，如 `r50-recovery`。历史测试源码一并保留，定版验收以此入口为准。`docs/hi3d-r50-recovery-audit.md` 记录该版本的行为变更和真机待验项；本地构建和模拟回归不代替 PICO 上的透视、手眼追踪和性能验收。
