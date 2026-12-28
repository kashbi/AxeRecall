#include "PluginEditor.h"

using namespace axerecall;

namespace {
constexpr int kCollapsedHeight = 475;
constexpr int kExpandedHeight  = 620;
constexpr int kDrawerBodyH     = 145;
}

AxeRecallAudioProcessorEditor::AxeRecallAudioProcessorEditor(AxeRecallAudioProcessor& p)
    : AudioProcessorEditor(&p), processor_(p) {
    setLookAndFeel(&lnf_);
    setResizable(true, true);
    setResizeLimits(800, 450, 1280, 760);

    // Header Controls
    deviceBtn_.getProperties().set("style", "ghost");
    deviceBtn_.getProperties().set("fontSize", 13.5f);
    deviceBtn_.getProperties().set("bold", true);
    deviceBtn_.getProperties().set("leftPad", 18);
    deviceBtn_.getProperties().set("alignLeft", true);
    deviceBtn_.onClick = [this] { showHardwareMenu(); };
    addAndMakeVisible(deviceBtn_);

    trackTabBtn_.getProperties().set("style", "navTab");
    trackTabBtn_.getProperties().set("fontSize", 13.0f);
    trackTabBtn_.getProperties().set("bold", true);
    trackTabBtn_.onClick = [this] { setActiveTab(false); };
    addAndMakeVisible(trackTabBtn_);

    vaultTabBtn_.getProperties().set("style", "navTab");
    vaultTabBtn_.getProperties().set("fontSize", 13.0f);
    vaultTabBtn_.getProperties().set("bold", true);
    vaultTabBtn_.onClick = [this] { setActiveTab(true); };
    addAndMakeVisible(vaultTabBtn_);

    overflowBtn_.setButtonText("");
    overflowBtn_.getProperties().set("style", "ghost");
    overflowBtn_.onClick = [this] { showOverflowMenu(); };
    addAndMakeVisible(overflowBtn_);

    // 8 Scene Pads
    for (int i = 0; i < 8; ++i) {
        auto& btn = sceneButtons_[static_cast<size_t>(i)];
        btn.setButtonText(juce::String(i + 1));
        btn.getProperties().set("style", "scene");
        btn.getProperties().set("fontSize", 12.5f);
        btn.onClick = [this, i] { processor_.selectSceneOnTrackAndHardware(i); };
        addAndMakeVisible(btn);
    }

    // View-only 3D graphical signal chain strip
    addAndMakeVisible(signalChainStrip_);

    // 3D Sculpted Sync From / Sync To Device Hardware Push-Buttons
    captureBtn_.setButtonText("Sync from Device");
    captureBtn_.getProperties().set("style", "downloadCTA");
    captureBtn_.onClick = [this] {
        pushMetadataToProcessor();
        processor_.captureFromHardware(true);
    };
    addAndMakeVisible(captureBtn_);

    recallBtn_.setButtonText("Sync to Device");
    recallBtn_.getProperties().set("style", "uploadCTA");
    recallBtn_.onClick = [this] { processor_.recallToHardware(); };
    addAndMakeVisible(recallBtn_);

    // Manual DAW Project/Track Detect + Collapsible Rig Drawer Toggle
    detectDawBtn_.getProperties().set("style", "ghost");
    detectDawBtn_.getProperties().set("fontSize", 12.0f);
    detectDawBtn_.getProperties().set("leftPad", 16);
    detectDawBtn_.setTooltip("Auto-detect DAW Project Name & Track Name");
    detectDawBtn_.onClick = [this] { processor_.refreshDawContext(true); };
    addAndMakeVisible(detectDawBtn_);

    drawerToggleBtn_.getProperties().set("style", "ghost");
    drawerToggleBtn_.getProperties().set("fontSize", 12.5f);
    drawerToggleBtn_.getProperties().set("bold", true);
    drawerToggleBtn_.getProperties().set("rightPad", 16);
    drawerToggleBtn_.onClick = [this] { setRigDrawerExpanded(!rigDrawerExpanded_); };
    addAndMakeVisible(drawerToggleBtn_);

    // Metadata Editors (inside collapsible drawer)
    auto setupEditor = [this](juce::TextEditor& ed, const juce::String& placeholder) {
        ed.setFont(ConsoleLookAndFeel::uiMediumFont(13.5f));
        ed.setIndents(8, 6);
        ed.setTextToShowWhenEmpty(placeholder, juce::Colour(StudioPalette::textMuted));
        ed.onTextChange = [this] { if (!updatingFields_) pushMetadataToProcessor(); };
        addChildComponent(ed);
    };

    setupEditor(projectEditor_, "Song / Project name");
    setupEditor(trackEditor_, "DAW track name");
    setupEditor(notesEditor_, "Mic placement, tone knob, double-track L/R...");

    guitarCombo_.setEditableText(true);
    int gIdx = 1;
    for (const auto& g : processor_.getVault().getAllGuitarNames())
        guitarCombo_.addItem(g, gIdx++);
    guitarCombo_.onChange = [this] { if (!updatingFields_) pushMetadataToProcessor(); };
    addChildComponent(guitarCombo_);

    pickupCombo_.setEditableText(true);
    int pIdx = 1;
    for (const auto& pk : defaultPickupPositions())
        pickupCombo_.addItem(pk, pIdx++);
    pickupCombo_.onChange = [this] { if (!updatingFields_) pushMetadataToProcessor(); };
    addChildComponent(pickupCombo_);

    tuningCombo_.setEditableText(true);
    int tIdx = 1;
    for (const auto& tn : defaultTunings())
        tuningCombo_.addItem(tn, tIdx++);
    tuningCombo_.onChange = [this] { if (!updatingFields_) pushMetadataToProcessor(); };
    addChildComponent(tuningCombo_);

    // Alternate Axe-Fx III Hardware Front-Panel Skin
    hardwareView_ = std::make_unique<AxeFxHardwareView>(processor_);
    hardwareView_->onDownload = [this] {
        pushMetadataToProcessor();
        processor_.captureFromHardware(true);
    };
    hardwareView_->onUpload = [this] { processor_.recallToHardware(); };
    hardwareView_->onToggleRigDrawer = [this] { setRigDrawerExpanded(!rigDrawerExpanded_); };
    hardwareView_->onOpenVault = [this] { setActiveTab(true); };
    hardwareView_->onOpenDeviceMenu = [this] { showHardwareMenu(); };
    hardwareView_->onOpenOverflowMenu = [this] { showOverflowMenu(); };
    hardwareView_->onSwitchSkin = [this] { setHardwareSkin(false); };
    addChildComponent(*hardwareView_);

    // Vault View
    vaultView_ = std::make_unique<VaultView>(processor_.getVault());
    vaultView_->onSelectSnapshot = [this](const PresetSnapshot& snap, bool recallLive) {
        processor_.loadSnapshotFromVault(snap, recallLive);
        setActiveTab(false);
    };
    vaultView_->onStatusMessage = [this](const juce::String& msg) { showToast(msg); };
    addChildComponent(*vaultView_);

    processor_.getMidiEngine().onStateChanged = [this] { syncUiFromProcessor(); };
    processor_.onSnapshotChanged = [this] { syncUiFromProcessor(); };
    processor_.onToastMessage = [this](const juce::String& msg) { showToast(msg); };

    // Auto-detect DAW project name when editor opens inside a DAW
    processor_.refreshDawContext(false);

    usingAxeFx3Skin_ = (processor_.getVault().getUiSkin() == "axefx3");
    setSize(900, kCollapsedHeight);
    setActiveTab(false);
    syncUiFromProcessor();
    startTimerHz(20);
}

