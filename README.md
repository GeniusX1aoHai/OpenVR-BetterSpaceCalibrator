<div align="center">
  <img src="docs/mark.svg" width="84" alt="Better Space Calibrator">
  <h1>OpenVR-BetterSpaceCalibrator</h1>
</div>

**简体中文** · [English](README.en.md)　｜　[下载安装包](https://github.com/GeniusX1aoHai/OpenVR-BetterSpaceCalibrator/releases) · [反馈问题](https://github.com/GeniusX1aoHai/OpenVR-BetterSpaceCalibrator/issues)

**Better Space Calibrator** 让使用 SLAM 定位的头显和使用 Lighthouse 定位的手柄、追踪器在同一个 SteamVR 空间里工作。让 SteamVR 的导护边界（Chaperone）跟随校准结果，对齐现实位置。

> [!WARNING]
> **本项目高度依赖 AI 辅助开发，不保证代码的可读性、安全性或在所有设备上的可靠性。** 本软件会修改 SteamVR 正在使用的导护边界、站立原点和活动区。请保留头显原生安全边界，先在空旷位置核对墙面和地板，再开始移动。不要把它当作唯一的安全措施。

基于 [Hyblocker 的 Space Calibrator v1.5.1](https://github.com/hyblocker/OpenVR-SpaceCalibrator/releases/tag/v1.5.1) 开发的非官方分支，移植并改进了 [F-19-F 的 Chaperone 对齐方案](https://github.com/F-19-F/OpenVR-SpaceCalibrator/tree/1.5.2-chaperone)。面向 Windows x64。自 `1.5.1-ac.4` 起更名为 **Better Space Calibrator**。旧版安装目录和配置标识保持不变。

## 解决的问题

例如，你使用 PICO 头显、Index 手柄和 Vive Tracker。头显重新定位后，手柄和追踪器可以通过校准回到正确的位置，但 SteamVR 的导护墙可能仍有偏移。

点击 **保存房间** 时，程序记录边界形状和活动区尺寸，并算出 SteamVR 房间原点相对于 Lighthouse 追踪空间的位置与朝向。下次校准后，程序可以利用新的对齐结果把房间放回去。前提是基站和现实房间没有改变。**它不会从头显读取 Guardian，也不会替你画出新的边界。**

| 想做什么 | 使用的功能 |
| --- | --- |
| 不在头显上装 Tracker，偶尔手动校准 | **单次校准**：把两个追踪系统的设备固定在一起移动。 |
| 让设备在使用过程中持续纠正漂移 | **持续校准**：在头显上刚性固定一个 Lighthouse Tracker。 |
| 设备持续校准，但房间只在需要时恢复一次 | 关闭 **自动对齐**，在 **状态** 页点 **立即应用**。 |
| 设备对齐稳定后，自动恢复房间 | 开启 **自动对齐**，在 **设置 → 通用** 调整等待时间。 |

优化ui设计，支持简体中文、English 和跟随系统。单次校准和持续校准共用固定分组设置；持续校准的 **状态** 页可以直接操作房间，**图表** 页可以查看位置误差、偏移和抖动。

<img width="1188" height="790" alt="屏幕截图 2026-12-31 141434" src="https://github.com/user-attachments/assets/d01032f7-9af9-47ef-a27b-0dcf0f255f24" />
<img width="1190" height="786" alt="屏幕截图 2026-12-31 141451" src="https://github.com/user-attachments/assets/0fdb8289-e260-43de-9cfc-9b168e44c81b" />
<img width="1188" height="790" alt="屏幕截图 2026-12-31 141434" src="https://github.com/user-attachments/assets/13b981c7-68b7-4a6f-9813-03870acce337" />

## 安装

1. 安装 SteamVR，连接头显并至少成功运行一次。备份现有校准配置、房间设置和旧版安装包。
2. 完全退出 SteamVR 和 Space Calibrator。如果装有 Steam 版或其他分支，先卸载，避免两套驱动同时运行。**本分支可以独立使用，不需要先安装原版。**
3. 打开 [Releases](https://github.com/GeniusX1aoHai/OpenVR-BetterSpaceCalibrator/releases)，在 **Assets** 中下载以 `-Setup.exe` 结尾的 Windows 安装包。安装包未签名，请确认来源。

## 校准设备

### 单次校准

1. 在 **参考空间** 选择头显所属的追踪系统及其原生手柄；在 **目标空间** 选择 Lighthouse 系统及一个 Tracker 或 Index 手柄。设备较多时，用 **识别设备** 核对选择。
2. 将选中的两个设备贴紧并握稳，确保它们之间的距离和角度保持不变，同时不要遮住追踪区域。
3. 点击 **单次校准**，缓慢画较大的“8”字，同时改变高度、俯仰和左右转向。不要只沿直线平移。保持两个设备都能被追踪，直到采样结束。
4. 确认手柄或 Tracker 在身体前方、两侧和不同高度都与现实位置吻合。如果只有一个位置对得上，请重新校准，暂时不要保存房间。

### 持续校准

1. 把一个 Lighthouse Tracker 牢固地安装在头显上。建议初次设置时只打开这一个 Tracker，避免选到身体上的追踪器。
2. **参考设备选头显本身，目标设备选头显上的 Tracker**。点击 **持续校准**。选错时先停止持续校准，再重新选择。
3. 在安全范围内缓慢转头、点头并改变姿势，等待首次有效校准。确认设备对齐后，再打开其余手柄和追踪器。需要时可在 **状态** 页打开 **隐藏追踪器**，隐藏用于校准的头顶 Tracker。
4. 如果移动了头顶 Tracker 的安装位置，请重新校准。持续校准只负责设备，是否自动移动导护边界由单独的 **自动对齐** 开关决定。

## 对齐 SteamVR 导护系统

### 第一次使用：保存正确的房间

1. 我们建议首次使用时重新运行 **SteamVR 房间设置**，确认地板、朝向、活动区和墙面与现实一致。若现有房间已经核对无误，可以沿用。没有导护墙时请先启用 SteamVR 导护并画好边界。
2. 按上文完成一次Lighthouse系统的有效校准。我们推荐首次用单次校准仔细核对；也可以等待持续校准稳定。保存前先撤销临时 Space Drag 等非预期偏移。
3. 在 **校准** 页或 **持续校准 → 状态** 的 **自动导护对齐** 区域点击 **保存房间**。这一步记录基准，不会立即改动实时边界。

### 下次使用：手动应用单次

保持 **自动对齐** 关闭。每次启动后，先完成本次单次校准或等待持续校准首次成功，再点击 **立即应用**。这会用保存的房间更新 SteamVR。

### 可选：自动对齐（Auto Chaperone）

保存房间后可以打开 **自动对齐**。单次校准成功后立即应用；持续校准时，程序会等待校准结果稳定后再更新房间，避免连续几次修正让整个空间反复跳动。

- **设置 → 通用 → 导护稳定等待**：默认 2 秒，可调 0–10 秒。明显变化会重新计时，细微抖动不会持续打断等待。设为 0 仅取消额外等待，不表示每帧写入。
- 等待只影响持续校准中的房间更新，不延迟手柄或 Tracker 的对齐。手动 **立即应用** 不等待。
- 暂时只支持 **1 倍空间缩放**。追踪丢失时会取消待执行的自动更新。更换房间、移动基站或重做房间设置前，请先关闭自动对齐，重新核对并保存新的基准。

### AutoChaperone 对Standable 或 OVR Advanced Settings等软件的兼容性

AutoChaperone<img width="1197" height="797" alt="屏幕截图 2026-12-31 141427" src="https://github.com/user-attachments/assets/5f06386b-12ed-4709-b09f-dd4d9ce723f7" />
再次应用房间可能覆盖 Standable 的地板高度修正，也可能把 OVR Advanced Settings 的 Space Drag 偏移拉回去。**建议保留设备持续校准，关闭房间自动对齐，先手动应用一次房间，再调地板或拖动空间。** 这两种校准不必一起开关。

## 如何恢复

写入前，程序会尝试备份当前导护墙、活动区尺寸和站立原点，写入后会读回核对。**恢复备份** 会关闭自动对齐，并尝试恢复上次实际写入前的房间。它不是完整的 SteamVR 备份，也不是多版本历史。

若边界位置不对、验证失败或无法还原，请停止移动，关闭自动对齐，必要时重做 SteamVR 房间设置。卸载前先恢复要保留的房间，再退出 SteamVR，从 Windows「已安装的应用」卸载。反馈问题时请遮盖设备序列号、用户名和实际房间数据。

## 致谢与许可

感谢 [pushrax](https://github.com/pushrax/OpenVR-SpaceCalibrator)、[Hyblocker 及贡献者](https://github.com/hyblocker/OpenVR-SpaceCalibrator)、[F-19-F](https://github.com/F-19-F/OpenVR-SpaceCalibrator) 和持续校准社区。本分支不代表上游项目或 Valve。

[构建说明](BUILD.md) · [更新记录](CHANGELOG.md) · [第三方来源](DEPENDENCIES.md) · [许可证](LICENSE) · [第三方声明](assets/ac/THIRD-PARTY.txt) · [字体许可](assets/ac/Chinese-LICENSE.txt)
