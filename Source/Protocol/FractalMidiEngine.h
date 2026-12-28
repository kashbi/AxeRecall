#pragma once

#include "FractalSysex.h"
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_events/juce_events.h>
#include <array>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>

namespace axerecall {

struct LiveHardwareState {
    bool isConnected = false;
    bool isDemoMode = false;
    FractalModel model = FractalModel::AxeFxIII;
    juce::String portName;

    int presetSlot = 0;
    juce::String presetName = "No Device Connected";
    int activeScene = 0;
    std::array<juce::String, 8> sceneNames = {
        "Scene 1", "Scene 2", "Scene 3", "Scene 4",
        "Scene 5", "Scene 6", "Scene 7", "Scene 8"
    };
    int tempoBpm = 120;
    RawGridLayout grid;
    juce::String primaryAmpModel;
    juce::String primaryCabModel;

    bool isCapturingSyx = false;
    int syxFramesCaptured = 0;
    bool isRestoringSyx = false;
    float transferProgress = 0.0f;
    juce::String statusMessage;
};

class FractalMidiEngine : private juce::MidiInputCallback,
                          private juce::Timer {
public:
    FractalMidiEngine();
    ~FractalMidiEngine() override;

    void refreshDevices();
    juce::StringArray getAvailableInputPorts() const;
    juce::StringArray getAvailableOutputPorts() const;

    void selectPorts(const juce::String& inputName, const juce::String& outputName);
    void setManualModel(FractalModel model);
    void setDemoMode(bool enabled);

    LiveHardwareState getLiveState() const;

    // Live hardware commands
    void pollCurrentPreset();
    void selectScene(int sceneIndex);
    void recallPresetSlot(int slot, int sceneIndex, int tempoBpm = 0);
    void requestFullSyxCapture(std::function<void(bool success, const juce::MemoryBlock& syxData, const juce::String& status)> callback);
    void restoreSyxToEditBuffer(const juce::MemoryBlock& syxData, int targetScene, int targetTempo,
                                std::function<void(bool success, const juce::String& status)> callback);
    void storeToHardwareSlot(int slot, const juce::String& optionalNewName);

    // Demo helper: cycle through realistic studio presets when offline
    void demoStepPreset(int delta);

    std::function<void()> onStateChanged;

private:
    void handleIncomingMidiMessage(juce::MidiInput* source, const juce::MidiMessage& message) override;
    void timerCallback() override;

    void enqueueSysex(const std::vector<uint8_t>& frame, bool highPriority = false);
    void enqueueStoreSysex(const std::vector<uint8_t>& frame);
    void sendRawNow(const std::vector<uint8_t>& frame);
    void processSysexFrame(const uint8_t* data, size_t size);
    void loadDemoPreset(int index);
    void notifyChanged();

    mutable std::mutex mutex_;
    std::unique_ptr<juce::MidiInput> midiIn_;
    std::unique_ptr<juce::MidiOutput> midiOut_;
    juce::String selectedInName_;
    juce::String selectedOutName_;

    LiveHardwareState state_;

    // Paced SysEx transmission queue (65ms minimum spacing, matching AxeControl hardware safety)
    std::deque<std::vector<uint8_t>> highQueue_;
    std::deque<std::vector<uint8_t>> normalQueue_;
    std::deque<std::vector<uint8_t>> bulkTxQueue_;
    int bulkTxTotal_ = 0;
    int bulkTargetScene_ = -1;
    int bulkTargetTempo_ = 0;
    std::function<void(bool, const juce::String&)> bulkTxCallback_;

    double lastSendTimeSec_ = 0.0;
    double lastPollTimeSec_ = 0.0;
    double lastDeviceScanSec_ = 0.0;
    bool storeArmed_ = false;

    // Active .syx capture accumulation
    bool capturingSyx_ = false;
    double captureStartSec_ = 0.0;
    std::vector<std::vector<uint8_t>> capturedFrames_;
    std::function<void(bool, const juce::MemoryBlock&, const juce::String&)> captureCallback_;

    int demoPresetIndex_ = 0;
};

} // namespace axerecall
