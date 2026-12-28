#include "FractalMidiEngine.h"

namespace axerecall {

namespace {
struct DemoPresetDef {
    int slot;
    const char* name;
    int tempo;
    const char* ampModel;
    const char* cabModel;
    std::array<const char*, 8> scenes;
    std::vector<std::tuple<int, int, int, bool, int>> blocks; // col, row, blockID, bypassed, ch
};

const std::vector<DemoPresetDef>& getDemoPresets() {
    static const std::vector<DemoPresetDef> presets = {
        {
            42, "BRIT 800 STUDIO LEAD", 124, "Brit 800 #34", "4x12 Greenback 25W",
            { "Clean Intro", "Crunch Rhythm", "Lead Boost", "Ambient Swell", "Tight Riff", "Solo Wet", "Dry Rhythm", "Bypass" },
            {
                { 0, 2, 37, false, 0 },  // IN 1
                { 1, 2, 46, false, 0 },  // COMP 1
                { 2, 2, 118, false, 0 }, // DRV 1
                { 4, 2, 58, false, 1 },  // AMP 1 (Ch B)
                { 5, 2, 62, false, 0 },  // CAB 1 (Ch A)
                { 7, 2, 50, true, 0 },   // GEQ 1 (bypassed)
                { 8, 2, 70, false, 0 },  // DLY 1
                { 9, 2, 66, false, 0 },  // REV 1
                { 11, 2, 42, false, 0 }  // OUT 1
            }
        },
        {
            108, "65 DELUXE EDGE CLEAN", 96, "65 Bassguy Normal", "2x12 Double Verb",
            { "Sparkle Clean", "Edge Breakup", "Tremolo Verse", "Slapback", "Thick Lead", "Shimmer", "Dry DI", "Muted" },
            {
                { 0, 2, 37, false, 0 },
                { 2, 2, 46, false, 0 },
                { 3, 2, 118, true, 0 },
                { 5, 2, 58, false, 0 },
                { 6, 2, 62, false, 0 },
                { 8, 2, 106, false, 0 }, // TRM 1
                { 9, 2, 66, false, 0 },
                { 11, 2, 42, false, 0 }
            }
        },
        {
            215, "RECTO MODERN WALL", 140, "Recto1 Red Modern", "4x12 Recto Straight",
            { "Tight Djent", "Big Chorus", "Lead Dual Dly", "Clean Piezo", "Half-Time", "Octave Riff", "Dry Quad", "Gate Tight" },
            {
                { 0, 2, 37, false, 0 },
                { 1, 2, 146, false, 0 }, // GATE 1
                { 2, 2, 118, false, 2 }, // DRV 1 (Ch C)
                { 4, 2, 58, false, 2 },  // AMP 1 (Ch C)
                { 5, 2, 62, false, 1 },  // CAB 1 (Ch B)
                { 7, 2, 54, false, 0 },  // PEQ 1
                { 8, 2, 70, true, 0 },   // DLY 1
                { 9, 2, 66, false, 0 },  // REV 1
                { 11, 2, 42, false, 0 }
            }
        }
    };
    return presets;
}

bool matchesFractalPort(const juce::String& name) {
    return name.containsIgnoreCase("Axe-Fx") ||
           name.containsIgnoreCase("Axe-FX") ||
           name.containsIgnoreCase("FM9") ||
           name.containsIgnoreCase("FM3") ||
           name.containsIgnoreCase("Fractal");
}

FractalModel inferModelFromPortName(const juce::String& name) {
    if (name.containsIgnoreCase("FM9")) return FractalModel::FM9;
    if (name.containsIgnoreCase("FM3")) return FractalModel::FM3;
    return FractalModel::AxeFxIII;
}
} // namespace

FractalMidiEngine::FractalMidiEngine() {
    refreshDevices();
    startTimerHz(40); // 25ms tick for smooth paced SysEx & transfer progress
}

FractalMidiEngine::~FractalMidiEngine() {
    stopTimer();
    std::lock_guard<std::mutex> lock(mutex_);
    if (midiIn_) midiIn_->stop();
    midiIn_.reset();
    midiOut_.reset();
}

juce::StringArray FractalMidiEngine::getAvailableInputPorts() const {
    juce::StringArray out;
    for (const auto& d : juce::MidiInput::getAvailableDevices())
        out.add(d.name);
    return out;
}

juce::StringArray FractalMidiEngine::getAvailableOutputPorts() const {
    juce::StringArray out;
    for (const auto& d : juce::MidiOutput::getAvailableDevices())
        out.add(d.name);
    return out;
}

void FractalMidiEngine::refreshDevices() {
    bool changed = false;
    bool shouldPoll = false;

    {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto inputs = juce::MidiInput::getAvailableDevices();
        const auto outputs = juce::MidiOutput::getAvailableDevices();

        juce::MidiDeviceInfo chosenIn, chosenOut;
        auto findMatch = [](const juce::Array<juce::MidiDeviceInfo>& list, const juce::String& preferred) -> juce::MidiDeviceInfo {
            if (preferred.isNotEmpty()) {
                for (const auto& d : list)
                    if (d.name == preferred) return d;
            }
            for (const auto& d : list)
                if (matchesFractalPort(d.name)) return d;
            return {};
        };

        chosenIn = findMatch(inputs, selectedInName_);
        chosenOut = findMatch(outputs, selectedOutName_);

        const bool foundBoth = chosenIn.identifier.isNotEmpty() && chosenOut.identifier.isNotEmpty();

        if (foundBoth) {
            const bool needReopen = !state_.isConnected || state_.portName != chosenOut.name;
            if (needReopen) {
                if (midiIn_) midiIn_->stop();
                midiIn_ = juce::MidiInput::openDevice(chosenIn.identifier, this);
                midiOut_ = juce::MidiOutput::openDevice(chosenOut.identifier);
                if (midiIn_ && midiOut_) {
                    midiIn_->start();
                    state_.isConnected = true;
                    state_.isDemoMode = false;
                    state_.portName = chosenOut.name;
                    state_.model = inferModelFromPortName(chosenOut.name);
                    state_.statusMessage = "Connected to " + chosenOut.name;
                    changed = true;
                    shouldPoll = true;
                }
            }
        } else {
            if (state_.isConnected) {
                if (midiIn_) midiIn_->stop();
                midiIn_.reset();
                midiOut_.reset();
                state_.isConnected = false;
                state_.portName.clear();
                changed = true;
            }
            if (!state_.isDemoMode) {
                state_.isDemoMode = true;
                loadDemoPreset(demoPresetIndex_);
                state_.statusMessage = "Studio Demo Mode — Connect Axe-Fx III / FM9 / FM3 via USB";
                changed = true;
            }
        }
    }

    if (shouldPoll)
        pollCurrentPreset();
    if (changed)
        notifyChanged();
}

void FractalMidiEngine::selectPorts(const juce::String& inputName, const juce::String& outputName) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        selectedInName_ = inputName;
        selectedOutName_ = outputName;
        state_.isConnected = false; // force reopen
    }
    refreshDevices();
}

