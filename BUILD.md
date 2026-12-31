# 从源码构建 / Build from source

Windows x64 · Visual Studio 2022 Build Tools（Desktop development with C++、MSVC v143、Windows SDK）· CMake 3.24+ · NSIS 3 Unicode。

下载本仓库源码并完整解压到较短的路径，例如 `C:\VR\SpaceCal`。无需下载子模块，也不需要 Python。双击 `build-ac.cmd`，或在仓库根目录的命令提示符中运行：

```bat
build-ac.cmd
```

程序和驱动位于 `build-ac`，安装包位于 `dist-ac`。构建不会安装软件，不会启动 SteamVR。可选的字体检查需要 Python 和 fonttools。若有路径问题，请先试英文目录。

On Windows x64, install Visual Studio 2022 Build Tools with C++ desktop tools, MSVC v143 and Windows SDK, CMake 3.24+ and NSIS 3 Unicode. Extract to a short directory and run `build-ac.cmd` in the root. The script builds Release, runs CTest, then creates `dist-ac/SpaceCalibrator-AutoChaperone-1.5.1-ac.3-Setup.exe`. No submodule fetch, Python, headset, installation or SteamVR launch is required for a normal build. Optional glyph check: `python tests/FontCoverage.py` with fonttools.

## 坐标与验证 / Coordinates and verification

```text
savedStandingInTarget = inverse(targetToRawAtSave) × standingToRawAtSave
newStandingToRaw     = currentTargetToRaw × savedStandingInTarget
```

导护墙保留在站立空间，不反复变换顶点。连续校准首次接受结果后可触发；之后需相对上次应用移动至少 5 cm 或旋转至少 10°。等待期间相对稳定基准变化至少 1 cm 或 0.5° 会重新计时。这些是写入策略，不是安全误差保证。房间配置与其他分支隔离，存放在 `HKCU\Software\SpaceCalibrator-AutoChaperone`。

Walls stay in standing space. Continuous updates are eligible on the first accepted fit, then at 5 cm or 10° from the last applied transform. Drift of 1 cm or 0.5° from the timer anchor restarts the quiet period. These are write policies, not safety tolerances. This edition uses a separate Windows profile. CTest covers coordinates, timers, data validation and simulated write/rollback failures. A hardware test is still required for tracking, overlays, real room alignment, startup and removal.

[Third-party dependencies](DEPENDENCIES.md) · [Tests](tests/RoomTests.cpp)
