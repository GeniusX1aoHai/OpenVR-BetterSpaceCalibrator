<div align="center">
  <img src="docs/mark.svg" width="76" alt="Auto Chaperone">
  <h1>Space Calibrator · Auto Chaperone</h1>
  <p>Align SteamVR Chaperone bounds and Lighthouse devices together.</p>
  <p><a href="README.md">简体中文</a> · <b>English</b>　/　<a href="https://github.com/GeniusX1aoHai/OpenVR-SpaceCalibrator-AutoChaperone/releases">Download Windows x64 installer</a>　/　<a href="https://github.com/GeniusX1aoHai/OpenVR-SpaceCalibrator-AutoChaperone/issues">Report an issue</a></p>
</div>

**This project relies heavily on AI-assisted development; code readability and safety are not guaranteed.**

**1.5.1-ac.3 · Community test build** — Based on [Hyblocker v1.5.1](https://github.com/hyblocker/OpenVR-SpaceCalibrator/releases/tag/v1.5.1), porting [F-19-F’s room alignment approach](https://github.com/F-19-F/OpenVR-SpaceCalibrator/tree/1.5.2-chaperone).

When using a SLAM headset with Lighthouse controllers and trackers, after the headset recenters, the devices may already be calibrated while the SteamVR Chaperone walls remain in the old position. This version saves your verified room in the target tracking space; on the next calibration, it restores the room origin, orientation and bounds according to the new tracking transform. It does **not** read or modify the headset’s native Guardian, nor does it automatically draw new bounds.

> [!WARNING]
> This software modifies the live SteamVR standing origin, Chaperone bounds and play area. Keep the headset’s native safety boundaries enabled. Stay in a safe position during calibration and waiting; verify the real walls and floor before moving. After moving base stations or changing rooms, disable Auto-align first, then re-run setup, verify and save the room. Do not rely on this software as your only safety measure.

## Installation and first use

1. In [Releases](https://github.com/GeniusX1aoHai/OpenVR-SpaceCalibrator-AutoChaperone/releases), expand **Assets** and download `SpaceCalibrator-AutoChaperone-1.5.1-ac.3-Setup.exe`. The installer is unsigned; verify the source and SHA-256.
2. **One-shot calibration**: choose the reference and target devices, and move them together following the original steps. **Continuous calibration**: choose the headset as the reference device and a Tracker rigidly mounted on the headset as the target. Complete one valid calibration first.
3. Confirm SteamVR already has the correct room bounds. If there are no Chaperone bounds, complete SteamVR Room Setup first. Open **Calibration** or **Continuous → Status** and click **Save room**. If needed, enable **Auto-align**.

| Where | Action |
| --- | --- |
| Calibration / Continuous → Status | Save room, Apply now, Restore backup, Auto-align. Manual apply works with Auto-align off. |
| Settings → General | Switch Simplified Chinese / English / Follow system; stability delay can be set to 0–10 s, default 2 s. |
| Continuous → Status / Graphs | View device and alignment status, live graphs; hover device bars to view serial numbers. |

## Waiting, compatibility and recovery

- Waiting only delays room writes during continuous calibration, not device tracking. A significant calibration change restarts the timer. Set to 0 to disable the extra wait; one-shot calibration and manual apply do not consider this delay.
- Room alignment requires 1× space scale. When Auto-align is enabled, the original automatic paste is paused. Applying a room may overwrite SteamVR room settings modified by OpenVR-AdvancedSettings-Space Drag, Standable, etc.; if needed, adjust after alignment.
- **Restore backup** disables Auto-align and attempts to restore the room before the last actual write. It is not a full SteamVR backup. If restoration or verification fails, stop moving and recheck the room or run SteamVR Room Setup.
- Before uninstalling, restore the room you want to keep, then exit SteamVR and uninstall via Windows “Installed apps”. Personal settings are kept by default. To switch back to another version, reinstall it yourself.
- There is some feedback from mixed-tracking environments, but compatibility is not guaranteed for all device combinations. When reporting issues, redact serial numbers, usernames and room data.

## Development and license

[Build and algorithm notes](BUILD.md) · [Dependency versions](DEPENDENCIES.md) · [Changelog](CHANGELOG.md)

Thanks to [Justin Li / pushrax](https://github.com/pushrax/OpenVR-SpaceCalibrator), [Hyblocker and contributors](https://github.com/hyblocker/OpenVR-SpaceCalibrator), [F-19-F](https://github.com/F-19-F/OpenVR-SpaceCalibrator) and the continuous calibration community. The main code uses the [MIT license](LICENSE); third-party libraries and fonts are distributed under their [respective terms](assets/ac/THIRD-PARTY.txt) and [OFL](assets/ac/Chinese-LICENSE.txt). This project is an independent, unofficial edition.