void FractalMidiEngine::setManualModel(FractalModel model) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        state_.model = model;
    }
    notifyChanged();
}

void FractalMidiEngine::setDemoMode(bool enabled) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (enabled) {
            if (midiIn_) midiIn_->stop();
            midiIn_.reset();
            midiOut_.reset();
            state_.isConnected = false;
            state_.isDemoMode = true;
            loadDemoPreset(demoPresetIndex_);
            state_.statusMessage = "Studio Demo Mode Active";
        } else {
            state_.isDemoMode = false;
        }
    }
    if (!enabled)
        refreshDevices();
    else
        notifyChanged();
}

LiveHardwareState FractalMidiEngine::getLiveState() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return state_;
}

void FractalMidiEngine::pollCurrentPreset() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!state_.isConnected) return;
    const auto m = state_.model;
    enqueueSysex(FractalSysex::queryPresetName(m), true);
    enqueueSysex(FractalSysex::queryScene(m), true);
    enqueueSysex(FractalSysex::queryTempo(m), false);
    enqueueSysex(FractalSysex::queryGrid(m), false);
    enqueueSysex(FractalSysex::queryStatusDump(m), false);
    for (int s = 0; s < 8; ++s)
        enqueueSysex(FractalSysex::querySceneName(m, s), false);
    // Query Amp 1 (58, 0) & Cab 1 (62, 85) display text safely using 0x01 0x10
    enqueueSysex(FractalSysex::parameterGetDisplay(m, 58, 0), false);
    enqueueSysex(FractalSysex::parameterGetDisplay(m, 62, 85), false);
}