AxeRecallAudioProcessorEditor::~AxeRecallAudioProcessorEditor() {
    stopTimer();
    processor_.getMidiEngine().onStateChanged = nullptr;
    processor_.onSnapshotChanged = nullptr;
    processor_.onToastMessage = nullptr;
    setLookAndFeel(nullptr);
}

void AxeRecallAudioProcessorEditor::setRigDrawerExpanded(bool expanded) {
    if (rigDrawerExpanded_ == expanded) return;
    rigDrawerExpanded_ = expanded;
    drawerToggleBtn_.setButtonText(expanded ? "Hide Rig" : "Edit Rig");

    const bool showFields = !showingVault_ && rigDrawerExpanded_;
    projectEditor_.setVisible(showFields);
    trackEditor_.setVisible(showFields);
    guitarCombo_.setVisible(showFields);
    pickupCombo_.setVisible(showFields);
    tuningCombo_.setVisible(showFields);
    notesEditor_.setVisible(showFields);

    const int targetH = expanded ? juce::jmax(getHeight(), kExpandedHeight) : kCollapsedHeight;
    setSize(getWidth(), targetH);
    resized();
    repaint();
}

void AxeRecallAudioProcessorEditor::setHardwareSkin(bool useAxeFx3Skin) {
    usingAxeFx3Skin_ = useAxeFx3Skin;
    processor_.getVault().setUiSkin(useAxeFx3Skin ? "axefx3" : "console");
    setActiveTab(showingVault_);
}

void AxeRecallAudioProcessorEditor::setActiveTab(bool showVault) {
    showingVault_ = showVault;
    trackTabBtn_.setToggleState(!showVault, juce::dontSendNotification);
    vaultTabBtn_.setToggleState(showVault, juce::dontSendNotification);

    const bool showConsole = !showVault && !usingAxeFx3Skin_;
    const bool showHwSkin  = !showVault && usingAxeFx3Skin_;
    const bool showHeader  = showVault || !usingAxeFx3Skin_;

    deviceBtn_.setVisible(showHeader);
    trackTabBtn_.setVisible(showHeader);
    vaultTabBtn_.setVisible(showHeader);
    overflowBtn_.setVisible(showHeader);

    signalChainStrip_.setVisible(showConsole);
    for (auto& b : sceneButtons_) b.setVisible(showConsole);
    captureBtn_.setVisible(showConsole);
    recallBtn_.setVisible(showConsole);

    hardwareView_->setVisible(showHwSkin);
    if (showHwSkin) hardwareView_->syncFromProcessor();

    detectDawBtn_.setVisible(!showVault);
    drawerToggleBtn_.setVisible(!showVault);

    const bool fieldsVis = !showVault && rigDrawerExpanded_;
    projectEditor_.setVisible(fieldsVis);
    trackEditor_.setVisible(fieldsVis);
    guitarCombo_.setVisible(fieldsVis);
    pickupCombo_.setVisible(fieldsVis);
    tuningCombo_.setVisible(fieldsVis);
    notesEditor_.setVisible(fieldsVis);

    if (showVault)
        vaultView_->refresh();
    vaultView_->setVisible(showVault);

    resized();
    repaint();
}

