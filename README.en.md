<div align="center">
  <img src="docs/mark.svg" width="84" alt="Better Space Calibrator">
  <h1>OpenVR-BetterSpaceCalibrator</h1>
</div>

[简体中文](README.md) · **English**　|　[Download](https://github.com/GeniusX1aoHai/OpenVR-BetterSpaceCalibrator/releases) · [Report an issue](https://github.com/GeniusX1aoHai/OpenVR-BetterSpaceCalibrator/issues)

**Better Space Calibrator** lets a SLAM headset work with Lighthouse controllers and trackers in the same SteamVR space. It can also use the device calibration to put your SteamVR Chaperone bounds back where you saved them in the physical room.

> [!WARNING]
> **This project relies heavily on AI-assisted development. Code readability, security and reliable operation on every setup are not guaranteed.** The app can change the live SteamVR standing origin, collision bounds and play area. Keep your headset’s native safety boundary enabled. Stay in a clear spot and verify the real walls and floor before moving. Never rely on this app as your only safety measure.

This unofficial Windows x64 fork builds on [Hyblocker’s Space Calibrator v1.5.1](https://github.com/hyblocker/OpenVR-SpaceCalibrator/releases/tag/v1.5.1) and adapts [F-19-F’s approach to Chaperone alignment](https://github.com/F-19-F/OpenVR-SpaceCalibrator/tree/1.5.2-chaperone). Starting with `1.5.1-ac.4`, the app is named **Better Space Calibrator**. Its original installation directory and profile identifiers remain unchanged.

## Why align the room as well as the devices?

Imagine a PICO headset, Index controllers and Vive Trackers. After the headset relocalizes, the controllers and trackers may line up again while SteamVR still draws its walls in the wrong place.

**Save room** records the wall geometry and play area size, then calculates where the SteamVR standing origin sits and which way it faces relative to Lighthouse. After the next calibration, the app can place the room back using the new transform. This assumes the base stations and the physical room have not changed. **It does not read a headset Guardian or draw new boundaries for you.**

| What you need | What to use |
| --- | --- |
| Occasional calibration without a head-mounted tracker | **Start calibration** for a one-shot fit. Move two devices together as a rigid pair. |
| Ongoing correction of device drift | **Continuous calibration** with a Lighthouse tracker rigidly mounted on the headset. |
| Continuous device calibration, but only one room update when needed | Leave **Auto-align** off and click **Apply now** on **Status**. |
| Automatic room updates after the devices settle | Enable **Auto-align** and adjust the delay under **Settings → General**. |

The red-and-white interface supports English, Simplified Chinese and the system default. Both calibration modes share a fixed, grouped settings view. Continuous mode puts room controls on **Status** and position errors, offsets and jitter on **Graphs**.

## Install

1. Install SteamVR and run it at least once with the headset connected. Back up your calibration profile and SteamVR room, and keep your previous installer.
2. Exit SteamVR and Space Calibrator completely. Uninstall other editions, including the Steam version, to avoid loading multiple calibration drivers. **This edition is standalone. You do not need the original app installed.**
3. Open [Releases](https://github.com/GeniusX1aoHai/OpenVR-BetterSpaceCalibrator/releases) and download the Windows installer ending in `-Setup.exe` under **Assets**, not `Source code`. The installer is unsigned. Verify the source and install from the Windows account you use for SteamVR.
4. If setup starts SteamVR and the connection times out, exit normally, then restart through your usual streaming app. Check that only one Space Calibrator driver is enabled.

## Step 1: Calibrate the devices

### One-shot calibration

1. Under **Reference space**, choose the headset tracking system and one of its native controllers. Under **Target space**, choose Lighthouse and a tracker or Index controller. Use **Identify** if you have several similar devices.
2. Hold the two selected devices firmly together. Keep their distance and angle relative to each other fixed without covering the tracking surfaces.
3. Click **Start calibration**. Slowly trace a broad figure eight while changing height and rotating the pair around different axes. Avoid moving only in a straight line. Keep both devices tracked until sampling finishes.
4. Check alignment in front of you, to either side and at several heights. If it only looks right in one spot, recalibrate before saving the room.

### Continuous calibration

1. Secure a Lighthouse tracker rigidly to your headset. On first setup, turn on only that tracker to avoid selecting a body tracker by mistake.
2. Select **the headset itself as the reference** and **the mounted tracker as the target**. Click **Continuous calibration**. If you picked the wrong device, stop continuous calibration and select again.
3. Turn your head slowly, nod and vary your posture within a safe area. Wait for the first valid calibration and verify alignment before switching on your other controllers and trackers. Use **Hide tracker** on **Status** if you want to hide the calibration tracker from games.
4. Recalibrate if you move the mount. Continuous calibration corrects the devices. The separate **Auto-align** switch controls whether the room moves automatically.

## Step 2: Align SteamVR Chaperone

### First use: save a verified room

1. We recommend running **SteamVR Room Setup** for the first setup. Check the floor, forward direction, play area and walls against your physical room. You may reuse an already verified room. If no collision walls exist, enable SteamVR Chaperone and define them first.
2. Complete a valid calibration as described above. We recommend a carefully checked one-shot calibration the first time, but a stable continuous result also works. Clear any unintended temporary offsets such as Space Drag before saving.
3. In the **Auto Chaperone** panel on **Calibration** or **Continuous → Status**, click **Save room**. This records a reference without immediately changing the live bounds.

### Later sessions: apply the room once

Leave **Auto-align** off. Each session, run a one-shot calibration or wait for the first successful continuous fit, then click **Apply now**. This updates SteamVR using the saved room. **Use Apply now, not Save room, for routine realignment.** Saving again could replace a good reference with a shifted room.

### Optional: Auto Chaperone

Enable **Auto-align** after saving a room. A successful one-shot calibration applies the room immediately. In continuous mode, the app waits for calibration to settle before updating the room so a series of corrections is less likely to move the whole space repeatedly.

- **Settings → General → Chaperone delay** defaults to 2 seconds, adjustable from 0 to 10 seconds. A significant change restarts the timer; small jitter does not. Zero removes the extra wait, not the update thresholds.
- The delay only affects automatic room updates in continuous mode. Device alignment and manual **Apply now** are not delayed.
- Room alignment requires **1× playspace scale**. Losing tracking cancels a pending automatic update. Turn off Auto-align before moving base stations, switching rooms or rerunning Room Setup. Recheck the room and save a new reference afterwards.

### Using Standable or OVR Advanced Settings?

Applying the room again may replace Standable’s floor correction or undo a Space Drag offset from OVR Advanced Settings. **Keep continuous device calibration on, leave room Auto-align off, apply the room once manually, then adjust your floor or drag your space.** These options are independent.

## Recovery

Before a write, the app attempts to back up the current walls, play area size and standing origin. It reads them back after the update to verify the result. **Restore backup** turns off automatic alignment and attempts to restore the room from before the last actual write. This is a single snapshot, not a complete SteamVR backup or a history of room versions.

If the walls are misplaced, verification fails or recovery is unsuccessful, stop moving, turn off Auto-align and rerun SteamVR Room Setup if necessary. Before uninstalling, restore the room you want to keep, exit SteamVR, then uninstall from Windows Settings. Redact serial numbers, usernames and physical room data when sharing a report.

## Credits and licensing

Thanks to [pushrax](https://github.com/pushrax/OpenVR-SpaceCalibrator), [Hyblocker and contributors](https://github.com/hyblocker/OpenVR-SpaceCalibrator), [F-19-F](https://github.com/F-19-F/OpenVR-SpaceCalibrator) and the continuous calibration community. This fork does not represent the upstream projects or Valve.

[Build notes](BUILD.md) · [Changelog](CHANGELOG.md) · [Dependencies](DEPENDENCIES.md) · [License](LICENSE) · [Third-party notices](assets/ac/THIRD-PARTY.txt) · [Font license](assets/ac/Chinese-LICENSE.txt)
