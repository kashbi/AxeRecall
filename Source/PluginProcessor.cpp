#include "PluginProcessor.h"
#include "Model/DawContextDetector.h"
#include "PluginEditor.h"
#include <cmath>

AxeRecallAudioProcessor::AxeRecallAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)) {
    trackSnapshot_.id = juce::Uuid().toString();
    trackSnapshot_.projectName = vault_.getLastProjectName();
    trackSnapshot_.trackName = "Guitar Track";
    refreshDawContext(false);
}

AxeRecallAudioProcessor::~AxeRecallAudioProcessor() = default;

void AxeRecallAudioProcessor::prepareToPlay(double, int) {}
void AxeRecallAudioProcessor::releaseResources() {}

bool AxeRecallAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    const auto mainOut = layouts.getMainOutputChannelSet();
    const auto mainIn  = layouts.getMainInputChannelSet();
    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;
    return mainIn == mainOut;
}

void AxeRecallAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;

    // Zero-latency transparent audio pass-through + subtle peak level meter
    float peak = 0.0f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        peak = juce::jmax(peak, buffer.getMagnitude(ch, 0, buffer.getNumSamples()));

    const float db = peak > 1.0e-5f ? 20.0f * std::log10(peak) : -60.0f;
    const float prev = inputPeakDb_.load(std::memory_order_relaxed);
    const float smoothed = db > prev ? db : (prev * 0.88f + db * 0.12f);
    inputPeakDb_.store(juce::jlimit(-60.0f, 0.0f, smoothed), std::memory_order_relaxed);
}

juce::AudioProcessorEditor* AxeRecallAudioProcessor::createEditor() {
    return new AxeRecallAudioProcessorEditor(*this);
}

void AxeRecallAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
    juce::var root(new juce::DynamicObject());
    auto* obj = root.getDynamicObject();
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        obj->setProperty("snapshot", trackSnapshot_.toVar(true));
        obj->setProperty("autoRecallOnLoad", autoRecallOnLoad_);
        obj->setProperty("userEditedTrackName", userEditedTrackName_);
    }
    const auto json = juce::JSON::toString(root, false);
    destData.replaceAll(json.toRawUTF8(), json.getNumBytesAsUTF8());
}

void AxeRecallAudioProcessor::setStateInformation(const void* data, int sizeInBytes) {
    if (data == nullptr || sizeInBytes <= 0) return;
    const auto text = juce::String::fromUTF8(static_cast<const char*>(data), sizeInBytes);
    const auto parsed = juce::JSON::parse(text);
    auto* obj = parsed.getDynamicObject();
    if (obj == nullptr) return;

    bool shouldAutoRecall = false;
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        if (obj->hasProperty("snapshot"))
            trackSnapshot_ = axerecall::PresetSnapshot::fromVar(obj->getProperty("snapshot"));
        autoRecallOnLoad_ = static_cast<bool>(obj->getProperty("autoRecallOnLoad"));
        userEditedTrackName_ = static_cast<bool>(obj->getProperty("userEditedTrackName"));
        shouldAutoRecall = autoRecallOnLoad_ && trackSnapshot_.hasCapturedPreset();
    }

    notifySnapshotChanged();
    if (shouldAutoRecall)
        recallToHardware();
}

void AxeRecallAudioProcessor::updateTrackProperties(const TrackProperties& properties) {
    bool changed = false;
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        if (properties.name.has_value() && properties.name->isNotEmpty()) {
            dawTrackName_ = *properties.name;
            if (!userEditedTrackName_) {
                trackSnapshot_.trackName = dawTrackName_;
                changed = true;
            }
        }
        if (properties.colourARGB.has_value()) {
            const juce::Colour c(*properties.colourARGB);
            if (!c.isTransparent()) {
                dawTrackColour_ = c;
                changed = true;
            }
        }
    }
    if (changed)
        notifySnapshotChanged();
}

axerecall::PresetSnapshot AxeRecallAudioProcessor::getTrackSnapshot() const {
    std::lock_guard<std::mutex> lock(stateMutex_);
    return trackSnapshot_;
}

