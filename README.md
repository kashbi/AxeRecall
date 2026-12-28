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
