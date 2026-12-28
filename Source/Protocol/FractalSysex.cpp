#include "FractalSysex.h"
#include <cstring>

namespace axerecall {

uint8_t FractalSysex::checksum(const std::vector<uint8_t>& body) {
    uint8_t x = 0;
    for (uint8_t b : body)
        x ^= b;
    return static_cast<uint8_t>(x & 0x7F);
}

std::vector<uint8_t> FractalSysex::encode(FractalModel model, uint8_t opcode, const std::vector<uint8_t>& data) {
    std::vector<uint8_t> frame;
    frame.reserve(8 + data.size());
    frame.push_back(0xF0);
    frame.push_back(kManuf0);
    frame.push_back(kManuf1);
    frame.push_back(kManuf2);
    frame.push_back(static_cast<uint8_t>(model));
    frame.push_back(opcode);
    frame.insert(frame.end(), data.begin(), data.end());
    frame.push_back(checksum(frame));
    frame.push_back(0xF7);
    return frame;
}

std::pair<uint8_t, uint8_t> FractalSysex::pack14(int value) {
    return {
        static_cast<uint8_t>(value & 0x7F),
        static_cast<uint8_t>((value >> 7) & 0x7F)
    };
}

int FractalSysex::unpack14(uint8_t lo, uint8_t hi) {
    return static_cast<int>(lo & 0x7F) | (static_cast<int>(hi & 0x7F) << 7);
}

std::array<uint8_t, 5> FractalSysex::packFloat(float value) {
    uint32_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    return {
        static_cast<uint8_t>((bits >> 0) & 0x7F),
        static_cast<uint8_t>((bits >> 7) & 0x7F),
        static_cast<uint8_t>((bits >> 14) & 0x7F),
        static_cast<uint8_t>((bits >> 21) & 0x7F),
        static_cast<uint8_t>((bits >> 28) & 0x7F)
    };
}

float FractalSysex::unpackFloat(const uint8_t* septets, size_t count) {
    if (count < 5 || septets == nullptr) return 0.0f;
    uint32_t bits = 0;
    constexpr int shifts[5] = { 0, 7, 14, 21, 28 };
    for (int i = 0; i < 5; ++i)
        bits |= static_cast<uint32_t>(septets[i] & 0x7F) << shifts[i];
    float value = 0.0f;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

juce::String FractalSysex::unpackPacked7BitString(const uint8_t* septets, size_t count) {
    if (septets == nullptr || count == 0) return {};
    std::string out;
    out.reserve(count);
    uint32_t bitBuffer = 0;
    int bitCount = 0;
    for (size_t i = 0; i < count; ++i) {
        bitBuffer = (bitBuffer << 7) | static_cast<uint32_t>(septets[i] & 0x7F);
        bitCount += 7;
        while (bitCount >= 8) {
            bitCount -= 8;
            const uint8_t byte = static_cast<uint8_t>((bitBuffer >> bitCount) & 0xFF);
            if (byte == 0)
                return juce::String::fromUTF8(out.c_str()).trim();
            out.push_back(static_cast<char>(byte));
        }
    }
    return juce::String::fromUTF8(out.c_str()).trim();
}

std::vector<uint8_t> FractalSysex::packPacked7BitBytes(const std::vector<uint8_t>& bytes) {
    std::vector<uint8_t> out;
    out.reserve((bytes.size() * 8 + 6) / 7);
    uint32_t bitBuffer = 0;
    int bitCount = 0;
    for (uint8_t b : bytes) {
        bitBuffer = (bitBuffer << 8) | static_cast<uint32_t>(b);
        bitCount += 8;
        while (bitCount >= 7) {
            bitCount -= 7;
            out.push_back(static_cast<uint8_t>((bitBuffer >> bitCount) & 0x7F));
        }
    }
    if (bitCount > 0)
        out.push_back(static_cast<uint8_t>((bitBuffer << (7 - bitCount)) & 0x7F));
    return out;
}

std::vector<uint8_t> FractalSysex::queryPresetName(FractalModel model) {
    return encode(model, 0x0D, { 0x7F, 0x7F });
}

std::vector<uint8_t> FractalSysex::queryPresetName(FractalModel model, int slot) {
    auto [lo, hi] = pack14(juce::jlimit(0, fractalMaxSlots(model) - 1, slot));
    return encode(model, 0x0D, { lo, hi });
}

std::vector<uint8_t> FractalSysex::queryGrid(FractalModel model) {
    return encode(model, 0x01, { 0x2E, 0x00 });
}

std::vector<uint8_t> FractalSysex::queryStatusDump(FractalModel model) {
    return encode(model, 0x13, {});
}

std::vector<uint8_t> FractalSysex::queryScene(FractalModel model) {
    return encode(model, 0x0C, { 0x7F });
}

std::vector<uint8_t> FractalSysex::setScene(FractalModel model, int sceneIndex) {
    return encode(model, 0x0C, { static_cast<uint8_t>(juce::jlimit(0, 7, sceneIndex)) });
}

std::vector<uint8_t> FractalSysex::querySceneName(FractalModel model, int sceneIndex) {
    return encode(model, 0x0E, { static_cast<uint8_t>(juce::jlimit(0, 7, sceneIndex)) });
}

std::vector<uint8_t> FractalSysex::queryTempo(FractalModel model) {
    return encode(model, 0x14, { 0x7F, 0x7F });
}

std::vector<uint8_t> FractalSysex::setTempo(FractalModel model, int bpm) {
    auto [lo, hi] = pack14(juce::jlimit(30, 250, bpm));
    return encode(model, 0x14, { lo, hi });
}

std::vector<uint8_t> FractalSysex::parameterGetDisplay(FractalModel model, int blockID, int paramID) {
    auto [bLo, bHi] = pack14(blockID);
    auto [pLo, pHi] = pack14(paramID);
    return encode(model, 0x01, { 0x10, 0x00, bLo, bHi, pLo, pHi });
}

std::vector<uint8_t> FractalSysex::storePreset(FractalModel model, int slot) {
    auto [lo, hi] = pack14(juce::jlimit(0, fractalMaxSlots(model) - 1, slot));
    return encode(model, 0x01, {
        0x26, 0x00, 0x00, 0x00, 0x00, 0x00, lo, hi,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    });
}

std::vector<uint8_t> FractalSysex::setPresetName(FractalModel model, int slot, const juce::String& name) {
    auto [lo, hi] = pack14(juce::jlimit(0, fractalMaxSlots(model) - 1, slot));
    std::vector<uint8_t> ascii;
    ascii.reserve(32);
    for (int i = 0; i < name.length() && ascii.size() < 31; ++i) {
        const auto ch = static_cast<uint32_t>(name[i]);
        if (ch >= 0x20 && ch <= 0x7E)
            ascii.push_back(static_cast<uint8_t>(ch));
        else
            ascii.push_back(0x20);
    }
    while (ascii.size() < 32)
        ascii.push_back(0x20);

    auto septets = packPacked7BitBytes(ascii);
    std::vector<uint8_t> data = {
        0x28, 0x00, 0x00, 0x00, 0x00, 0x00,
        lo, hi,
        0x00, 0x00, 0x00, 0x00, 0x00,
        0x20, 0x00
    };
    data.insert(data.end(), septets.begin(), septets.end());
    return encode(model, 0x01, data);
}

std::vector<uint8_t> FractalSysex::requestEditBufferDump(FractalModel model) {
    return encode(model, 0x03, { 0x7F, 0x7F });
}

std::vector<uint8_t> FractalSysex::requestSlotDump(FractalModel model, int slot) {
    auto [lo, hi] = pack14(juce::jlimit(0, fractalMaxSlots(model) - 1, slot));
    return encode(model, 0x03, { lo, hi });
}

bool FractalSysex::isFractalFrame(const uint8_t* data, size_t size, FractalModel* outModel) {
    if (data == nullptr || size < 8) return false;
    if (data[0] != 0xF0 || data[1] != kManuf0 || data[2] != kManuf1 || data[3] != kManuf2)
        return false;
    const uint8_t m = data[4];
    if (m != static_cast<uint8_t>(FractalModel::AxeFxIII) &&
        m != static_cast<uint8_t>(FractalModel::FM3) &&
        m != static_cast<uint8_t>(FractalModel::FM9))
        return false;
    if (outModel != nullptr)
        *outModel = static_cast<FractalModel>(m);
    return true;
}

std::optional<PresetNameReply> FractalSysex::parsePresetName(const uint8_t* data, size_t size) {
    if (!isFractalFrame(data, size) || data[5] != 0x0D || size < 11)
        return std::nullopt;
    PresetNameReply reply;
    reply.slot = unpack14(data[6], data[7]);
    std::string raw;
    const size_t end = size - 2; // exclude checksum + F7
    for (size_t i = 8; i < end; ++i) {
        if (data[i] == 0) break;
        if (data[i] >= 0x20 && data[i] <= 0x7E)
            raw.push_back(static_cast<char>(data[i]));
    }
    reply.name = juce::String(raw).trim();
    return reply;
}

std::optional<int> FractalSysex::parseActiveScene(const uint8_t* data, size_t size) {
    if (!isFractalFrame(data, size) || data[5] != 0x0C || size < 9)
        return std::nullopt;
    return juce::jlimit(0, 7, static_cast<int>(data[6] & 0x7F));
}

std::optional<SceneNameReply> FractalSysex::parseSceneName(const uint8_t* data, size_t size) {
    if (!isFractalFrame(data, size) || data[5] != 0x0E || size < 10)
        return std::nullopt;
    SceneNameReply reply;
    reply.sceneIndex = juce::jlimit(0, 7, static_cast<int>(data[6] & 0x7F));
    std::string raw;
    const size_t end = size - 2;
    for (size_t i = 7; i < end; ++i) {
        if (data[i] == 0) break;
        if (data[i] >= 0x20 && data[i] <= 0x7E)
            raw.push_back(static_cast<char>(data[i]));
    }
    reply.name = juce::String(raw).trim();
    return reply;
}

std::optional<int> FractalSysex::parseTempo(const uint8_t* data, size_t size) {
    if (!isFractalFrame(data, size) || data[5] != 0x14 || size < 10)
        return std::nullopt;
    return juce::jlimit(30, 250, unpack14(data[6], data[7]));
}

std::vector<BlockStatusEntry> FractalSysex::parseStatusDump(const uint8_t* data, size_t size) {
    std::vector<BlockStatusEntry> entries;
    if (!isFractalFrame(data, size) || data[5] != 0x13 || size < 11)
        return entries;
    const size_t end = size - 2;
    for (size_t i = 6; i + 2 < end; i += 3) {
        BlockStatusEntry e;
        e.blockID = unpack14(data[i], data[i + 1]);
        const uint8_t status = data[i + 2];
        e.isBypassed = (status & 0x01) != 0;
        e.channelIndex = juce::jmin(3, static_cast<int>((status >> 1) & 0x07));
        entries.push_back(e);
    }
    return entries;
}

std::optional<ParamDisplayReply> FractalSysex::parseParamDisplay(const uint8_t* data, size_t size) {
    if (!isFractalFrame(data, size) || data[5] != 0x01 || size < 20 || data[6] != 0x10)
        return std::nullopt;
    ParamDisplayReply r;
    r.blockID = unpack14(data[8], data[9]);
    r.paramID = unpack14(data[10], data[11]);
    r.value = unpackFloat(data + 12, size - 14);
    const size_t textOffset = 17;
    if (size > textOffset + 2)
        r.displayText = unpackPacked7BitString(data + textOffset, size - textOffset - 2);
    return r;
}

static uint32_t readBits32(const uint8_t* message, size_t size, int startBit) {
    uint32_t result = 0;
    for (int i = 0; i < 32; ++i) {
        const int bitPos = startBit + i;
        const size_t byteIndex = static_cast<size_t>(bitPos / 7);
        const int bitInByte = 6 - (bitPos % 7);
        if (byteIndex >= size) return 0;
        const uint32_t bit = static_cast<uint32_t>((message[byteIndex] >> bitInByte) & 0x01);
        result = (result << 1) | bit;
    }
    return result;
}

RawGridLayout FractalSysex::parseGridLayout(const uint8_t* data, size_t size) {
    RawGridLayout layout;
    if (data == nullptr || size < 755)
        return layout;

    for (int column = 0; column < 14; ++column) {
        for (int row = 0; row < 6; ++row) {
            const int bitBase = 2571 + (column * 6 + row) * 32;
            const uint32_t word = readBits32(data, size, bitBase);
            if (word == 0) continue;

            const int blockID = static_cast<int>((word >> 16) & 0xFFFF);
            const int incomingMask = static_cast<int>(word & 0x3F);

            if (blockID > 0 && !(blockID >= 1 && blockID <= 36) && blockID < 1024) {
                RawGridBlock b;
                b.column = column;
                b.row = row;
                b.blockID = blockID;
                b.incomingRowMask = incomingMask;
                layout.blocks.push_back(b);
            }

            if (column > 0 && incomingMask != 0) {
                for (int srcRow = 0; srcRow < 6; ++srcRow) {
                    if ((incomingMask & (1 << srcRow)) != 0) {
                        layout.cables.push_back({ column - 1, srcRow, column, row });
                    }
                }
            }
        }
    }
    return layout;
}

std::vector<std::vector<uint8_t>> FractalSysex::splitSyxBlob(const juce::MemoryBlock& blob) {
    std::vector<std::vector<uint8_t>> frames;
    const auto* bytes = static_cast<const uint8_t*>(blob.getData());
    const size_t n = blob.getSize();
    size_t i = 0;
    while (i < n) {
        if (bytes[i] == 0xF0) {
            size_t start = i;
            ++i;
            while (i < n && bytes[i] != 0xF7)
                ++i;
            if (i < n && bytes[i] == 0xF7) {
                frames.emplace_back(bytes + start, bytes + i + 1);
                ++i;
            }
        } else {
            ++i;
        }
    }
    return frames;
}

juce::MemoryBlock FractalSysex::joinSyxFrames(const std::vector<std::vector<uint8_t>>& frames) {
    juce::MemoryBlock out;
    for (const auto& f : frames)
        out.append(f.data(), f.size());
    return out;
}

std::optional<FractalModel> FractalSysex::detectModelFromSyx(const juce::MemoryBlock& blob) {
    auto frames = splitSyxBlob(blob);
    for (const auto& f : frames) {
        FractalModel m = FractalModel::AxeFxIII;
        if (isFractalFrame(f.data(), f.size(), &m))
            return m;
    }
    return std::nullopt;
}

BlockCategory FractalSysex::categoryForBlockID(int id) {
    if (id >= 37 && id <= 41) return BlockCategory::Input;
    if (id >= 42 && id <= 45) return BlockCategory::Output;
    if ((id >= 58 && id <= 61) || (id >= 206 && id <= 209)) return BlockCategory::Amp;
    if ((id >= 62 && id <= 65) || (id >= 195 && id <= 198)) return BlockCategory::Cab;
    if ((id >= 118 && id <= 121) || (id >= 202 && id <= 205)) return BlockCategory::Drive;
    if ((id >= 70 && id <= 77) || (id >= 138 && id <= 141) || (id >= 158 && id <= 161) || (id >= 178 && id <= 181)) return BlockCategory::Delay;
    if (id >= 66 && id <= 69) return BlockCategory::Reverb;
    if ((id >= 46 && id <= 49) || (id >= 154 && id <= 157)) return BlockCategory::Comp;
    if ((id >= 78 && id <= 109) || (id >= 122 && id <= 125) || (id >= 130 && id <= 137) || (id >= 150 && id <= 153) || (id >= 162 && id <= 165)) return BlockCategory::Mod;
    if (id >= 110 && id <= 113) return BlockCategory::Pitch;
    if ((id >= 50 && id <= 57) || (id >= 114 && id <= 117) || (id >= 142 && id <= 145) || (id >= 170 && id <= 177)) return BlockCategory::EQ;
    if ((id >= 146 && id <= 149) || (id >= 126 && id <= 129) || (id >= 166 && id <= 169) || (id >= 191 && id <= 194)) return BlockCategory::Gate;
    return BlockCategory::Other;
}

juce::String FractalSysex::shortLabelForBlockID(int id) {
    if (id >= 37 && id <= 40) return "IN " + juce::String(id - 36);
    if (id == 41) return "IN USB";
    if (id >= 42 && id <= 45) return "OUT " + juce::String(id - 41);
    if (id >= 58 && id <= 61) return "AMP " + juce::String(id - 57);
    if (id >= 62 && id <= 65) return "CAB " + juce::String(id - 61);
    if (id >= 118 && id <= 121) return "DRV " + juce::String(id - 117);
    if (id >= 70 && id <= 73) return "DLY " + juce::String(id - 69);
    if (id >= 74 && id <= 77) return "MDLY " + juce::String(id - 73);
    if (id >= 178 && id <= 181) return "PLEX " + juce::String(id - 177);
    if (id >= 66 && id <= 69) return "REV " + juce::String(id - 65);
    if (id >= 46 && id <= 49) return "CMP " + juce::String(id - 45);
    if (id >= 50 && id <= 53) return "GEQ " + juce::String(id - 49);
    if (id >= 54 && id <= 57) return "PEQ " + juce::String(id - 53);
    if (id >= 114 && id <= 117) return "FIL " + juce::String(id - 113);
    if (id >= 146 && id <= 149) return "GATE " + juce::String(id - 145);
    if (id >= 78 && id <= 79) return "CHO " + juce::String(id - 77);
    if (id >= 82 && id <= 83) return "FLG " + juce::String(id - 81);
    if (id >= 90 && id <= 91) return "PHA " + juce::String(id - 89);
    if (id >= 94 && id <= 95) return "WAH " + juce::String(id - 93);
    if (id >= 106 && id <= 107) return "TRM " + juce::String(id - 105);
    if (id >= 110 && id <= 113) return "PIT " + juce::String(id - 109);
    if (id >= 126 && id <= 129) return "MIX " + juce::String(id - 125);
    if (id >= 166 && id <= 167) return "LOOP";
    return "BLK " + juce::String(id);
}

bool FractalSysex::isFurnitureBlock(int id) {
    return (id >= 37 && id <= 45) || (id >= 182 && id <= 190) || id == 256 || (id >= 1 && id <= 36);
}

} // namespace axerecall
