<div align="center">
  <img src="docs/mark.svg" width="76" alt="Auto Chaperone">
  <h1>Space Calibrator · Auto Chaperone</h1>
  <p>让 SteamVR 导护边界和 Lighthouse 设备一起对齐。</p>
  <p><b>简体中文</b> · <a href="README.en.md">English</a>　/　<a href="https://github.com/GeniusX1aoHai/OpenVR-SpaceCalibrator-AutoChaperone/releases">下载 Windows x64 安装包</a>　/　<a href="https://github.com/GeniusX1aoHai/OpenVR-SpaceCalibrator-AutoChaperone/issues">反馈问题</a></p>
</div>

**本项目强烈依赖AI辅助开发，不保证代码可读性与安全性**

**1.5.1-ac.3 · 社区测试版**　基于 [Hyblocker v1.5.1](https://github.com/hyblocker/OpenVR-SpaceCalibrator/releases/tag/v1.5.1)，移植 [F-19-F](https://github.com/F-19-F/OpenVR-SpaceCalibrator/tree/1.5.2-chaperone) 的房间对齐思路。独立安装，不是 Steam 官方更新，也不需要先装其他 Space Calibrator。

使用 SLAM 头显配合 Lighthouse 手柄和追踪器时，头显重新定位后，设备可能已经校准，SteamVR 的导护墙却还在旧位置。本版把你核对过的房间保存在目标追踪空间中；下次校准时，按新的追踪变换恢复房间原点、方向和边界。**不读取或改写头显原生 Guardian，也不自动绘制新边界。**

> [!WARNING]
> 本软件会修改正在使用的 SteamVR 站立原点、导护墙和活动区。保持头显原生安全边界开启。校准及等待期间请留在安全位置，核对现实墙壁和地板后再移动。移动基站或换房间后先关闭自动对齐，再重新设置、核对和保存房间。不要把本软件当作唯一的安全措施。

## 安装和第一次使用

1. 在 [Releases](https://github.com/GeniusX1aoHai/OpenVR-SpaceCalibrator-AutoChaperone/releases) 展开 **Assets**，下载 `SpaceCalibrator-AutoChaperone-1.5.1-ac.3-Setup.exe`。`Source code` 是源码，不是安装器。安装包未签名，请核对来源与 SHA-256。
2. 保存旧版安装包、校准配置和 SteamVR 房间备份。关闭 SteamVR 和校准器，手动卸载其他 Space Calibrator 版本。不要让两套驱动同时运行。本版不会导入其他分支的房间配置。
3. 使用已运行过 SteamVR 的 Windows 账号安装。安装过程可能唤起 SteamVR；如状态窗口超时，请正常退出，再按平常的串流流程启动。检查只启用一套空间校准驱动。
4. **单次校准**：选择参考和目标设备，按原版步骤一起移动它们。**持续校准**：选头显作为参考设备，选刚性固定在头显上的 Tracker 作为目标。先完成一次有效校准。
5. 确认 SteamVR 已有正确的房间边界。若没有导护墙，先完成 SteamVR 房间设置。打开 **校准** 或 **持续校准 → 状态**，点击 **保存房间**。如有需要，再开启 **自动对齐**。

| 位置 | 操作 |
| --- | --- |
| 校准 / 持续校准 → 状态 | 保存房间、立即应用、恢复备份、自动对齐。不开自动也能手动应用。 |
| 设置 → 通用 | 切换简体中文 / English / 跟随系统；稳定等待可设 0–10 秒，默认 2 秒。 |
| 持续校准 → 状态 / 图表 | 查看设备和对齐状态、实时曲线；悬停设备条查看序列号。 |

## 等待、兼容性和恢复

- 等待只延迟持续校准中的房间写入，**不延迟追踪设备**。明显的校准变化会重新计时。设为 0 取消额外等待；单次校准和手动应用不等待。
- 房间对齐要求 1 倍空间缩放。自动对齐启用时，原版的自动粘贴暂停。应用房间可能覆盖 Space Drag 和 Standable 的地板修正；如有需要，请在对齐后再调整。
- **恢复备份**会关闭自动对齐并尝试恢复上一次实际写入前的房间。它不是完整 SteamVR 备份。恢复或验证失败时请停止移动，重新核对房间或运行 SteamVR 房间设置。
- 卸载前先还原想保留的房间，再退出 SteamVR，通过 Windows「已安装的应用」卸载。个人设置默认保留。切回其他版本需自行重新安装。
- 已有个别混合追踪环境的使用反馈，不能保证所有设备组合都适用。报告问题时请遮盖序列号、用户名和房间数据。

## 开发与许可

[构建与算法说明](BUILD.md) · [依赖版本](DEPENDENCIES.md) · [更新记录](CHANGELOG.md)

感谢 [Justin Li / pushrax](https://github.com/pushrax/OpenVR-SpaceCalibrator)、[Hyblocker 和贡献者](https://github.com/hyblocker/OpenVR-SpaceCalibrator)、[F-19-F](https://github.com/F-19-F/OpenVR-SpaceCalibrator) 以及连续校准社区。主体代码使用 [MIT 许可](LICENSE)；第三方库和字体按[各自条款](assets/ac/THIRD-PARTY.txt)及 [OFL](assets/ac/Chinese-LICENSE.txt) 分发。本项目为独立的非官方版本。
