#pragma once

#include <juce_core/juce_core.h>
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace axerecall {

enum class FractalModel : uint8_t {
    AxeFxIII = 0x10,
    FM3      = 0x11,
    FM9      = 0x12
};

inline juce::String fractalModelName(FractalModel model) {
    switch (model) {
        case FractalModel::AxeFxIII: return "Axe-Fx III";
        case FractalModel::FM3:      return "FM3";
        case FractalModel::FM9:      return "FM9";
    }
    return "Axe-Fx III";
}

inline int fractalMaxSlots(FractalModel model) {
    return model == FractalModel::AxeFxIII ? 1024 : 512;
}

inline juce::String fractalBankLabel(int slot) {
    const int bankIndex = juce::jlimit(0, 7, slot / 128);
    const char bankChar = static_cast<char>('A' + bankIndex);
    return juce::String("Bank ") + juce::String::charToString(bankChar);
}

enum class BlockCategory {
    Input,
    Output,
    Amp,
    Cab,
    Drive,
    Delay,
    Reverb,
    Comp,
    Mod,
    Pitch,
    EQ,
    Gate,
    Other
};

struct RawGridBlock {
    int column = 0;
    int row = 0;
    int blockID = 0;
    int incomingRowMask = 0;
    bool bypassed = false;
    int channelIndex = 0; // 0=A, 1=B, 2=C, 3=D
    juce::String modelDisplayName;

    int cell() const { return column * 6 + row; }
};

struct RawGridCable {
    int fromColumn = 0;
    int fromRow = 0;
    int toColumn = 0;
    int toRow = 0;
};

struct RawGridLayout {
    std::vector<RawGridBlock> blocks;
    std::vector<RawGridCable> cables;
};

struct BlockStatusEntry {
    int blockID = 0;
    bool isBypassed = false;
    int channelIndex = 0;
};

struct PresetNameReply {
    int slot = 0;
    juce::String name;
};

struct SceneNameReply {
    int sceneIndex = 0;
    juce::String name;
};

struct ParamDisplayReply {
    int blockID = 0;
    int paramID = 0;
    float value = 0.0f;
    juce::String displayText;
};

class FractalSysex {
public:
    static constexpr uint8_t kManuf0 = 0x00;
    static constexpr uint8_t kManuf1 = 0x01;
    static constexpr uint8_t kManuf2 = 0x74;

    static uint8_t checksum(const std::vector<uint8_t>& bodyWithoutChecksum);
    static std::vector<uint8_t> encode(FractalModel model, uint8_t opcode, const std::vector<uint8_t>& data);

    static std::pair<uint8_t, uint8_t> pack14(int value);
    static int unpack14(uint8_t lo, uint8_t hi);
    static std::array<uint8_t, 5> packFloat(float value);
    static float unpackFloat(const uint8_t* septets, size_t count);

    static juce::String unpackPacked7BitString(const uint8_t* septets, size_t count);
    static std::vector<uint8_t> packPacked7BitBytes(const std::vector<uint8_t>& bytes);

    // Core Queries & Commands (verified against AxeControl FW 32.02+ foundation)
    static std::vector<uint8_t> queryPresetName(FractalModel model);
    static std::vector<uint8_t> queryPresetName(FractalModel model, int slot);
    static std::vector<uint8_t> queryGrid(FractalModel model);
    static std::vector<uint8_t> queryStatusDump(FractalModel model);
    static std::vector<uint8_t> queryScene(FractalModel model);
    static std::vector<uint8_t> setScene(FractalModel model, int sceneIndex);
    static std::vector<uint8_t> querySceneName(FractalModel model, int sceneIndex);
    static std::vector<uint8_t> queryTempo(FractalModel model);
    static std::vector<uint8_t> setTempo(FractalModel model, int bpm);
    static std::vector<uint8_t> parameterGetDisplay(FractalModel model, int blockID, int paramID);
    static std::vector<uint8_t> storePreset(FractalModel model, int slot);
    static std::vector<uint8_t> setPresetName(FractalModel model, int slot, const juce::String& name);

    // Full Preset Binary Dump Request (0x03) — Edit Buffer (0x7F, 0x7F) or Slot
    static std::vector<uint8_t> requestEditBufferDump(FractalModel model);
    static std::vector<uint8_t> requestSlotDump(FractalModel model, int slot);

    // Decoders
    static bool isFractalFrame(const uint8_t* data, size_t size, FractalModel* outModel = nullptr);
    static std::optional<PresetNameReply> parsePresetName(const uint8_t* data, size_t size);
    static std::optional<int> parseActiveScene(const uint8_t* data, size_t size);
    static std::optional<SceneNameReply> parseSceneName(const uint8_t* data, size_t size);
    static std::optional<int> parseTempo(const uint8_t* data, size_t size);
    static std::vector<BlockStatusEntry> parseStatusDump(const uint8_t* data, size_t size);
    static std::optional<ParamDisplayReply> parseParamDisplay(const uint8_t* data, size_t size);
    static RawGridLayout parseGridLayout(const uint8_t* data, size_t size);

    // .syx multi-message file utilities
    static std::vector<std::vector<uint8_t>> splitSyxBlob(const juce::MemoryBlock& blob);
    static juce::MemoryBlock joinSyxFrames(const std::vector<std::vector<uint8_t>>& frames);
    static std::optional<FractalModel> detectModelFromSyx(const juce::MemoryBlock& blob);

    // Block taxonomy ported from AxeControlCore/BlockCatalog.swift
    static BlockCategory categoryForBlockID(int blockID);
    static juce::String shortLabelForBlockID(int blockID);
    static bool isFurnitureBlock(int blockID);
    static bool isAmpBlock(int blockID) { return blockID >= 58 && blockID <= 61; }
    static bool isCabBlock(int blockID) { return blockID >= 62 && blockID <= 65; }
};

} // namespace axerecall