void FractalMidiEngine::selectScene(int sceneIndex) {
    const int clamped = juce::jlimit(0, 7, sceneIndex);
    {
        std::lock_guard<std::mutex> lock(mutex_);
        state_.activeScene = clamped;
        if (state_.isConnected) {
            enqueueSysex(FractalSysex::setScene(state_.model, clamped), true);
            enqueueSysex(FractalSysex::queryStatusDump(state_.model), false);
        }
    }
    notifyChanged();
}

void FractalMidiEngine::recallPresetSlot(int slot, int sceneIndex, int tempoBpm) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (state_.isDemoMode || !state_.isConnected) {
            const auto& presets = getDemoPresets();
            for (size_t i = 0; i < presets.size(); ++i) {
                if (presets[i].slot == slot) {
                    demoPresetIndex_ = static_cast<int>(i);
                    loadDemoPreset(demoPresetIndex_);
                    break;
                }
            }
            state_.presetSlot = slot;
            state_.activeScene = juce::jlimit(0, 7, sceneIndex);
            if (tempoBpm >= 30 && tempoBpm <= 250)
                state_.tempoBpm = tempoBpm;
            state_.statusMessage = "Recalled #" + juce::String(slot).paddedLeft('0', 3) + " · Scene " + juce::String(state_.activeScene + 1);
        } else if (midiOut_) {
            const int clampedSlot = juce::jlimit(0, fractalMaxSlots(state_.model) - 1, slot);
            const int bank = clampedSlot / 128;
            const int program = clampedSlot % 128;
            // Bank Select MSB (CC 0) + Program Change
            midiOut_->sendMessageNow(juce::MidiMessage::controllerEvent(1, 0, bank));
            midiOut_->sendMessageNow(juce::MidiMessage::programChange(1, program));
            state_.presetSlot = clampedSlot;
            if (sceneIndex >= 0 && sceneIndex < 8)
                enqueueSysex(FractalSysex::setScene(state_.model, sceneIndex), true);
            if (tempoBpm >= 30 && tempoBpm <= 250)
                enqueueSysex(FractalSysex::setTempo(state_.model, tempoBpm), false);
            state_.statusMessage = "Recalled slot #" + juce::String(clampedSlot).paddedLeft('0', 3);
        }
    }
    if (state_.isConnected)
        pollCurrentPreset();
    notifyChanged();
}

void FractalMidiEngine::requestFullSyxCapture(std::function<void(bool, const juce::MemoryBlock&, const juce::String&)> callback) {
    bool isDemo = false;
    FractalModel model = FractalModel::AxeFxIII;
    juce::String demoName;
    int demoSlot = 0;

    {
        std::lock_guard<std::mutex> lock(mutex_);
        isDemo = state_.isDemoMode || !state_.isConnected;
        model = state_.model;
        demoName = state_.presetName;
        demoSlot = state_.presetSlot;

        if (!isDemo) {
            capturingSyx_ = true;
            captureStartSec_ = juce::Time::getMillisecondCounterHiRes() * 0.001;
            capturedFrames_.clear();
            captureCallback_ = std::move(callback);
            state_.isCapturingSyx = true;
            state_.syxFramesCaptured = 0;
            state_.statusMessage = "Capturing full preset .syx from " + fractalModelName(model) + "...";
            enqueueSysex(FractalSysex::requestEditBufferDump(model), true);
        }
    }

    if (isDemo) {
        // Synthesize a valid multi-frame Fractal .syx placeholder so the user can test export/import/embed offline
        std::vector<std::vector<uint8_t>> synthFrames;
        auto [sLo, sHi] = FractalSysex::pack14(demoSlot);
        synthFrames.push_back(FractalSysex::encode(model, 0x77, { sLo, sHi, 0x00, 0x01 }));
        std::vector<uint8_t> namePayload;
        for (int i = 0; i < demoName.length() && i < 32; ++i)
            namePayload.push_back(static_cast<uint8_t>(demoName[i] & 0x7F));
        synthFrames.push_back(FractalSysex::encode(model, 0x78, namePayload));
        synthFrames.push_back(FractalSysex::encode(model, 0x79, { 0x00 }));
        auto blob = FractalSysex::joinSyxFrames(synthFrames);
        if (callback)
            callback(true, blob, "Captured Demo Preset (.syx simulated)");
    }

    notifyChanged();
}