void AxeRecallAudioProcessor::updateMetadata(const juce::String& projectName,
                                             const juce::String& trackName,
                                             const juce::String& guitarName,
                                             const juce::String& pickupPosition,
                                             const juce::String& tuning,
                                             const juce::String& notes) {
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        trackSnapshot_.projectName = projectName.trim().isEmpty() ? "Untitled Session" : projectName.trim();
        const auto trimmedTrack = trackName.trim();
        if (trimmedTrack != trackSnapshot_.trackName && trimmedTrack != dawTrackName_)
            userEditedTrackName_ = true;
        trackSnapshot_.trackName = trimmedTrack.isEmpty() ? "Guitar Track" : trimmedTrack;
        trackSnapshot_.guitarName = guitarName.trim().isEmpty() ? "Guitar" : guitarName.trim();
        trackSnapshot_.pickupPosition = pickupPosition.trim();
        trackSnapshot_.tuning = tuning.trim();
        trackSnapshot_.notes = notes;
    }
    vault_.setLastProjectName(projectName);
    vault_.addCustomGuitar(guitarName);
    notifySnapshotChanged();
}

void AxeRecallAudioProcessor::setAutoRecallOnLoad(bool enabled) {
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        autoRecallOnLoad_ = enabled;
    }
    notifySnapshotChanged();
}

void AxeRecallAudioProcessor::setManualUploadMode(bool enabled) {
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        manualUploadMode_ = enabled;
    }
    notifySnapshotChanged();
}

juce::String AxeRecallAudioProcessor::getDawTrackName() const {
    std::lock_guard<std::mutex> lock(stateMutex_);
    return dawTrackName_;
}

juce::Colour AxeRecallAudioProcessor::getDawTrackColour() const {
    std::lock_guard<std::mutex> lock(stateMutex_);
    return dawTrackColour_;
}

void AxeRecallAudioProcessor::refreshDawContext(bool forceOverwrite) {
    const auto detected = axerecall::DawContextDetector::detectHostContext();
    bool changed = false;
    juce::String detectedProject;
    juce::String detectedTrack;

    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        if (detected.projectName.isNotEmpty()) {
            const bool isDefaultProj = trackSnapshot_.projectName.isEmpty() ||
                                       trackSnapshot_.projectName == "Untitled Session";
            if (forceOverwrite || isDefaultProj) {
                trackSnapshot_.projectName = detected.projectName;
                changed = true;
            }
            detectedProject = detected.projectName;
        }

        if (dawTrackName_.isNotEmpty()) {
            if (forceOverwrite || !userEditedTrackName_) {
                trackSnapshot_.trackName = dawTrackName_;
                userEditedTrackName_ = false;
                changed = true;
            }
            detectedTrack = dawTrackName_;
        }
    }

    if (forceOverwrite) {
        midiEngine_.pollCurrentPreset();
        if (detectedProject.isNotEmpty() || detectedTrack.isNotEmpty()) {
            juce::String msg = "Detected";
            if (detectedProject.isNotEmpty()) msg += " Project: " + detectedProject;
            if (detectedTrack.isNotEmpty()) msg += (detectedProject.isNotEmpty() ? "  |  " : " ") + juce::String("Track: ") + detectedTrack;
            emitToast(msg);
        } else if (!detected.isRunningInDaw) {
            emitToast("Standalone mode - open AU/VST3 in a DAW to auto-detect Project & Track");
        } else {
            emitToast("Could not read project title from " + detected.hostAppName + " - enter manually");
        }
    }

    if (changed)
        notifySnapshotChanged();
}

