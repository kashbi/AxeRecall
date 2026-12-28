#pragma once

#include "PluginProcessor.h"
#include "UI/AxeFxHardwareView.h"
#include "UI/ConsoleLookAndFeel.h"
#include "UI/SignalChainStrip.h"
#include "UI/VaultView.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <memory>

class AxeRecallAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      public juce::FileDragAndDropTarget,
                                      private juce::Timer {
public:
    explicit AxeRecallAudioProcessorEditor(AxeRecallAudioProcessor& processor);
    ~AxeRecallAudioProcessorEditor() override;

    void paint(juce::Graphics& g) override;
    void paintOverChildren(juce::Graphics& g) override;
    void resized() override;

    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void fileDragEnter(const juce::StringArray&, int, int) override;
    void fileDragExit(const juce::StringArray&) override;
    void filesDropped(const juce::StringArray& files, int, int) override;

private:
    void timerCallback() override;
    void syncUiFromProcessor();
    void pushMetadataToProcessor();
    void showHardwareMenu();
    void showOverflowMenu();
    void showStoreToSlotDialog();
    void showAboutDialog();
    void setActiveTab(bool showVault);
    void setHardwareSkin(bool useAxeFx3Skin);
    void setRigDrawerExpanded(bool expanded);
    void showToast(const juce::String& message);

    AxeRecallAudioProcessor& processor_;
    axerecall::ConsoleLookAndFeel lnf_;

    bool showingVault_ = false;
    bool usingAxeFx3Skin_ = true;
    bool rigDrawerExpanded_ = false; // Collapsible metadata drawer (collapsed by default!)
    bool isDraggingSyx_ = false;
    bool updatingFields_ = false;

    juce::String toastMessage_;
    double toastExpirySec_ = 0.0;
    float meterDb_ = -60.0f;

    // Header
    juce::TextButton deviceBtn_;
    juce::TextButton trackTabBtn_ { "Rig" };
    juce::TextButton vaultTabBtn_ { "Vault" };
    juce::TextButton overflowBtn_;

    // Main Rig Stage
    std::array<juce::TextButton, 8> sceneButtons_;
    axerecall::SignalChainStrip signalChainStrip_;
    juce::TextButton captureBtn_ { "Capture Preset" };
    juce::TextButton recallBtn_  { "Recall Preset" };

    // Collapsible Session Rig Drawer
    juce::TextButton detectDawBtn_ { "Detect" };
    juce::TextButton drawerToggleBtn_ { "Edit Rig" };
    juce::TextEditor projectEditor_;
    juce::TextEditor trackEditor_;
    juce::ComboBox guitarCombo_;
    juce::ComboBox pickupCombo_;
    juce::ComboBox tuningCombo_;
    juce::TextEditor notesEditor_;

    // Alternate Axe-Fx III Hardware Front-Panel Skin
    std::unique_ptr<axerecall::AxeFxHardwareView> hardwareView_;

    // Vault View
    std::unique_ptr<axerecall::VaultView> vaultView_;

    // Layout rects
    juce::Rectangle<int> headerBounds_;
    juce::Rectangle<int> navPillBounds_;
    juce::Rectangle<int> meterBounds_;
    juce::Rectangle<int> stageBounds_;
    juce::Rectangle<int> actionStatusBounds_;
    juce::Rectangle<int> drawerHeaderBounds_;
    juce::Rectangle<int> drawerBodyBounds_;

    std::unique_ptr<juce::FileChooser> fileChooser_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AxeRecallAudioProcessorEditor)
};