void FractalMidiEngine::restoreSyxToEditBuffer(const juce::MemoryBlock& syxData, int targetScene, int targetTempo,
                                               std::function<void(bool, const juce::String&)> callback) {
    auto frames = FractalSysex::splitSyxBlob(syxData);
    if (frames.empty()) {
        if (callback) callback(false, "No valid SysEx frames in snapshot");
        return;
    }

    bool isDemo = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        isDemo = state_.isDemoMode || !state_.isConnected;
        if (isDemo) {
            state_.activeScene = juce::jlimit(0, 7, targetScene);
            if (targetTempo >= 30 && targetTempo <= 250)
                state_.tempoBpm = targetTempo;
            state_.statusMessage = "Restored .syx to Demo Edit Buffer (" + juce::String(frames.size()) + " frames)";
        } else {
            bulkTxQueue_.clear();
            for (auto& f : frames)
                bulkTxQueue_.push_back(std::move(f));
            bulkTxTotal_ = static_cast<int>(bulkTxQueue_.size());
            bulkTargetScene_ = targetScene;
            bulkTargetTempo_ = targetTempo;
            bulkTxCallback_ = std::move(callback);
            state_.isRestoringSyx = true;
            state_.transferProgress = 0.0f;
            state_.statusMessage = "Restoring .syx to Edit Buffer...";
        }
    }

    if (isDemo && callback)
        callback(true, "Restored to Demo Edit Buffer");
    notifyChanged();
}

void FractalMidiEngine::storeToHardwareSlot(int slot, const juce::String& optionalNewName) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        const int clamped = juce::jlimit(0, fractalMaxSlots(state_.model) - 1, slot);
        if (state_.isDemoMode || !state_.isConnected) {
            state_.presetSlot = clamped;
            if (optionalNewName.isNotEmpty())
                state_.presetName = optionalNewName;
            state_.statusMessage = "Stored to Demo Slot #" + juce::String(clamped).paddedLeft('0', 3);
        } else {
            if (optionalNewName.isNotEmpty())
                enqueueSysex(FractalSysex::setPresetName(state_.model, clamped, optionalNewName), true);
            storeArmed_ = true;
            enqueueStoreSysex(FractalSysex::storePreset(state_.model, clamped));
            state_.statusMessage = "Stored Edit Buffer to Slot #" + juce::String(clamped).paddedLeft('0', 3);
        }
    }
    notifyChanged();
}

void FractalMidiEngine::demoStepPreset(int delta) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!state_.isDemoMode) return;
        const int count = static_cast<int>(getDemoPresets().size());
        demoPresetIndex_ = (demoPresetIndex_ + delta + count) % count;
        loadDemoPreset(demoPresetIndex_);
    }
    notifyChanged();
}

void FractalMidiEngine::loadDemoPreset(int index) {
    const auto& presets = getDemoPresets();
    const auto& p = presets[static_cast<size_t>(juce::jlimit(0, static_cast<int>(presets.size()) - 1, index))];
    state_.presetSlot = p.slot;
    state_.presetName = p.name;
    state_.activeScene = 1;
    state_.tempoBpm = p.tempo;
    state_.primaryAmpModel = p.ampModel;
    state_.primaryCabModel = p.cabModel;
    for (size_t i = 0; i < 8; ++i)
        state_.sceneNames[i] = p.scenes[i];

    state_.grid.blocks.clear();
    state_.grid.cables.clear();
    for (const auto& [col, row, bid, byp, ch] : p.blocks) {
        RawGridBlock b;
        b.column = col;
        b.row = row;
        b.blockID = bid;
        b.bypassed = byp;
        b.channelIndex = ch;
        if (FractalSysex::isAmpBlock(bid)) b.modelDisplayName = p.ampModel;
        if (FractalSysex::isCabBlock(bid)) b.modelDisplayName = p.cabModel;
        state_.grid.blocks.push_back(b);
    }
}