void AxeRecallAudioProcessor::captureFromHardware(bool alsoSaveToVault) {
    const auto live = midiEngine_.getLiveState();

    // Immediately capture live metadata + grid + scene + tempo
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        if (trackSnapshot_.id.isEmpty())
            trackSnapshot_.id = juce::Uuid().toString();
        trackSnapshot_.hardwareModel = live.model;
        trackSnapshot_.presetSlot = live.presetSlot;
        trackSnapshot_.presetName = live.presetName;
        trackSnapshot_.activeScene = live.activeScene;
        trackSnapshot_.sceneNames = live.sceneNames;
        trackSnapshot_.tempoBpm = live.tempoBpm;
        trackSnapshot_.primaryAmpModel = live.primaryAmpModel;
        trackSnapshot_.primaryCabModel = live.primaryCabModel;
        trackSnapshot_.capturedAtEpochMs = juce::Time::currentTimeMillis();

        trackSnapshot_.signalChain.clear();
        for (const auto& b : live.grid.blocks) {
            axerecall::SnapshotBlockInfo info;
            info.blockID = b.blockID;
            info.column = b.column;
            info.row = b.row;
            info.bypassed = b.bypassed;
            info.channelIndex = b.channelIndex;
            info.label = axerecall::FractalSysex::shortLabelForBlockID(b.blockID);
            info.modelName = b.modelDisplayName;
            trackSnapshot_.signalChain.push_back(std::move(info));
        }
    }

    notifySnapshotChanged();

    // Request full binary .syx edit buffer dump asynchronously
    midiEngine_.requestFullSyxCapture([this, alsoSaveToVault](bool ok, const juce::MemoryBlock& syxData, const juce::String& status) {
        axerecall::PresetSnapshot copy;
        {
            std::lock_guard<std::mutex> lock(stateMutex_);
            if (ok && syxData.getSize() > 0)
                trackSnapshot_.syxData = syxData;
            copy = trackSnapshot_;
        }
        if (alsoSaveToVault && copy.hasCapturedPreset())
            vault_.saveSnapshot(copy);

        emitToast(status + (alsoSaveToVault ? " | Saved to Vault" : ""));
        notifySnapshotChanged();
    });
}

void AxeRecallAudioProcessor::recallToHardware() {
    axerecall::PresetSnapshot snap = getTrackSnapshot();
    if (!snap.hasCapturedPreset()) {
        emitToast("No preset captured on this track yet");
        return;
    }

    if (snap.hasEmbeddedSyx()) {
        midiEngine_.restoreSyxToEditBuffer(snap.syxData, snap.activeScene, snap.tempoBpm,
                                           [this, snap](bool ok, const juce::String& msg) {
                                               if (!ok) {
                                                   midiEngine_.recallPresetSlot(snap.presetSlot, snap.activeScene, snap.tempoBpm);
                                                   emitToast(msg);
                                               } else {
                                                   const auto live = midiEngine_.getLiveState();
                                                   emitToast("Loaded into Edit Buffer (slot #"
                                                             + juce::String(live.presetSlot).paddedLeft('0', 3)
                                                             + " untouched)");
                                               }
                                               notifySnapshotChanged();
                                           });
    } else {
        midiEngine_.recallPresetSlot(snap.presetSlot, snap.activeScene, snap.tempoBpm);
        emitToast("Recalled #" + juce::String(snap.presetSlot).paddedLeft('0', 3)
                  + " " + snap.presetName + " | S" + juce::String(snap.activeScene + 1));
    }
}

void AxeRecallAudioProcessor::recallOriginalSlot() {
    axerecall::PresetSnapshot snap = getTrackSnapshot();
    if (!snap.hasCapturedPreset()) {
        emitToast("No preset captured on this track yet");
        return;
    }
    midiEngine_.recallPresetSlot(snap.presetSlot, snap.activeScene, snap.tempoBpm);
    emitToast("Switched hardware to original slot #" + juce::String(snap.presetSlot).paddedLeft('0', 3)
              + " (" + snap.presetName + ")");
}

void AxeRecallAudioProcessor::loadSnapshotFromVault(const axerecall::PresetSnapshot& snapshot, bool alsoRecallToHardware) {
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        const auto currentTrack = trackSnapshot_.trackName;
        const auto currentProject = trackSnapshot_.projectName;
        trackSnapshot_ = snapshot;
        // Preserve current DAW track name if host provided one and user didn't want to clobber it
        if (dawTrackName_.isNotEmpty())
            trackSnapshot_.trackName = dawTrackName_;
        else if (trackSnapshot_.trackName.isEmpty())
            trackSnapshot_.trackName = currentTrack;
        if (trackSnapshot_.projectName.isEmpty())
            trackSnapshot_.projectName = currentProject;
    }
    notifySnapshotChanged();
    emitToast("Loaded '" + snapshot.presetName + "' onto track");
    if (alsoRecallToHardware)
        recallToHardware();
}

