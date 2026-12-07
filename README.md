# Hi3D-pico-app

R50 源码说明见 [hi3d-README.md](hi3d-README.md)。

构建环境需要 JDK 17、Android SDK Platform 32、Build Tools 34.0.0、NDK 26.1.10909125 和 CMake 3.22.1。

Jenkins 在检出源码后执行 `git lfs pull`，下载场景模型，然后在仓库根目录构建：

```sh
./gradlew --no-daemon --console=plain assembleRelease
```