void AxeRecallAudioProcessorEditor::syncUiFromProcessor() {
    const auto live = processor_.getMidiEngine().getLiveState();
    const auto snap = processor_.getTrackSnapshot();

    deviceBtn_.setButtonText(fractalModelName(live.model) + (live.isConnected ? "" : " (Demo)"));

    const int vaultCount = static_cast<int>(processor_.getVault().getEntries().size());
    vaultTabBtn_.setButtonText(vaultCount > 0 ? ("Vault (" + juce::String(vaultCount) + ")") : "Vault");

    updatingFields_ = true;
    if (!projectEditor_.hasKeyboardFocus(true))
        projectEditor_.setText(snap.projectName, false);
    if (!trackEditor_.hasKeyboardFocus(true))
        trackEditor_.setText(snap.trackName, false);
    if (!notesEditor_.hasKeyboardFocus(true))
        notesEditor_.setText(snap.notes, false);
    if (!guitarCombo_.hasKeyboardFocus(true))
        guitarCombo_.setText(snap.guitarName, juce::dontSendNotification);
    if (!pickupCombo_.hasKeyboardFocus(true))
        pickupCombo_.setText(snap.pickupPosition, juce::dontSendNotification);
    if (!tuningCombo_.hasKeyboardFocus(true))
        tuningCombo_.setText(snap.tuning, juce::dontSendNotification);
    updatingFields_ = false;

    const bool hasSnap = snap.hasCapturedPreset();
    const int activeScene = hasSnap ? snap.activeScene : live.activeScene;
    const auto& sceneNames = hasSnap ? snap.sceneNames : live.sceneNames;

    for (int i = 0; i < 8; ++i) {
        auto& btn = sceneButtons_[static_cast<size_t>(i)];
        const auto sName = sceneNames[static_cast<size_t>(i)];
        const bool isDefault = sName.equalsIgnoreCase("Scene " + juce::String(i + 1)) || sName.isEmpty();
        btn.setButtonText(isDefault ? ("S" + juce::String(i + 1))
                                    : (juce::String(i + 1) + " " + sName.substring(0, 9)));
        btn.setToggleState(i == activeScene, juce::dontSendNotification);
    }

    if (hasSnap) {
        signalChainStrip_.setBlocks(snap.signalChain);
    } else {
        std::vector<SnapshotBlockInfo> preview;
        for (const auto& b : live.grid.blocks) {
            SnapshotBlockInfo info;
            info.blockID = b.blockID;
            info.column = b.column;
            info.row = b.row;
            info.bypassed = b.bypassed;
            info.channelIndex = b.channelIndex;
            info.label = FractalSysex::shortLabelForBlockID(b.blockID);
            info.modelName = b.modelDisplayName;
            preview.push_back(std::move(info));
        }
        signalChainStrip_.setBlocks(preview);
    }

    const auto syncState = processor_.getSyncState();
    const bool uploadEnabled = processor_.isUploadActionable();

    captureBtn_.setButtonText(live.isCapturingSyx ? "Syncing..." : "Sync from Device");
    recallBtn_.setEnabled(uploadEnabled);
    recallBtn_.setButtonText(live.isRestoringSyx
                                 ? "Syncing..."
                                 : (syncState == AxeRecallAudioProcessor::SyncState::Synced ? "Synced" : "Sync to Device"));

    if (hardwareView_)
        hardwareView_->syncFromProcessor();

    repaint();
}

void AxeRecallAudioProcessorEditor::pushMetadataToProcessor() {
    processor_.updateMetadata(projectEditor_.getText(),
                              trackEditor_.getText(),
                              guitarCombo_.getText(),
                              pickupCombo_.getText(),
                              tuningCombo_.getText(),
                              notesEditor_.getText());
}

void AxeRecallAudioProcessorEditor::showHardwareMenu() {
    const auto live = processor_.getMidiEngine().getLiveState();
    juce::PopupMenu menu;

    menu.addSectionHeader("FRACTAL HARDWARE");
    menu.addItem(1, "Axe-Fx III", true, live.model == FractalModel::AxeFxIII);
    menu.addItem(2, "FM9", true, live.model == FractalModel::FM9);
    menu.addItem(3, "FM3", true, live.model == FractalModel::FM3);

    menu.addSeparator();
    menu.addItem(10, "Refresh USB MIDI");
    menu.addItem(11, "Poll Active Preset", live.isConnected);
    menu.addItem(12, "Studio Demo Mode", true, live.isDemoMode);

    if (live.isDemoMode) {
        menu.addSeparator();
        menu.addItem(20, "Demo: Next Preset");
        menu.addItem(21, "Demo: Previous Preset");
    }

    const auto ports = processor_.getMidiEngine().getAvailableOutputPorts();
    if (!ports.isEmpty()) {
        menu.addSeparator();
        menu.addSectionHeader("MIDI PORT");
        for (int i = 0; i < ports.size(); ++i)
            menu.addItem(100 + i, ports[i], true, ports[i] == live.portName);
    }

    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&deviceBtn_),
                       [this, ports](int result) {
                           if (result == 1) processor_.getMidiEngine().setManualModel(FractalModel::AxeFxIII);
                           else if (result == 2) processor_.getMidiEngine().setManualModel(FractalModel::FM9);
                           else if (result == 3) processor_.getMidiEngine().setManualModel(FractalModel::FM3);
                           else if (result == 10) processor_.getMidiEngine().refreshDevices();
                           else if (result == 11) processor_.getMidiEngine().pollCurrentPreset();
                           else if (result == 12) processor_.getMidiEngine().setDemoMode(!processor_.getMidiEngine().getLiveState().isDemoMode);
                           else if (result == 20) processor_.getMidiEngine().demoStepPreset(1);
                           else if (result == 21) processor_.getMidiEngine().demoStepPreset(-1);
                           else if (result >= 100 && (result - 100) < ports.size()) {
                               const auto name = ports[result - 100];
                               processor_.getMidiEngine().selectPorts(name, name);
                           }
                       });
}