void FractalMidiEngine::enqueueSysex(const std::vector<uint8_t>& frame, bool highPriority) {
    if (highPriority)
        highQueue_.push_back(frame);
    else
        normalQueue_.push_back(frame);
}

void FractalMidiEngine::enqueueStoreSysex(const std::vector<uint8_t>& frame) {
    if (!storeArmed_) return;
    highQueue_.push_back(frame);
    storeArmed_ = false;
}

void FractalMidiEngine::sendRawNow(const std::vector<uint8_t>& frame) {
    if (!midiOut_ || frame.empty()) return;
    midiOut_->sendMessageNow(juce::MidiMessage(frame.data(), static_cast<int>(frame.size())));
}

void FractalMidiEngine::handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage& message) {
    if (!message.isSysEx()) return;
    const auto* raw = message.getRawData();
    const auto size = static_cast<size_t>(message.getRawDataSize());
    processSysexFrame(raw, size);
}

void FractalMidiEngine::processSysexFrame(const uint8_t* data, size_t size) {
    bool changed = false;
    std::function<void(bool, const juce::MemoryBlock&, const juce::String&)> finishedCaptureCb;
    juce::MemoryBlock finishedBlob;
    juce::String finishedMsg;

    {
        std::lock_guard<std::mutex> lock(mutex_);
        FractalModel detectedModel = state_.model;
        if (!FractalSysex::isFractalFrame(data, size, &detectedModel))
            return;

        if (state_.model != detectedModel) {
            state_.model = detectedModel;
            changed = true;
        }

        const uint8_t opcode = data[5];

        // Full preset dump frames: 0x77 (header), 0x78 (data), 0x79 (end)
        if (capturingSyx_ && (opcode == 0x77 || opcode == 0x78 || opcode == 0x79)) {
            capturedFrames_.emplace_back(data, data + size);
            state_.syxFramesCaptured = static_cast<int>(capturedFrames_.size());
            changed = true;

            if (opcode == 0x79) {
                capturingSyx_ = false;
                state_.isCapturingSyx = false;
                finishedBlob = FractalSysex::joinSyxFrames(capturedFrames_);
                finishedMsg = "Captured full .syx (" + juce::String(capturedFrames_.size()) + " frames, "
                              + juce::String(finishedBlob.getSize()) + " bytes)";
                state_.statusMessage = finishedMsg;
                finishedCaptureCb = std::move(captureCallback_);
                capturedFrames_.clear();
            }
        } else if (auto preset = FractalSysex::parsePresetName(data, size)) {
            state_.presetSlot = preset->slot;
            state_.presetName = preset->name;
            changed = true;
        } else if (auto scene = FractalSysex::parseActiveScene(data, size)) {
            state_.activeScene = *scene;
            changed = true;
        } else if (auto sceneName = FractalSysex::parseSceneName(data, size)) {
            state_.sceneNames[static_cast<size_t>(sceneName->sceneIndex)] = sceneName->name;
            changed = true;
        } else if (auto bpm = FractalSysex::parseTempo(data, size)) {
            state_.tempoBpm = *bpm;
            changed = true;
        } else if (opcode == 0x13) {
            const auto statuses = FractalSysex::parseStatusDump(data, size);
            for (const auto& s : statuses) {
                for (auto& b : state_.grid.blocks) {
                    if (b.blockID == s.blockID) {
                        b.bypassed = s.isBypassed;
                        b.channelIndex = s.channelIndex;
                    }
                }
            }
            changed = true;
        } else if (opcode == 0x01 && size >= 755 && data[6] == 0x2E) {
            state_.grid = FractalSysex::parseGridLayout(data, size);
            changed = true;
        } else if (auto param = FractalSysex::parseParamDisplay(data, size)) {
            if (FractalSysex::isAmpBlock(param->blockID) && param->paramID == 0 && param->displayText.isNotEmpty()) {
                state_.primaryAmpModel = param->displayText;
                for (auto& b : state_.grid.blocks)
                    if (b.blockID == param->blockID) b.modelDisplayName = param->displayText;
                changed = true;
            } else if (FractalSysex::isCabBlock(param->blockID) && param->paramID == 85 && param->displayText.isNotEmpty()) {
                state_.primaryCabModel = param->displayText;
                for (auto& b : state_.grid.blocks)
                    if (b.blockID == param->blockID) b.modelDisplayName = param->displayText;
                changed = true;
            }
        }
    }

    if (finishedCaptureCb) {
        juce::MessageManager::callAsync([cb = std::move(finishedCaptureCb), blob = std::move(finishedBlob), msg = std::move(finishedMsg)]() {
            cb(true, blob, msg);
        });
    }
    if (changed)
        notifyChanged();
}

