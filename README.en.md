<div align="center">
  <img src="docs/mark.svg" width="84" alt="Better Space Calibrator">
  <h1>OpenVR-BetterSpaceCalibrator</h1>
</div>

[简体中文](README.md) · **English**　|　[Download installer](https://github.com/GeniusX1aoHai/OpenVR-BetterSpaceCalibrator/releases) · [Report an issue](https://github.com/GeniusX1aoHai/OpenVR-BetterSpaceCalibrator/issues)

**Better Space Calibrator** lets a SLAM-tracked headset work with Lighthouse-tracked controllers and trackers in the same SteamVR space. It makes SteamVR's Chaperone bounds follow the calibration result and align with the physical position.

> [!WARNING]
> **This project relies heavily on AI-assisted development. Code readability, security and reliable operation on every setup are not guaranteed.** The app modifies the SteamVR Chaperone bounds, standing origin and play area currently in use. Keep your headset’s native safety boundary enabled. First check the walls and floor in an open area before moving. Never rely on this app as your only safety measure.

This unofficial Windows x64 fork is based on [Hyblocker’s Space Calibrator v1.5.1](https://github.com/hyblocker/OpenVR-SpaceCalibrator/releases/tag/v1.5.1) and ports and improves [F-19-F’s Chaperone alignment approach](https://github.com/F-19-F/OpenVR-SpaceCalibrator/tree/1.5.2-chaperone). Starting with `1.5.1-ac.4`, the app is named **Better Space Calibrator**. The old installation directory and profile identifiers remain unchanged.

## What it solves

For example, you use a PICO headset, Index controllers and Vive Trackers. After the headset relocalizes, the controllers and trackers may return to the correct positions through calibration, but SteamVR's Chaperone walls may still be offset.

Clicking **Save room** records the boundary shape and play area size, and calculates the position and orientation of the SteamVR room origin relative to the Lighthouse tracking space. After the next calibration, the app can use the new alignment result to put the room back. This assumes the base stations and the physical room have not changed. **It does not read the Guardian from the headset or draw new boundaries for you.**

| What you want to do | Feature to use |
| --- | --- |
| Occasional manual calibration without mounting a Tracker on the headset | **One-shot calibration**: hold devices from the two tracking systems together and move them as a rigid pair. |
| Continuously correct device drift during use | **Continuous calibration**: rigidly mount a Lighthouse Tracker on the headset. |
| Keep device calibration continuous, but restore the room only once when needed | Turn off **Auto-align** and click **Apply now** on the **Status** page. |
| Automatically restore the room after device alignment settles | Enable **Auto-align** and adjust the wait time under **Settings → General**. |

The UI has been improved and supports Simplified Chinese, English and the system default. One-shot and continuous calibration share a fixed, grouped settings view. In continuous mode, the **Status** page can directly control the room, and the **Graphs** page shows position error, offset and jitter.

<img width="1192" height="791" alt="Screenshot 2026-12-31 141501" src="https://github.com/user-attachments/assets/b5f93b55-2739-490e-9202-9b2d04d9e30f" />
<img width="1188" height="790" alt="Screenshot 2026-12-31 141434" src="https://github.com/user-attachments/assets/d01032f7-9af9-47ef-a27b-0dcf0f255f24" />
<img width="1190" height="786" alt="Screenshot 2026-12-31 141451" src="https://github.com/user-attachments/assets/0fdb8289-e260-43de-9cfc-9b168e44c81b" />

## Install

1. Install SteamVR, connect the headset and run it successfully at least once. Back up the existing calibration profile, room setup and old installer.
2. Exit SteamVR and Space Calibrator completely. If the Steam version or another fork is installed, uninstall it first to avoid two drivers running at the same time. **This fork is standalone and does not require the original app to be installed first.**
3. Open [Releases](https://github.com/GeniusX1aoHai/OpenVR-BetterSpaceCalibrator/releases) and download the Windows installer ending in `-Setup.exe` under **Assets**. The installer is unsigned. Verify the source.

## Calibrate the devices

### One-shot calibration

1. Under **Reference space**, select the tracking system the headset belongs to and one of its native controllers; under **Target space**, select Lighthouse and a Tracker or Index controller. When there are many devices, use **Identify device** to check the selection.
2. Hold the selected two devices tightly together and keep them steady. Keep their distance and angle unchanged, and do not cover the tracking areas.
3. Click **One-shot calibration**, slowly trace a large figure eight while changing height, pitch and yaw. Do not only translate along a straight line. Keep both devices tracked until sampling finishes.
4. Check that the controllers or Trackers match their real positions in front of your body, on both sides and at different heights. If only one position matches, recalibrate and do not save the room yet.

### Continuous calibration

1. Rigidly mount a Lighthouse Tracker on the headset. For initial setup, we recommend turning on only this Tracker to avoid selecting a body tracker.
2. **Select the headset itself as the reference device and the Tracker mounted on the headset as the target device.** Click **Continuous calibration**. If you selected the wrong device, stop continuous calibration first and select again.
3. Within a safe area, slowly turn your head, nod and change your posture, and wait for the first valid calibration. After confirming device alignment, turn on the remaining controllers and trackers. If needed, enable **Hide tracker** on the **Status** page to hide the head-mounted Tracker used for calibration.
4. If you move the mounting position of the head-mounted Tracker, recalibrate. Continuous calibration only handles devices; whether to automatically move the Chaperone bounds is controlled by the separate **Auto-align** switch.

## Align the SteamVR Chaperone system

### First use: save a verified room

1. For first-time use, we recommend rerunning **SteamVR Room Setup** and confirming that the floor, forward direction, play area and walls match reality. If the existing room has already been verified, you can reuse it. If there are no Chaperone walls, enable SteamVR Chaperone and draw the boundaries first.
2. Complete a valid calibration of the Lighthouse system as described above. We recommend carefully checking with one-shot calibration the first time; you can also wait for continuous calibration to stabilize. Before saving, undo unintended temporary offsets such as Space Drag.
3. On the **Calibration** page or in the **Auto Chaperone Alignment** area of **Continuous → Status**, click **Save room**. This records a reference and does not immediately change the live bounds.

### Next use: apply once manually

Keep **Auto-align** off. After each startup, first complete this session's one-shot calibration or wait for the first successful continuous calibration, then click **Apply now**. This updates SteamVR using the saved room.

### Optional: Auto Chaperone

After saving the room, you can enable **Auto-align**. A successful one-shot calibration applies immediately; during continuous calibration, the app waits for the calibration result to stabilize before updating the room, avoiding repeated jumps of the whole space from consecutive corrections.

- **Settings → General → Chaperone settle delay**: default 2 seconds, adjustable from 0–10 seconds. A significant change restarts the timer; slight jitter does not continuously interrupt the wait. Setting it to 0 only removes the extra wait; it does not mean writing every frame.
- The wait only affects room updates during continuous calibration and does not delay controller or Tracker alignment. Manual **Apply now** does not wait.
- Currently only **1× playspace scale** is supported. Losing tracking cancels a pending automatic update. Before changing rooms, moving base stations or rerunning Room Setup, turn off Auto-align first, recheck and save a new reference.

### AutoChaperone compatibility with Standable, OVR Advanced Settings and similar software

<img width="1197" height="797" alt="Screenshot 2026-12-31 141427" src="https://github.com/user-attachments/assets/5f06386b-12ed-4709-b09f-dd4d9ce723f7" />

Applying the room again may overwrite Standable's floor height correction, and may also pull back an OVR Advanced Settings Space Drag offset. **We recommend keeping continuous device calibration on, turning off room Auto-align, applying the room manually once, then adjusting the floor or dragging your space.** These two calibrations do not need to be toggled together.

## Recovery

Before writing, the app attempts to back up the current Chaperone walls, play area size and standing origin, and reads them back after writing to verify. **Restore backup** turns off Auto-align and attempts to restore the room from before the last actual write. It is not a complete SteamVR backup or a multi-version history.

If the boundary position is wrong, verification fails or restoration is impossible, stop moving, turn off Auto-align, and rerun SteamVR Room Setup if necessary. Before uninstalling, first restore the room you want to keep, then exit SteamVR and uninstall from Windows **Installed apps**. When reporting an issue, redact device serial numbers, usernames and actual room data.

## Credits and licensing

Thanks to [pushrax](https://github.com/pushrax/OpenVR-SpaceCalibrator), [Hyblocker and contributors](https://github.com/hyblocker/OpenVR-SpaceCalibrator), [F-19-F](https://github.com/F-19-F/OpenVR-SpaceCalibrator) and the continuous calibration community. This fork does not represent the upstream projects or Valve.

[Build notes](BUILD.md) · [Changelog](CHANGELOG.md) · [Third-party sources](DEPENDENCIES.md) · [License](LICENSE) · [Third-party notices](assets/ac/THIRD-PARTY.txt) · [Font license](assets/ac/Chinese-LICENSE.txt)
