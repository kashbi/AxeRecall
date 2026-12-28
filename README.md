# AxeRecall — Fractal Preset Recall Audio Plugin (AU / VST3 / Standalone)

Built on the **AxeControl** Fractal SysEx foundation, **AxeRecall** is a zero-latency studio plugin (AU, VST3, Standalone) for **Axe-Fx III**, **FM9**, and **FM3** that captures the exact Fractal preset used to record any DAW track directly inside your DAW session *and* mirrors it to a searchable local **Vault** organized by **Project / DAW Track / Guitar**.

## Key Features

- **Multi-Device Fractal SysEx Engine (`0x10` Axe-Fx III · `0x12` FM9 · `0x11` FM3)**:
  - Live USB MIDI auto-detection with 65 ms paced SysEx queue and guarded hardware Store (`0x01 0x26`).
  - **Download** captures active preset slot, name, 8 scene names, active scene, BPM, 6×14 signal chain grid (`0x01 0x2E`), block bypass/channel status (`0x13`), Amp/Cab model display names (`0x01 0x10`), and full binary `.syx` edit-buffer dumps (`0x03` / `0x77`–`0x79`).
  - **Upload** restores the embedded `.syx` non-destructively into the Fractal Edit Buffer and recalls your saved Scene & BPM without overwriting hardware preset slots.
  - **Studio Demo Mode** activates automatically when no Fractal unit is connected.
- **Dual Storage (DAW Session + Smart Vault)**:
  - **DAW Session Embedded**: Full `.syx` preset data and rig metadata are serialized directly inside your Logic Pro, Ableton Live, Cubase, Reaper, or Studio One project file.
  - **Smart Local Vault**: Mirrors every captured preset to `~/Library/Application Support/AxeControl Studio/AxeRecall/Vault/<Project>/<Track - Guitar (Pickup) [Preset S#]>.axerecall` alongside a standard `.syx` sidecar compatible with Fractal-Bot & Axe-Edit.
  - **DAW Project & Track Auto-Detection**: Automatically detects the host DAW project name and track name/color, with a manual **Detect** refresh button.
- **Fractal Hardware Console UX**:
  - Recessed Axe-Fx III style LCD preset bay, 3D graphical signal-chain preview with Axe-Edit `A B C D` channel badges, 8-scene pads, collapsible Session Rig drawer, `.syx` drag-and-drop import, and a real-time track audio peak meter.

<img width="896" height="475" alt="image" src="https://github.com/user-attachments/assets/4f84db68-9f25-488b-af91-c4b6f75a0725" />

## Installing on macOS (Unsigned Release)

Because the pre-built macOS `.pkg` is currently unsigned (no paid Apple Developer ID yet), macOS Gatekeeper may block it on first open:

1. **Open the `.pkg` installer**: **Control-click (Right-click)** `AxeRecall-x.x.x-macOS-Universal.pkg` → choose **Open** → click **Open** in the dialog. *(On macOS Sequoia 15+, if macOS still blocks it, go to **System Settings → Privacy & Security**, scroll down, and click **Open Anyway**.)*
2. **If your DAW skips or quarantines the plugin**, clear the macOS quarantine flag in Terminal and restart your DAW:
   ```bash
   sudo xattr -cr /Library/Audio/Plug-Ins/Components/AxeRecall.component \
                  /Library/Audio/Plug-Ins/VST3/AxeRecall.vst3 \
                  /Applications/AxeRecall.app
   ```

## Build & Install (macOS)

```bash
/opt/homebrew/bin/cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
/opt/homebrew/bin/cmake --build build --parallel 8
./Scripts/install_plugins.sh
```

Build a Universal Binary (`arm64` + `x86_64`) macOS `.pkg` installer:

```bash
./Scripts/build_installer.sh
```

## Contact

Questions or feedback: [kashbi@gmail.com](mailto:kashbi@gmail.com)

## Disclaimers

- **Non-Affiliation & Trademarks**: **AxeRecall** is an independent third-party project and is **not affiliated with, endorsed by, sponsored by, or officially supported by Fractal Audio Systems**. *Fractal Audio*, *Axe-Fx III*, *FM9*, *FM3*, *Axe-Edit*, and *Fractal-Bot* are trademarks of Fractal Audio Systems. *VST* and *VST3* are trademarks of Steinberg Media Technologies GmbH. *Audio Units (AU)*, *macOS*, and *Logic Pro* are trademarks of Apple Inc. All other DAW, software, and instrument names belong to their respective owners.
- **Hardware Safety & Backups**: This software communicates with hardware over MIDI SysEx and is provided **"as is"**, without warranty of any kind. Always keep a full backup of your Fractal device using **Fractal-Bot** before using third-party SysEx tools—especially before using *Store Edit Buffer to Hardware Slot*. To avoid MIDI SysEx collisions, avoid running *Axe-Edit / FM9-Edit / FM3-Edit* simultaneously while transferring presets.
- **Unsigned Releases**: Pre-built macOS `.pkg` and Windows `.zip` binaries are currently unsigned. On first install or launch, macOS Gatekeeper or Windows SmartScreen may display an "unverified developer" notice.
- **Third-Party Frameworks**: Built with the [JUCE](https://juce.com) framework; redistribution of source or binaries is subject to JUCE's licensing terms (AGPLv3 / GPLv3 unless licensed commercially).

