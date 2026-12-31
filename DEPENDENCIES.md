# 第三方来源 / Dependency record

基线 / Base: [hyblocker v1.5.1, 80e9e37](https://github.com/hyblocker/OpenVR-SpaceCalibrator/tree/80e9e378e751921e6ba73b789af31af3a4dda5c4) · [原始项目 / Original](https://github.com/pushrax/OpenVR-SpaceCalibrator) · [F-19-F Auto Chaperone](https://github.com/F-19-F/OpenVR-SpaceCalibrator/commit/ae9205d84c5b8d2863aac250cc44834579a48caf).

本仓库将 Windows 构建所需文件直接放入 `lib`，不是子模块。下列链接指向对应版本的完整代码。本项目仅使用 OpenVR 的 x64 动态库、导入库及必要头文件，不附带示例二进制。

This is a self-contained Windows build snapshot, not a full mirror of the upstream SDKs. Build inputs are vendored; demos, tests and platform files not needed by this build may be omitted. No submodule checkout required.

| Dependency | Pinned source |
|---|---|
| glfw | [`7b6aead9fb`](https://github.com/glfw/glfw/tree/7b6aead9fb88b3623e3b3725ebb42670cbe4c579) |
| imgui | [`82d0584e7b`](https://github.com/ocornut/imgui/tree/82d0584e7bbefdd5de1d181f8bcf6eb6d656d525) |
| implot | [`419a8a0f5f`](https://github.com/epezent/implot/tree/419a8a0f5fcb77e1e7c19ab540441686bfe21bca) |
| minhook | [`e33ec5abc0`](https://github.com/bdunderscore/minhook/tree/e33ec5abc079160ce69f7b964a3ff3253c618d9b) |
| openvr | [`4c85abcb7f`](https://github.com/ValveSoftware/openvr/tree/4c85abcb7f7f1f02adaf3812018c99fc593bc341) |

Eigen (MPL 2.0 portions), gl3w, picojson, stb_image and the embedded Droid Sans fallback are from the base distribution. Eigen sources are in [lib/Eigen](lib/Eigen). OpenVR binary and import library are unmodified SDK files. The app uses Windows system fonts where present, not redistributed Windows font files. [Chinese.ttf](assets/ac/Chinese.ttf) is an OFL subset of [Noto Sans SC](https://github.com/google/fonts/tree/main/ofl/notosanssc) renamed Room UI SC. The optional [glyph checker](tests/FontCoverage.py) records the input file digest.

[Project and bundled licenses](LICENSE) · [Third-party notices](assets/ac/THIRD-PARTY.txt) · [Font terms](assets/ac/Chinese-LICENSE.txt).
