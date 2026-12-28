#pragma once

#include "../PluginProcessor.h"
#include "ConsoleLookAndFeel.h"
#include "SignalChainStrip.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <functional>

namespace axerecall {

class AxeFxHardwareView : public juce::Component {
public:
    explicit AxeFxHardwareView(AxeRecallAudioProcessor& processor);

    void syncFromProcessor();
    void setToastMessage(const juce::String& msg);

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

    std::function<void()> onDownload;
    std::function<void()> onUpload;
    std::function<void()> onToggleRigDrawer;
    std::function<void()> onOpenVault;
    std::function<void()> onOpenDeviceMenu;
    std::function<void()> onOpenOverflowMenu;
    std::function<void()> onSwitchSkin;

private:
    enum class LcdPage { Home, Layout };

    enum class KeyIcon { None, Download, Upload };

    void drawBrushedRackChassis(juce::Graphics& g);
    void drawLcdScreen(juce::Graphics& g);
    void drawRotaryKnob(juce::Graphics& g, juce::Rectangle<float> bounds, float angleRad, bool isLarge);
    void drawHardwareKey(juce::Graphics& g, juce::Rectangle<float> bounds, const juce::String& topLabel,
                         bool pressed, bool enabled = true, juce::Colour accentCol = {}, bool lit = false,
                         KeyIcon icon = KeyIcon::None);
    void drawBottomRightLogoPlate(juce::Graphics& g, juce::Rectangle<float> bounds);
    void stepSceneBy(int delta);

    AxeRecallAudioProcessor& processor_;
    LcdPage activePage_ = LcdPage::Home;
    juce::String toastMessage_;

    SignalChainStrip layoutChainStrip_;

    // Cached interactive hit regions
    juce::Rectangle<float> lcdBounds_;
    juce::Rectangle<float> lcdHomeTabBounds_;
    juce::Rectangle<float> lcdLayoutTabBounds_;
    juce::Rectangle<float> lcdVaultTabBounds_;
    juce::Rectangle<float> lcdDeviceHitBounds_;
    std::array<juce::Rectangle<float>, 8> sceneRowBounds_;
    std::array<juce::Rectangle<float>, 5> softKeyBounds_;
    std::array<juce::Rectangle<float>, 5> knobBounds_;

    juce::Rectangle<float> btnHomeBounds_;
    juce::Rectangle<float> btnSkinBounds_;
    juce::Rectangle<float> valueWheelBounds_;
    juce::Rectangle<float> btnDownloadBounds_;
    juce::Rectangle<float> btnUploadBounds_;
    juce::Rectangle<float> btnMenuBounds_;

    // Fractal-style in-LCD Out-of-Sync notice box hitboxes
    juce::Rectangle<float> syncModalBoxBounds_;
    juce::Rectangle<float> syncModalActionBounds_;
    juce::Rectangle<float> syncModalDismissBounds_;
    juce::String dismissedMismatchPreset_;

    float valueWheelAngle_ = 0.0f;
    bool draggingWheel_ = false;
    float wheelDragStartY_ = 0.0f;
    int wheelDragAccumSteps_ = 0;

    int pressedKeyId_ = -1; // 1=Home, 2=Skin, 3=Download, 4=Upload, 5=Menu
};

} // namespace axerecall
