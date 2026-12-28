#pragma once

#include "../Protocol/FractalSysex.h"
#include <juce_core/juce_core.h>
#include <array>
#include <vector>

namespace axerecall {

struct SnapshotBlockInfo {
    int blockID = 0;
    int column = 0;
    int row = 0;
    bool bypassed = false;
    int channelIndex = 0;
    juce::String label;
    juce::String modelName;
};

struct PresetSnapshot {
    juce::String id; // UUID string

    // DAW & Recording Context (Smart Organization Metadata)
    juce::String projectName = "Untitled Session";
    juce::String trackName = "Guitar Track";
    juce::String guitarName = "Stratocaster SSS";
    juce::String pickupPosition = "Bridge";
    juce::String tuning = "Std E";
    juce::String notes;
    bool isFavorite = false;
    juce::int64 capturedAtEpochMs = 0;

    // Fractal Hardware Snapshot
    FractalModel hardwareModel = FractalModel::AxeFxIII;
    int presetSlot = 0;
    juce::String presetName;
    int activeScene = 0;
    std::array<juce::String, 8> sceneNames = {
        "Scene 1", "Scene 2", "Scene 3", "Scene 4",
        "Scene 5", "Scene 6", "Scene 7", "Scene 8"
    };
    int tempoBpm = 120;
    juce::String primaryAmpModel;
    juce::String primaryCabModel;
    std::vector<SnapshotBlockInfo> signalChain;

    // Full Embedded Binary .syx Dump (stored inside DAW project + Vault)
    juce::MemoryBlock syxData;

    bool hasCapturedPreset() const { return presetName.isNotEmpty() || syxData.getSize() > 0; }
    bool hasEmbeddedSyx() const { return syxData.getSize() > 0; }

    // Smart folder & filename generation: "<Project>/<Track> — <Guitar> (<Pickup>) [<Preset> · S<N>]"
    juce::String smartRelativeFolder() const;
    juce::String smartDisplayFilename() const;
    juce::String smartVaultPreviewPath() const;

    // JSON Serialization (for both DAW getStateInformation and Vault .axerecall files)
    juce::var toVar(bool includeSyx = true) const;
    static PresetSnapshot fromVar(const juce::var& v);

    static juce::String sanitizePathComponent(const juce::String& raw, const juce::String& fallback);
};

// Curated studio guitar presets (aligned with AxeControl GuitarProfileEngine)
inline juce::StringArray defaultGuitarOptions() {
    return {
        "Stratocaster SSS",
        "Telecaster SS",
        "Les Paul PAF",
        "Superstrat HH",
        "PRS Custom 24",
        "Jazzmaster / P-90",
        "ES-335 Semi-Hollow",
        "7-String Active",
        "Precision / Jazz Bass"
    };
}

inline juce::StringArray defaultPickupPositions() {
    return { "Bridge", "Bridge + Mid", "Middle", "Neck + Mid", "Neck", "Split" };
}

inline juce::StringArray defaultTunings() {
    return { "Std E", "Eb Std", "Drop D", "D Std", "Drop C", "Drop B", "Open G", "DADGAD" };
}

} // namespace axerecall
