#pragma once

#include "Model/PresetSnapshot.h"
#include "Model/VaultStore.h"
#include "Protocol/FractalMidiEngine.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>

class AxeRecallAudioProcessor : public juce::AudioProcessor {
public:
    AxeRecallAudioProcessor();
    ~AxeRecallAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;
    void updateTrackProperties(const TrackProperties& properties) override;

    // Core subsystems
    axerecall::FractalMidiEngine& getMidiEngine() { return midiEngine_; }
    axerecall::VaultStore& getVault() { return vault_; }

    // Track snapshot & metadata
    axerecall::PresetSnapshot getTrackSnapshot() const;
    void updateMetadata(const juce::String& projectName,
                        const juce::String& trackName,
                        const juce::String& guitarName,
                        const juce::String& pickupPosition,
                        const juce::String& tuning,
                        const juce::String& notes);

    bool getAutoRecallOnLoad() const { return autoRecallOnLoad_; }
    void setAutoRecallOnLoad(bool enabled);

    bool getManualUploadMode() const { return manualUploadMode_; }
    void setManualUploadMode(bool enabled);

    juce::String getDawTrackName() const;
    juce::Colour getDawTrackColour() const;
    float getInputLevelDb() const { return inputPeakDb_.load(std::memory_order_relaxed); }

    // Primary user workflows
    void refreshDawContext(bool forceOverwrite);
    void captureFromHardware(bool alsoSaveToVault = true);
    void recallToHardware();
    void recallOriginalSlot();
    void loadSnapshotFromVault(const axerecall::PresetSnapshot& snapshot, bool alsoRecallToHardware);
    bool importSyxFile(const juce::File& file);
    bool exportSyxFile(const juce::File& file) const;
    void saveCurrentSnapshotToVault();
    void selectSceneOnTrackAndHardware(int sceneIndex);

    // Hardware sync state machine
    enum class SyncState { Unlocked, Synced, OutOfSync };
    SyncState getSyncState() const;
    bool hasHardwareMismatch() const;
    bool isUploadActionable() const;

    std::function<void()> onSnapshotChanged;
    std::function<void(const juce::String&)> onToastMessage;

private:
    void notifySnapshotChanged();
    void emitToast(const juce::String& msg);

    axerecall::FractalMidiEngine midiEngine_;
    axerecall::VaultStore vault_;

    mutable std::mutex stateMutex_;
    axerecall::PresetSnapshot trackSnapshot_;
    juce::String dawTrackName_;
    juce::Colour dawTrackColour_ = juce::Colour(0xFFE8A838);
    bool userEditedTrackName_ = false;
    bool autoRecallOnLoad_ = false;
    bool manualUploadMode_ = false;

    std::atomic<float> inputPeakDb_ { -60.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AxeRecallAudioProcessor)
};