void AxeRecallAudioProcessorEditor::showOverflowMenu() {
    const auto snap = processor_.getTrackSnapshot();
    juce::PopupMenu menu;

    menu.addSectionHeader("INTERFACE SKIN");
    menu.addItem(10, "Axe-Fx III Hardware Screen", true, usingAxeFx3Skin_);
    menu.addItem(11, "Studio Console (3D Pedalboard)", true, !usingAxeFx3Skin_);
    menu.addSeparator();
    menu.addItem(1, "Save Rig Metadata to Vault", snap.hasCapturedPreset());
    menu.addSeparator();
    menu.addItem(2, "Import .syx Preset...");
    menu.addItem(3, "Export .syx Preset...", snap.hasEmbeddedSyx());
    menu.addSeparator();
    menu.addItem(4, "Store Edit Buffer to Hardware Slot...");
    menu.addItem(8, "Recall Original Slot (#" + juce::String(snap.presetSlot).paddedLeft('0', 3) + ")",
                 snap.hasCapturedPreset());
    menu.addItem(5, "Auto-Recall When DAW Session Opens", true, processor_.getAutoRecallOnLoad());
    menu.addItem(9, "Always Allow Upload (Manual Mode)", true, processor_.getManualUploadMode());
    menu.addSeparator();
    menu.addItem(6, "Reveal Vault Folder in Finder");
    menu.addSeparator();
    menu.addItem(7, "About AxeRecall...");

    auto* targetComp = (usingAxeFx3Skin_ && !showingVault_) ? static_cast<juce::Component*>(hardwareView_.get())
                                                            : static_cast<juce::Component*>(&overflowBtn_);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(targetComp),
                       [this](int result) {
                           if (result == 10) setHardwareSkin(true);
                           else if (result == 11) setHardwareSkin(false);
                           else if (result == 1) {
                               pushMetadataToProcessor();
                               processor_.saveCurrentSnapshotToVault();
                           } else if (result == 2) {
                               fileChooser_ = std::make_unique<juce::FileChooser>(
                                   "Import Fractal Preset (.syx)",
                                   juce::File::getSpecialLocation(juce::File::userDesktopDirectory),
                                   "*.syx");
                               fileChooser_->launchAsync(
                                   juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                   [this](const juce::FileChooser& fc) {
                                       const auto f = fc.getResult();
                                       if (f.existsAsFile()) processor_.importSyxFile(f);
                                   });
                           } else if (result == 3) {
                               const auto s = processor_.getTrackSnapshot();
                               auto def = juce::File::getSpecialLocation(juce::File::userDesktopDirectory)
                                              .getChildFile(s.smartDisplayFilename() + ".syx");
                               fileChooser_ = std::make_unique<juce::FileChooser>("Export Fractal Preset (.syx)", def, "*.syx");
                               fileChooser_->launchAsync(
                                   juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                                   [this](const juce::FileChooser& fc) {
                                       const auto f = fc.getResult();
                                       if (f != juce::File() && processor_.exportSyxFile(f))
                                           showToast("Exported " + f.getFileName());
                                   });
                           } else if (result == 4) {
                               showStoreToSlotDialog();
                           } else if (result == 8) {
                               processor_.recallOriginalSlot();
                           } else if (result == 5) {
                               const bool next = !processor_.getAutoRecallOnLoad();
                               processor_.setAutoRecallOnLoad(next);
                               showToast(next ? "Auto-Recall enabled for this track" : "Auto-Recall disabled");
                           } else if (result == 9) {
                               const bool next = !processor_.getManualUploadMode();
                               processor_.setManualUploadMode(next);
                               showToast(next ? "Manual Upload mode ON (Upload always enabled)"
                                              : "Smart Sync mode ON (Upload enabled when out of sync)");
                           } else if (result == 6) {
                               processor_.getVault().getVaultRoot().revealToUser();
                           } else if (result == 7) {
                               showAboutDialog();
                           }
                       });
}

void AxeRecallAudioProcessorEditor::showStoreToSlotDialog() {
    const auto snap = processor_.getTrackSnapshot();
    const auto live = processor_.getMidiEngine().getLiveState();
    const int targetSlot = snap.hasCapturedPreset() ? snap.presetSlot : live.presetSlot;
    const auto targetName = snap.hasCapturedPreset() ? snap.presetName : live.presetName;

    auto* aw = new juce::AlertWindow("Store to Hardware Slot",
                                     "Write the active Edit Buffer to a permanent slot on your "
                                         + fractalModelName(live.model) + ".",
                                     juce::MessageBoxIconType::WarningIcon);
    aw->addTextEditor("slot", juce::String(targetSlot), "Target Slot (0 - " + juce::String(fractalMaxSlots(live.model) - 1) + "):");
    aw->addTextEditor("name", targetName, "Preset Name (max 31 chars):");
    aw->addButton("Store", 1, juce::KeyPress(juce::KeyPress::returnKey));
    aw->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    aw->setLookAndFeel(&lnf_);

    aw->enterModalState(true, juce::ModalCallbackFunction::create([this, aw](int result) {
        if (result == 1) {
            const int slot = aw->getTextEditorContents("slot").getIntValue();
            const auto name = aw->getTextEditorContents("name").trim();
            processor_.getMidiEngine().storeToHardwareSlot(slot, name);
            showToast("Stored Edit Buffer to #" + juce::String(slot).paddedLeft('0', 3));
        }
        aw->setLookAndFeel(nullptr);
    }), true);
}