void FractalMidiEngine::timerCallback() {
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;

    // Periodic USB MIDI hot-plug scan every 3 seconds
    if (now - lastDeviceScanSec_ > 3.0) {
        lastDeviceScanSec_ = now;
        refreshDevices();
    }

    std::function<void(bool, const juce::MemoryBlock&, const juce::String&)> timeoutCaptureCb;
    std::function<void(bool, const juce::String&)> finishedRestoreCb;
    bool notify = false;

    {
        std::lock_guard<std::mutex> lock(mutex_);

        // Check capture timeout (6 seconds)
        if (capturingSyx_ && (now - captureStartSec_) > 6.0) {
            capturingSyx_ = false;
            state_.isCapturingSyx = false;
            state_.statusMessage = "Syx capture timed out — saved live snapshot metadata";
            timeoutCaptureCb = std::move(captureCallback_);
            capturedFrames_.clear();
            notify = true;
        }

        // Pump bulk .syx restore (25ms pacing — fast & safe for USB MIDI)
        if (!bulkTxQueue_.empty() && state_.isConnected) {
            auto frame = std::move(bulkTxQueue_.front());
            bulkTxQueue_.pop_front();
            sendRawNow(frame);
            const int sent = bulkTxTotal_ - static_cast<int>(bulkTxQueue_.size());
            state_.transferProgress = bulkTxTotal_ > 0 ? static_cast<float>(sent) / static_cast<float>(bulkTxTotal_) : 1.0f;
            notify = true;

            if (bulkTxQueue_.empty()) {
                state_.isRestoringSyx = false;
                state_.transferProgress = 1.0f;
                state_.statusMessage = "Restored .syx to Edit Buffer";
                if (bulkTargetScene_ >= 0 && bulkTargetScene_ < 8)
                    enqueueSysex(FractalSysex::setScene(state_.model, bulkTargetScene_), true);
                if (bulkTargetTempo_ >= 30 && bulkTargetTempo_ <= 250)
                    enqueueSysex(FractalSysex::setTempo(state_.model, bulkTargetTempo_), false);
                finishedRestoreCb = std::move(bulkTxCallback_);
            }
        } else if (state_.isConnected && (now - lastSendTimeSec_) >= 0.065) {
            // Normal paced SysEx queue (65ms minimum interval)
            if (!highQueue_.empty()) {
                auto frame = std::move(highQueue_.front());
                highQueue_.pop_front();
                sendRawNow(frame);
                lastSendTimeSec_ = now;
            } else if (!normalQueue_.empty()) {
                auto frame = std::move(normalQueue_.front());
                normalQueue_.pop_front();
                sendRawNow(frame);
                lastSendTimeSec_ = now;
            }
        }

        // Light periodic hardware sync poll every 4 seconds when idle
        if (state_.isConnected && !capturingSyx_ && bulkTxQueue_.empty() &&
            highQueue_.empty() && normalQueue_.empty() && (now - lastPollTimeSec_) > 4.0) {
            lastPollTimeSec_ = now;
            enqueueSysex(FractalSysex::queryPresetName(state_.model), false);
            enqueueSysex(FractalSysex::queryScene(state_.model), false);
        }
    }

    if (timeoutCaptureCb)
        timeoutCaptureCb(false, {}, "Timeout receiving .syx dump (live metadata captured)");
    if (finishedRestoreCb) {
        finishedRestoreCb(true, "Preset restored to Fractal Edit Buffer");
        pollCurrentPreset();
    }
    if (notify)
        notifyChanged();
}

void FractalMidiEngine::notifyChanged() {
    if (!onStateChanged) return;
    juce::MessageManager::callAsync([cb = onStateChanged]() {
        if (cb) cb();
    });
}

} // namespace axerecall
