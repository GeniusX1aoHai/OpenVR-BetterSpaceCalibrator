<div align="center">
  <img src="docs/mark.svg" width="76" alt="Auto Chaperone">
  <h1>Space Calibrator · Auto Chaperone</h1>
  <p>Align your SteamVR room and Lighthouse devices together.</p>
  <p><a href="README.md">简体中文</a> · <b>English</b>　/　<a href="https://github.com/GeniusX1aoHai/OpenVR-SpaceCalibrator-AutoChaperone/releases">Download for Windows x64</a>　/　<a href="https://github.com/GeniusX1aoHai/OpenVR-SpaceCalibrator-AutoChaperone/issues">Report an issue</a></p>
</div>

**1.5.1-ac.3 · Community preview** — A standalone, unofficial edition based on [Hyblocker v1.5.1](https://github.com/hyblocker/OpenVR-SpaceCalibrator/releases/tag/v1.5.1), adapting [F-19-F’s target-relative Chaperone work](https://github.com/F-19-F/OpenVR-SpaceCalibrator/tree/1.5.2-chaperone). Not a Steam update. No other Space Calibrator installation is needed.

With a SLAM headset and Lighthouse devices, controllers may line up after a recenter while SteamVR walls remain in the wrong place. Save a verified room relative to the target tracking space. After calibration, the new transform places the room back in the reference space. This does **not** read or change a native headset Guardian or draw new walls.

> [!WARNING]
> This app changes the live SteamVR standing origin, collision bounds and play area. Keep native safety boundaries on. Stay in a clear area until you have verified the real walls and floor. Disable automatic alignment before moving base stations or changing rooms; run Room Setup and save again. Never rely on this app as your only safety boundary.

## Install and calibrate

1. Open [Releases](https://github.com/GeniusX1aoHai/OpenVR-SpaceCalibrator-AutoChaperone/releases) → **Assets** and download `SpaceCalibrator-AutoChaperone-1.5.1-ac.3-Setup.exe`, not the source archives. The installer is unsigned. Verify the source and SHA-256.
2. Back up your previous installer, calibration profile and SteamVR room. Exit SteamVR and Space Calibrator, then uninstall other Space Calibrator editions. Never run two calibration drivers at once. No automatic import from other forks.
3. Install using the Windows account that runs SteamVR. Run SteamVR at least once before installing. Setup may launch SteamVR; if it times out, exit normally and restart through your usual streaming app. Verify only one calibration driver is enabled.
4. **One-shot:** choose a reference and target device and move them together. **Continuous:** choose the headset as reference and a tracker rigidly mounted on it as target. Complete a valid calibration first.
5. Check the real room and floor against the SteamVR bounds. If there are no walls, complete SteamVR Room Setup first. On **Calibration** or **Continuous → Status**, click **Save room**, then optionally enable **Auto-align**.

| Where | Action |
| --- | --- |
| Calibration / Continuous → Status | Save room, Apply now, Restore backup and Auto-align. Manual apply works with Auto-align off. |
| Settings → General | System default / English / Simplified Chinese. Stability delay: 0–10 s, default 2 s. |
| Continuous → Status / Graphs | Inspect device and room states, live plots, and serial numbers on hover. |

## Limits and recovery

- A substantial correction restarts the stability timer. Only continuous room writes wait, not device tracking. Zero disables the extra delay. Manual and one-shot updates bypass it.
- Room alignment requires scale 1. Legacy automatic paste is suppressed during Auto-align. Applying a room may replace Space Drag or Standable floor offsets. Make any necessary adjustments afterwards.
- **Restore backup** disables automatic alignment and attempts to restore the snapshot before the last actual room write. This is not a full SteamVR backup. If recovery or verification fails, stop moving and recheck the room or run Room Setup again.
- Restore the room you want to keep before uninstalling. Close SteamVR and uninstall in Windows Settings. Preferences remain. Reinstall any previous edition separately.
- Tested on a limited number of setups, not guaranteed on every headset or driver combination. Redact serial numbers, account names and room data before reporting issues.

## Development and credits

[Build and design notes](BUILD.md) · [Pinned dependencies](DEPENDENCIES.md) · [Changes](CHANGELOG.md)

Thanks to [Justin Li / pushrax](https://github.com/pushrax/OpenVR-SpaceCalibrator), [Hyblocker and contributors](https://github.com/hyblocker/OpenVR-SpaceCalibrator), [F-19-F](https://github.com/F-19-F/OpenVR-SpaceCalibrator) and the continuous calibration community. The main project uses the [MIT license](LICENSE). [Third-party terms](assets/ac/THIRD-PARTY.txt) and [font license](assets/ac/Chinese-LICENSE.txt) apply separately. No upstream endorsement is implied.