void AxeRecallAudioProcessorEditor::showAboutDialog() {
    auto* aw = new juce::AlertWindow(
        "About AxeRecall",
        "AxeRecall v" + juce::String(JucePlugin_VersionString) + "\n\n"
        "Fractal Audio Axe-Fx III, FM9 & FM3 preset capture and recall plugin for DAW sessions.\n\n"
        "Contact: kashbi@gmail.com",
        juce::MessageBoxIconType::InfoIcon);
    aw->addButton("Email kashbi@gmail.com", 1);
    aw->addButton("Close", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    aw->setLookAndFeel(&lnf_);

    aw->enterModalState(true, juce::ModalCallbackFunction::create([aw](int result) {
        if (result == 1) {
            juce::URL("mailto:kashbi@gmail.com?subject=AxeRecall%20v" + juce::String(JucePlugin_VersionString))
                .launchInDefaultBrowser();
        }
        aw->setLookAndFeel(nullptr);
    }), true);
}

void AxeRecallAudioProcessorEditor::showToast(const juce::String& message) {
    toastMessage_ = message;
    toastExpirySec_ = juce::Time::getMillisecondCounterHiRes() * 0.001 + 4.0;
    if (hardwareView_) hardwareView_->setToastMessage(message);
    repaint();
}

void AxeRecallAudioProcessorEditor::timerCallback() {
    const float nextDb = processor_.getInputLevelDb();
    if (std::abs(nextDb - meterDb_) > 0.4f) {
        meterDb_ = nextDb;
        repaint(meterBounds_);
    }
    if (toastMessage_.isNotEmpty() && (juce::Time::getMillisecondCounterHiRes() * 0.001) > toastExpirySec_) {
        toastMessage_.clear();
        if (hardwareView_) hardwareView_->setToastMessage({});
        repaint();
    }
}

bool AxeRecallAudioProcessorEditor::isInterestedInFileDrag(const juce::StringArray& files) {
    for (const auto& f : files)
        if (f.endsWithIgnoreCase(".syx"))
            return true;
    return false;
}

void AxeRecallAudioProcessorEditor::fileDragEnter(const juce::StringArray&, int, int) {
    isDraggingSyx_ = true;
    repaint();
}

void AxeRecallAudioProcessorEditor::fileDragExit(const juce::StringArray&) {
    isDraggingSyx_ = false;
    repaint();
}

void AxeRecallAudioProcessorEditor::filesDropped(const juce::StringArray& files, int, int) {
    isDraggingSyx_ = false;
    for (const auto& path : files) {
        juce::File f(path);
        if (f.hasFileExtension(".syx")) {
            processor_.importSyxFile(f);
            break;
        }
    }
    repaint();
}

void AxeRecallAudioProcessorEditor::paint(juce::Graphics& g) {
    const auto W = static_cast<float>(getWidth());
    const auto H = static_cast<float>(getHeight());

    // 1. Rich Luminous Satin Slate Chassis (warm, dimensional — not pitch black!)
    juce::ColourGradient bgGrad(juce::Colour(StudioPalette::bgTop), 0.0f, 0.0f,
                                juce::Colour(StudioPalette::bgBottom), 0.0f, H, false);
    g.setGradientFill(bgGrad);
    g.fillAll();

    // Subtle overhead Fractal Cyan studio light
    juce::ColourGradient topGlow(juce::Colour(0x1625C8F2), W * 0.5f, 0.0f,
                                 juce::Colours::transparentWhite, W * 0.5f, 220.0f, true);
    g.setGradientFill(topGlow);
    g.fillAll();

    const auto snap = processor_.getTrackSnapshot();
    const auto live = processor_.getMidiEngine().getLiveState();

    // When using Axe-Fx III Hardware Skin (not Vault), paint only the collapsible drawer below hardwareView_
    if (usingAxeFx3Skin_ && !showingVault_) {
        auto drawerFull = rigDrawerExpanded_ ? drawerHeaderBounds_.getUnion(drawerBodyBounds_) : drawerHeaderBounds_;
        g.setColour(juce::Colour(0xFF14161A));
        g.fillRect(drawerFull);
        g.setColour(juce::Colour(0x22FFFFFF));
        g.fillRect(0, drawerHeaderBounds_.getY(), getWidth(), 1);

        auto dh = drawerHeaderBounds_.reduced(24, 0);
        ConsoleLookAndFeel::drawGuitarIcon(g, { static_cast<float>(dh.getX()), static_cast<float>(dh.getCentreY() - 9), 18.0f, 18.0f },
                                           juce::Colour(StudioPalette::accent));
        dh.removeFromLeft(26);
        dh.removeFromRight(202);

        juce::String rigSummary = snap.projectName + "   /   " + snap.trackName
                                + "   /   " + snap.guitarName
                                + " (" + snap.pickupPosition + ", " + snap.tuning + ")";
        g.setFont(ConsoleLookAndFeel::uiMediumFont(13.0f));
        g.setColour(juce::Colour(StudioPalette::textSecondary));
        g.drawFittedText(rigSummary, dh, juce::Justification::centredLeft, 1);

        if (rigDrawerExpanded_) {
            g.setColour(juce::Colour(0x14FFFFFF));
            g.fillRect(24, drawerBodyBounds_.getY(), getWidth() - 48, 1);

            auto drawLabel = [&](const juce::Component& c, const juce::String& text) {
                auto lb = c.getBounds().translated(0, -18).withHeight(16);
                g.setFont(ConsoleLookAndFeel::uiFont(11.0f, true));
                g.setColour(juce::Colour(StudioPalette::textMuted));
                g.drawText(text, lb, juce::Justification::centredLeft);
            };
            drawLabel(projectEditor_, "PROJECT");
            drawLabel(trackEditor_, "DAW TRACK");
            drawLabel(guitarCombo_, "GUITAR");
            drawLabel(pickupCombo_, "PICKUP");
            drawLabel(tuningCombo_, "TUNING");
            drawLabel(notesEditor_, "SESSION NOTES");
        }
        return;
    }

    // 2. Top Fractal Rack Bar
    g.setColour(juce::Colour(0xFF1B202A));
    g.fillRect(headerBounds_);
    g.setColour(juce::Colour(StudioPalette::hairline));
    g.fillRect(0, headerBounds_.getBottom() - 1, getWidth(), 1);

    // Geometric Fractal Emblem + Brand Wordmark
    ConsoleLookAndFeel::drawFractalEmblem(g, { 22.0f, static_cast<float>(headerBounds_.getCentreY() - 11), 22.0f, 22.0f },
                                          juce::Colour(StudioPalette::fractalCyan));
    auto brand = headerBounds_.withX(50).withWidth(130);
    g.setFont(ConsoleLookAndFeel::uiFont(16.0f, true));
    g.setColour(juce::Colour(StudioPalette::textPrimary));
    g.drawText("AXE", brand.removeFromLeft(36), juce::Justification::centredLeft);
    g.setColour(juce::Colour(StudioPalette::fractalCyan));
    g.drawText("RECALL", brand, juce::Justification::centredLeft);

    // Segmented Nav Pill container
    g.setColour(juce::Colour(StudioPalette::controlWell));
    g.fillRoundedRectangle(navPillBounds_.toFloat(), 7.0f);
    g.setColour(juce::Colour(StudioPalette::hairline));
    g.drawRoundedRectangle(navPillBounds_.toFloat().reduced(0.5f), 7.0f, 1.0f);

    // Classic Fractal Front-Panel IN 1 LED Ladder (Green -> Amber -> Red)
    auto mRect = meterBounds_.toFloat();
    g.setColour(juce::Colour(StudioPalette::controlWell));
    g.fillRoundedRectangle(mRect, 3.0f);
    const int segs = 8;
    const float norm = juce::jlimit(0.0f, 1.0f, (meterDb_ + 60.0f) / 60.0f);
    const float sw = (mRect.getWidth() - 4.0f - 1.5f * (segs - 1)) / static_cast<float>(segs);
    for (int s = 0; s < segs; ++s) {
        const bool lit = norm > 0.02f && norm >= (static_cast<float>(s + 1) / static_cast<float>(segs) - 0.1f);
        const auto sc = s == 7 ? juce::Colour(0xFFE5484D)
                               : (s >= 5 ? juce::Colour(StudioPalette::accent)
                                         : juce::Colour(StudioPalette::fractalGreen));
        g.setColour(lit ? sc : juce::Colour(0xFF232936));
        g.fillRoundedRectangle(mRect.getX() + 2.0f + static_cast<float>(s) * (sw + 1.5f),
                               mRect.getY() + 2.0f, sw, mRect.getHeight() - 4.0f, 1.5f);
    }

    if (showingVault_)
        return;

    // 3. Recessed Axe-Fx III Front-Panel LCD Display Bay
    const bool hasSnap = snap.hasCapturedPreset();
    const int displaySlot = hasSnap ? snap.presetSlot : live.presetSlot;
    const auto displayName = hasSnap ? snap.presetName : live.presetName;
    const int displayBpm = hasSnap ? snap.tempoBpm : live.tempoBpm;
    const auto ampModel = hasSnap ? snap.primaryAmpModel : live.primaryAmpModel;
    const auto cabModel = hasSnap ? snap.primaryCabModel : live.primaryCabModel;

    auto lcdOuter = juce::Rectangle<float>(24.0f, static_cast<float>(headerBounds_.getBottom() + 12),
                                           static_cast<float>(getWidth() - 48), 66.0f);
    g.setColour(juce::Colour(StudioPalette::lcdBg));
    g.fillRoundedRectangle(lcdOuter, 9.0f);

    // Subtle Fractal Cyan LCD phosphor top glow
    juce::ColourGradient lcdGlow(juce::Colour(StudioPalette::fractalCyan).withAlpha(0.14f),
                                 lcdOuter.getCentreX(), lcdOuter.getY(),
                                 juce::Colours::transparentBlack,
                                 lcdOuter.getCentreX(), lcdOuter.getBottom(), false);
    g.setGradientFill(lcdGlow);
    g.fillRoundedRectangle(lcdOuter, 9.0f);
    ConsoleLookAndFeel::drawRecessedBevel(g, lcdOuter, 9.0f);
    g.setColour(juce::Colour(StudioPalette::fractalCyan).withAlpha(0.32f));
    g.drawRoundedRectangle(lcdOuter.reduced(0.5f), 9.0f, 1.0f);

    auto titleArea = lcdOuter.reduced(16.0f, 8.0f).toNearestInt();

    // Left: SYX Edit-Buffer badge for captured snapshots, or live slot number in Preview mode
    auto slotBadge = titleArea.removeFromLeft(94).reduced(0, 4).toFloat();
    if (snap.hasEmbeddedSyx()) {
        g.setColour(juce::Colour(StudioPalette::fractalGreen).withAlpha(0.12f));
        g.fillRoundedRectangle(slotBadge, 6.0f);
        g.setColour(juce::Colour(StudioPalette::fractalGreen).withAlpha(0.55f));
        g.drawRoundedRectangle(slotBadge, 6.0f, 1.1f);
        g.setFont(ConsoleLookAndFeel::monoFont(22.0f, true));
        g.setColour(juce::Colour(StudioPalette::fractalGreen));
        g.drawText("SYX", slotBadge.toNearestInt(), juce::Justification::centred);
    } else {
        g.setColour(juce::Colour(StudioPalette::fractalCyan).withAlpha(0.12f));
        g.fillRoundedRectangle(slotBadge, 6.0f);
        g.setColour(juce::Colour(StudioPalette::fractalCyan).withAlpha(0.55f));
        g.drawRoundedRectangle(slotBadge, 6.0f, 1.1f);
        g.setFont(ConsoleLookAndFeel::monoFont(26.0f, true));
        g.setColour(juce::Colour(StudioPalette::fractalCyan));
        g.drawText(juce::String(displaySlot).paddedLeft('0', 3), slotBadge.toNearestInt(), juce::Justification::centred);
    }
    titleArea.removeFromLeft(14);

    // Right: Edit Buffer / Bank + Tempo status
    auto rightMeta = titleArea.removeFromRight(210);
    g.setFont(ConsoleLookAndFeel::monoFont(12.5f, true));
    g.setColour(snap.hasEmbeddedSyx() ? juce::Colour(StudioPalette::fractalGreen) : juce::Colour(StudioPalette::textSecondary));
    g.drawText(snap.hasEmbeddedSyx() ? "EDIT BUFFER SNAPSHOT" : "LIVE PREVIEW",
               rightMeta.removeFromTop(24), juce::Justification::centredRight);

    juce::String badgeText = snap.hasEmbeddedSyx()
        ? ("FROM #" + juce::String(displaySlot).paddedLeft('0', 3) + "  |  " + juce::String(displayBpm) + " BPM")
        : (fractalBankLabel(displaySlot).toUpperCase() + "  |  " + juce::String(displayBpm) + " BPM");
    g.setFont(ConsoleLookAndFeel::monoFont(11.5f, true));
    g.setColour(juce::Colour(StudioPalette::textSecondary));
    g.drawText(badgeText, rightMeta, juce::Justification::centredRight);

    // Center: Crisp Preset Title + Amp/Cab subtitle
    g.setFont(ConsoleLookAndFeel::uiFont(26.0f, true));
    g.setColour(juce::Colour(StudioPalette::textPrimary));
    g.drawFittedText(displayName.isNotEmpty() ? displayName : "No Preset Captured",
                     titleArea.removeFromTop(30), juce::Justification::centredLeft, 1);

    juce::String sub;
    if (ampModel.isNotEmpty()) sub += ampModel;
    if (cabModel.isNotEmpty()) sub += (sub.isNotEmpty() ? "  +  " : "") + cabModel;
    if (sub.isEmpty()) {
        sub = hasSnap
            ? ("Locked to " + snap.trackName + "  |  " + juce::Time(snap.capturedAtEpochMs).formatted("%b %d, %H:%M"))
            : "Press Download to lock your Fractal rig to this track";
    }
    g.setFont(ConsoleLookAndFeel::uiMediumFont(12.5f));
    g.setColour(juce::Colour(StudioPalette::textSecondary));
    g.drawFittedText(sub, titleArea, juce::Justification::centredLeft, 1);

    // 4. Deep 3D Recessed Fractal Grid Stage behind the Graphical Pedalboard
    auto stage = stageBounds_.toFloat();
    g.setColour(juce::Colour(StudioPalette::stageBg));
    g.fillRoundedRectangle(stage, 12.0f);

    // Subtle precision Fractal geometric grid & prism tessellation backdrop
    ConsoleLookAndFeel::drawFractalGridBackdrop(g, stage);

    // Subtle overhead Fractal Cyan studio stage spotlight
    juce::ColourGradient stageGlow(juce::Colour(0x1825C8F2), stage.getCentreX(), stage.getY(),
                                   juce::Colours::transparentBlack, stage.getCentreX(), stage.getBottom(), true);
    g.setGradientFill(stageGlow);
    g.fillRoundedRectangle(stage, 12.0f);

    // Carved 3D recessed bezel + top inner shadow + bottom lip catchlight
    ConsoleLookAndFeel::drawRecessedBevel(g, stage, 12.0f);

    // 5. Inline Sync / Toast Status beside Capture & Recall CTAs
    auto st = actionStatusBounds_;
    if (toastMessage_.isNotEmpty()) {
        ConsoleLookAndFeel::drawGlowingLED(g, static_cast<float>(st.getX() + 6), static_cast<float>(st.getCentreY()),
                                           3.5f, juce::Colour(StudioPalette::accent), true);
        g.setFont(ConsoleLookAndFeel::uiMediumFont(13.0f));
        g.setColour(juce::Colour(StudioPalette::accentBright));
        g.drawFittedText(toastMessage_, st.withTrimmedLeft(18), juce::Justification::centredLeft, 1);
    } else if (live.isRestoringSyx) {
        auto pb = st.toFloat().withSizeKeepingCentre(static_cast<float>(st.getWidth()), 5.0f);
        g.setColour(juce::Colour(StudioPalette::controlWell));
        g.fillRoundedRectangle(pb, 2.5f);
        g.setColour(juce::Colour(StudioPalette::teal));
        g.fillRoundedRectangle(pb.withWidth(pb.getWidth() * live.transferProgress), 2.5f);
    } else if (processor_.hasHardwareMismatch()) {
        ConsoleLookAndFeel::drawGlowingLED(g, static_cast<float>(st.getX() + 6), static_cast<float>(st.getCentreY()),
                                           3.5f, juce::Colour(StudioPalette::fractalCyan), true);
        g.setFont(ConsoleLookAndFeel::uiMediumFont(13.0f));
        g.setColour(juce::Colour(StudioPalette::textSecondary));
        g.drawFittedText("Out of sync with device (" + live.presetName + ")",
                         st.withTrimmedLeft(18), juce::Justification::centredLeft, 1);
    } else if (hasSnap) {
        ConsoleLookAndFeel::drawGlowingLED(g, static_cast<float>(st.getX() + 6), static_cast<float>(st.getCentreY()),
                                           3.5f, juce::Colour(StudioPalette::teal), true);
        g.setFont(ConsoleLookAndFeel::uiMediumFont(13.0f));
        g.setColour(juce::Colour(StudioPalette::textSecondary));
        const juce::String syncText = snap.hasEmbeddedSyx()
            ? ("Loaded in Edit Buffer (slot #" + juce::String(live.presetSlot).paddedLeft('0', 3) + ")"
               + (processor_.getAutoRecallOnLoad() ? "  |  Auto-Recall ON" : ""))
            : (processor_.getAutoRecallOnLoad() ? "In sync  |  Auto-Recall ON" : "In sync with hardware");
        g.drawFittedText(syncText, st.withTrimmedLeft(18), juce::Justification::centredLeft, 1);
    }

    // 6. Collapsible Session Rig Drawer Bar (and Body when Expanded)
    auto drawerFull = rigDrawerExpanded_ ? drawerHeaderBounds_.getUnion(drawerBodyBounds_) : drawerHeaderBounds_;
    g.setColour(juce::Colour(StudioPalette::drawerBg));
    g.fillRect(drawerFull);
    g.setColour(juce::Colour(StudioPalette::hairline));
    g.fillRect(0, drawerHeaderBounds_.getY(), getWidth(), 1);

    // Guitar icon + Compact Live Rig Summary in Drawer Header
    auto dh = drawerHeaderBounds_.reduced(24, 0);
    ConsoleLookAndFeel::drawGuitarIcon(g, { static_cast<float>(dh.getX()), static_cast<float>(dh.getCentreY() - 9), 18.0f, 18.0f },
                                       juce::Colour(StudioPalette::accent));
    dh.removeFromLeft(26);
    dh.removeFromRight(202); // clear Detect + Edit Rig buttons

    juce::String rigSummary = snap.projectName + "   /   " + snap.trackName
                            + "   /   " + snap.guitarName
                            + " (" + snap.pickupPosition + ", " + snap.tuning + ")";
    g.setFont(ConsoleLookAndFeel::uiMediumFont(13.0f));
    g.setColour(juce::Colour(StudioPalette::textSecondary));
    g.drawFittedText(rigSummary, dh, juce::Justification::centredLeft, 1);

    if (rigDrawerExpanded_) {
        g.setColour(juce::Colour(0x10FFFFFF));
        g.fillRect(24, drawerBodyBounds_.getY(), getWidth() - 48, 1);

        auto drawLabel = [&](const juce::Component& c, const juce::String& text) {
            auto lb = c.getBounds().translated(0, -18).withHeight(16);
            g.setFont(ConsoleLookAndFeel::uiFont(11.0f, true));
            g.setColour(juce::Colour(StudioPalette::textMuted));
            g.drawText(text, lb, juce::Justification::centredLeft);
        };

        drawLabel(projectEditor_, "PROJECT");
        drawLabel(trackEditor_, "DAW TRACK");
        drawLabel(guitarCombo_, "GUITAR");
        drawLabel(pickupCombo_, "PICKUP");
        drawLabel(tuningCombo_, "TUNING");
        drawLabel(notesEditor_, "SESSION NOTES");
    }
}

void AxeRecallAudioProcessorEditor::paintOverChildren(juce::Graphics& g) {
    if (showingVault_ || !usingAxeFx3Skin_) {
        // Glowing live LED on Device Selector button
        const auto live = processor_.getMidiEngine().getLiveState();
        auto db = deviceBtn_.getBounds().toFloat();
        ConsoleLookAndFeel::drawGlowingLED(g, db.getX() + 10.0f, db.getCentreY(), 3.6f,
                                           live.isConnected ? juce::Colour(StudioPalette::teal)
                                                            : juce::Colour(StudioPalette::accent),
                                           true);

        // Crisp Sliders icon inside Overflow menu button
        ConsoleLookAndFeel::drawSlidersIcon(g, overflowBtn_.getBounds().toFloat().reduced(6.0f),
                                            juce::Colour(StudioPalette::textSecondary));
    }

    // Refresh icon inside Detect button + Animated Chevron inside Drawer Toggle button
    if (!showingVault_) {
        auto dbBtn = detectDawBtn_.getBounds().toFloat();
        ConsoleLookAndFeel::drawRefreshIcon(g, { dbBtn.getX() + 6.0f, dbBtn.getCentreY() - 7.5f, 15.0f, 15.0f },
                                            juce::Colour(StudioPalette::fractalCyan));

        auto tb = drawerToggleBtn_.getBounds().toFloat();
        ConsoleLookAndFeel::drawChevronIcon(g, { tb.getRight() - 22.0f, tb.getY(), 16.0f, tb.getHeight() },
                                            rigDrawerExpanded_, juce::Colour(StudioPalette::textSecondary));
    }

    if (!isDraggingSyx_) return;
    auto r = getLocalBounds().reduced(16).toFloat();
    g.setColour(juce::Colour(0xE0161922));
    g.fillRoundedRectangle(r, 12.0f);
    g.setColour(juce::Colour(StudioPalette::accent));
    g.drawRoundedRectangle(r, 12.0f, 2.0f);
    g.setFont(ConsoleLookAndFeel::uiFont(20.0f, true));
    g.drawFittedText("Drop Fractal .syx Preset to Import & Lock to Track", r.toNearestInt(), juce::Justification::centred, 1);
}

void AxeRecallAudioProcessorEditor::resized() {
    auto area = getLocalBounds();

    // Header (52px)
    headerBounds_ = area.removeFromTop(52);
    auto hdr = headerBounds_.reduced(24, 10);
    hdr.removeFromLeft(152); // fractal emblem + brand
    deviceBtn_.setBounds(hdr.removeFromLeft(166));

    overflowBtn_.setBounds(hdr.removeFromRight(32));
    hdr.removeFromRight(10);
    meterBounds_ = hdr.removeFromRight(56).withSizeKeepingCentre(56, 8);
    hdr.removeFromRight(14);

    navPillBounds_ = hdr.removeFromRight(164);
    auto navInner = navPillBounds_.reduced(3);
    trackTabBtn_.setBounds(navInner.removeFromLeft(68));
    navInner.removeFromLeft(2);
    vaultTabBtn_.setBounds(navInner);

    if (showingVault_) {
        if (vaultView_)
            vaultView_->setBounds(area.reduced(24, 16));
        return;
    }

    // Collapsible Drawer at bottom
    if (rigDrawerExpanded_)
        drawerBodyBounds_ = area.removeFromBottom(kDrawerBodyH);
    else
        drawerBodyBounds_ = {};

    drawerHeaderBounds_ = area.removeFromBottom(46);
    auto dhButtons = drawerHeaderBounds_.reduced(24, 8);
    drawerToggleBtn_.setBounds(dhButtons.removeFromRight(104));
    dhButtons.removeFromRight(6);
    detectDawBtn_.setBounds(dhButtons.removeFromRight(84));

    if (rigDrawerExpanded_) {
        auto db = drawerBodyBounds_.reduced(24, 12);
        const int gapX = 16;
        db.removeFromTop(18);
        auto r1 = db.removeFromTop(32);
        const int c3 = (r1.getWidth() - gapX * 2) / 3;
        projectEditor_.setBounds(r1.removeFromLeft(c3));
        r1.removeFromLeft(gapX);
        trackEditor_.setBounds(r1.removeFromLeft(c3));
        r1.removeFromLeft(gapX);
        guitarCombo_.setBounds(r1);

        db.removeFromTop(26);
        auto r2 = db.removeFromTop(32);
        pickupCombo_.setBounds(r2.removeFromLeft(148));
        r2.removeFromLeft(gapX);
        tuningCombo_.setBounds(r2.removeFromLeft(128));
        r2.removeFromLeft(gapX);
        notesEditor_.setBounds(r2);
    }

    if (usingAxeFx3Skin_) {
        // Hardware view fills the entire area above the collapsible drawer (no separate Studio top bar!)
        if (hardwareView_) {
            auto hwArea = getLocalBounds();
            hwArea.removeFromBottom(46 + (rigDrawerExpanded_ ? kDrawerBodyH : 0));
            hardwareView_->setBounds(hwArea);
        }
        return;
    }

    // Main Rig Body
    auto body = area.reduced(24, 12);
    body.removeFromTop(76); // Recessed Axe-Fx III LCD Display Bay

    // 8 Scene Pads (32px)
    auto sceneRow = body.removeFromTop(32);
    const int sGap = 6;
    const int sW = (sceneRow.getWidth() - sGap * 7) / 8;
    for (int i = 0; i < 8; ++i) {
        sceneButtons_[static_cast<size_t>(i)].setBounds(sceneRow.removeFromLeft(sW));
        if (i < 7) sceneRow.removeFromLeft(sGap);
    }

    body.removeFromTop(14);

    // Action Row at bottom of Main Body (46px)
    auto actionRow = body.removeFromBottom(46);
    captureBtn_.setBounds(actionRow.removeFromLeft(196));
    actionRow.removeFromLeft(12);
    recallBtn_.setBounds(actionRow.removeFromLeft(196));
    actionRow.removeFromLeft(18);
    actionStatusBounds_ = actionRow;

    body.removeFromBottom(14);

    // Recessed Studio Rig Stage (holds the graphical pedalboard)
    stageBounds_ = body;
    signalChainStrip_.setBounds(stageBounds_.reduced(12, 8));
}