bool AxeRecallAudioProcessor::importSyxFile(const juce::File& file) {
    if (!file.existsAsFile()) return false;
    juce::MemoryBlock blob;
    if (!file.loadFileAsData(blob) || blob.getSize() < 8)
        return false;

    auto frames = axerecall::FractalSysex::splitSyxBlob(blob);
    if (frames.empty())
        return false;

    auto detectedModel = axerecall::FractalSysex::detectModelFromSyx(blob);
    axerecall::PresetSnapshot copy;
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        trackSnapshot_.syxData = blob;
        if (detectedModel.has_value())
            trackSnapshot_.hardwareModel = *detectedModel;
        if (trackSnapshot_.presetName.isEmpty())
            trackSnapshot_.presetName = file.getFileNameWithoutExtension().toUpperCase();
        trackSnapshot_.capturedAtEpochMs = juce::Time::currentTimeMillis();
        copy = trackSnapshot_;
    }

    vault_.saveSnapshot(copy);
    notifySnapshotChanged();
    emitToast("Imported .syx (" + juce::String(frames.size()) + " frames) & saved to Vault");
    return true;
}

bool AxeRecallAudioProcessor::exportSyxFile(const juce::File& file) const {
    auto snap = getTrackSnapshot();
    if (!snap.hasEmbeddedSyx()) return false;
    return file.replaceWithData(snap.syxData.getData(), snap.syxData.getSize());
}

void AxeRecallAudioProcessor::saveCurrentSnapshotToVault() {
    auto snap = getTrackSnapshot();
    if (!snap.hasCapturedPreset()) {
        emitToast("Capture or import a preset first before saving to Vault");
        return;
    }
    vault_.saveSnapshot(snap);
    emitToast("Saved to " + snap.smartVaultPreviewPath());
    notifySnapshotChanged();
}

void AxeRecallAudioProcessor::selectSceneOnTrackAndHardware(int sceneIndex) {
    const int clamped = juce::jlimit(0, 7, sceneIndex);
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        trackSnapshot_.activeScene = clamped;
    }
    midiEngine_.selectScene(clamped);
    notifySnapshotChanged();
}

AxeRecallAudioProcessor::SyncState AxeRecallAudioProcessor::getSyncState() const {
    const auto snap = getTrackSnapshot();
    if (!snap.hasCapturedPreset())
        return SyncState::Unlocked;
    const auto live = midiEngine_.getLiveState();
    const bool matches = snap.hasEmbeddedSyx()
        ? live.presetName.equalsIgnoreCase(snap.presetName)
        : (live.presetSlot == snap.presetSlot && live.presetName.equalsIgnoreCase(snap.presetName));
    return matches ? SyncState::Synced : SyncState::OutOfSync;
}

bool AxeRecallAudioProcessor::hasHardwareMismatch() const {
    return getSyncState() == SyncState::OutOfSync;
}

bool AxeRecallAudioProcessor::isUploadActionable() const {
    const auto st = getSyncState();
    if (st == SyncState::Unlocked) return false;
    if (midiEngine_.getLiveState().isRestoringSyx) return false;
    return st == SyncState::OutOfSync || manualUploadMode_;
}

void AxeRecallAudioProcessor::notifySnapshotChanged() {
    if (!onSnapshotChanged) return;
    juce::MessageManager::callAsync([cb = onSnapshotChanged]() {
        if (cb) cb();
    });
}

void AxeRecallAudioProcessor::emitToast(const juce::String& msg) {
    if (!onToastMessage) return;
    juce::MessageManager::callAsync([cb = onToastMessage, msg]() {
        if (cb) cb(msg);
    });
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new AxeRecallAudioProcessor();
}
