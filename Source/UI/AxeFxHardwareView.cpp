#include "AxeFxHardwareView.h"
#include <cmath>

namespace axerecall {

AxeFxHardwareView::AxeFxHardwareView(AxeRecallAudioProcessor& p)
    : processor_(p) {
    addChildComponent(layoutChainStrip_);
}

void AxeFxHardwareView::syncFromProcessor() {
    const auto snap = processor_.getTrackSnapshot();
    const auto live = processor_.getMidiEngine().getLiveState();

    if (snap.hasCapturedPreset()) {
        layoutChainStrip_.setBlocks(snap.signalChain);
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
        layoutChainStrip_.setBlocks(preview);
    }

    layoutChainStrip_.setVisible(activePage_ == LcdPage::Layout);
    repaint();
}

void AxeFxHardwareView::setToastMessage(const juce::String& msg) {
    toastMessage_ = msg;
    repaint();
}

void AxeFxHardwareView::stepSceneBy(int delta) {
    const auto snap = processor_.getTrackSnapshot();
    const auto live = processor_.getMidiEngine().getLiveState();
    const int cur = snap.hasCapturedPreset() ? snap.activeScene : live.activeScene;
    const int next = juce::jlimit(0, 7, cur + delta);
    if (next != cur) {
        valueWheelAngle_ += static_cast<float>(delta) * 0.45f;
        processor_.selectSceneOnTrackAndHardware(next);
        repaint();
    }
}

void AxeFxHardwareView::drawBrushedRackChassis(juce::Graphics& g) {
    const auto r = getLocalBounds().toFloat();

    // 1. Outer brushed black-anodized rack aluminum faceplate
    juce::ColourGradient outerGrad(juce::Colour(0xFF191B1E), 0.0f, 0.0f,
                                   juce::Colour(0xFF101114), 0.0f, r.getHeight(), false);
    g.setGradientFill(outerGrad);
    g.fillRect(r);

    // Horizontal brushed aluminum grain lines
    g.setColour(juce::Colours::white.withAlpha(0.025f));
    for (float y = 2.0f; y < r.getHeight(); y += 3.0f)
        g.fillRect(0.0f, y, r.getWidth(), 1.0f);

    // 2. Inner raised powder-coated matte-black Axe-Fx III control bezel
    auto bezel = r.reduced(22.0f, 12.0f);
    g.setColour(juce::Colour(0xCC000000));
    g.fillRoundedRectangle(bezel.translated(0.0f, 3.0f), 8.0f);

    juce::ColourGradient bezelGrad(juce::Colour(0xFF23252A), 0.0f, bezel.getY(),
                                   juce::Colour(0xFF191B1F), 0.0f, bezel.getBottom(), false);
    g.setGradientFill(bezelGrad);
    g.fillRoundedRectangle(bezel, 7.0f);

    // Crisp metallic chamfer border around inner bezel
    g.setColour(juce::Colours::white.withAlpha(0.14f));
    g.drawRoundedRectangle(bezel.reduced(0.5f), 7.0f, 1.1f);
}

void AxeFxHardwareView::drawLcdScreen(juce::Graphics& g) {
    const auto snap = processor_.getTrackSnapshot();
    const auto live = processor_.getMidiEngine().getLiveState();

    const bool hasSnap = snap.hasCapturedPreset();
    const int displaySlot = hasSnap ? snap.presetSlot : live.presetSlot;
    const auto displayName = hasSnap ? snap.presetName : live.presetName;
    const int activeScene = hasSnap ? snap.activeScene : live.activeScene;
    const auto& sceneNames = hasSnap ? snap.sceneNames : live.sceneNames;
    const int bpm = hasSnap ? snap.tempoBpm : live.tempoBpm;
    const auto hwModel = hasSnap ? snap.hardwareModel : live.model;

    // Recessed glossy black LCD glass frame
    auto frame = lcdBounds_.expanded(3.0f);
    g.setColour(juce::Colour(0xFF0A0B0E));
    g.fillRoundedRectangle(frame, 4.0f);
    g.setColour(juce::Colours::white.withAlpha(0.18f));
    g.drawRoundedRectangle(frame, 4.0f, 1.0f);

    // Deep charcoal-navy Axe-Fx III LCD backlight background
    juce::ColourGradient lcdBg(juce::Colour(0xFF232934), 0.0f, lcdBounds_.getY(),
                               juce::Colour(0xFF181C25), 0.0f, lcdBounds_.getBottom(), false);
    g.setGradientFill(lcdBg);
    g.fillRect(lcdBounds_);

    // --- TOP LCD STATUS BAR (exact Axe-Fx III layout!) ---
    auto topBar = lcdBounds_.withHeight(24.0f);
    g.setColour(juce::Colour(0xFF2E3543));
    g.fillRect(topBar);
    g.setColour(juce::Colour(0xFF8AA4C0));
    g.fillRect(topBar.getX(), topBar.getBottom() - 1.0f, topBar.getWidth(), 1.0f);

    // Left: Model Name (e.g. AXE-FX III) + Cyan bowtie MIDI/Tempo glyph + live LED
    auto devRect = lcdDeviceHitBounds_;
    g.setFont(ConsoleLookAndFeel::uiFont(12.5f, true));
    g.setColour(juce::Colour(0xFFEBF2FA));
    g.drawText(fractalModelName(hwModel).toUpperCase(),
               devRect.withTrimmedRight(36.0f).toNearestInt(), juce::Justification::centredLeft);

    // Iconic Axe-Fx III Cyan Bowtie Sync Icon (`▶|◀`)
    const float bx = devRect.getRight() - 28.0f;
    const float by = devRect.getCentreY();
    juce::Path leftTri, rightTri;
    leftTri.addTriangle(bx - 8.0f, by - 4.5f, bx - 8.0f, by + 4.5f, bx - 1.0f, by);
    rightTri.addTriangle(bx + 10.0f, by - 4.5f, bx + 10.0f, by + 4.5f, bx + 3.0f, by);
    g.setColour(live.isConnected ? juce::Colour(0xFF32D8FF) : juce::Colour(0xFF6B788C));
    g.fillPath(leftTri);
    g.fillPath(rightTri);
    g.setColour(juce::Colour(0xFFF29B38));
    g.fillRect(bx, by - 5.0f, 1.8f, 10.0f);

    // Right: Authentic Axe-Fx III LCD Page Tabs (`Home` | `Layout` | `Vault`)
    auto drawLcdTab = [&](juce::Rectangle<float> tabR, const juce::String& label, bool active) {
        if (active) {
            g.setColour(juce::Colour(0xFF9ACCF5));
            g.fillRoundedRectangle(tabR.reduced(1.0f, 2.0f), 2.5f);
            g.setColour(juce::Colour(0xFF101824));
        } else {
            g.setColour(juce::Colour(0xFFDDE6F2));
        }
        g.setFont(ConsoleLookAndFeel::uiFont(11.5f, true));
        g.drawText(label, tabR.toNearestInt(), juce::Justification::centred);
    };

    drawLcdTab(lcdHomeTabBounds_, "Home", activePage_ == LcdPage::Home);
    drawLcdTab(lcdLayoutTabBounds_, "Layout", activePage_ == LcdPage::Layout);
    drawLcdTab(lcdVaultTabBounds_, "Vault", false);

    // --- PRESET TITLE LINE (Iconic Axe-Fx III Bright Yellow `0407: MF Cameron`) ---
    auto titleBar = juce::Rectangle<float>(lcdBounds_.getX() + 10.0f, topBar.getBottom() + 4.0f,
                                           lcdBounds_.getWidth() - 20.0f, 28.0f);
    const juce::String slotTitle = juce::String(displaySlot).paddedLeft('0', 4) + ":  "
                                   + (displayName.isNotEmpty() ? displayName : "No Preset Captured");
    g.setFont(ConsoleLookAndFeel::uiFont(19.5f, true));
    g.setColour(juce::Colour(0xFFF4EC4C)); // Signature Axe-Fx III LCD Yellow!
    g.drawFittedText(slotTitle, titleBar.withTrimmedRight(130.0f).toNearestInt(),
                     juce::Justification::centredLeft, 1);

    // Right side of preset title: BPM + .SYX status
    g.setFont(ConsoleLookAndFeel::monoFont(11.0f, true));
    g.setColour(snap.hasEmbeddedSyx() ? juce::Colour(0xFF39E68B) : juce::Colour(0xFF8CA0B8));
    g.drawText((snap.hasEmbeddedSyx() ? "SYX  |  " : "") + juce::String(bpm) + " BPM",
               titleBar.removeFromRight(128.0f).toNearestInt(), juce::Justification::centredRight);

    // --- MAIN LCD BODY: HOME (8-SCENE LIST) OR LAYOUT (SIGNAL CHAIN) ---
    if (activePage_ == LcdPage::Home) {
        for (int i = 0; i < 8; ++i) {
            const auto row = sceneRowBounds_[static_cast<size_t>(i)];
            const bool isActive = (i == activeScene);

            if (isActive) {
                // Iconic Axe-Fx III Electric Blue Selection Highlight Bar!
                juce::ColourGradient selGrad(juce::Colour(0xFF1589FF), row.getX(), row.getY(),
                                             juce::Colour(0xFF0A6AD8), row.getX(), row.getBottom(), false);
                g.setGradientFill(selGrad);
                g.fillRoundedRectangle(row, 2.5f);
            }

            g.setFont(ConsoleLookAndFeel::uiFont(13.5f, true));
            g.setColour(isActive ? juce::Colours::white : juce::Colour(0xFFE2EAF5));
            g.drawText("Scene " + juce::String(i + 1),
                       row.withWidth(76.0f).translated(8.0f, 0.0f).toNearestInt(),
                       juce::Justification::centredLeft);

            const auto sName = sceneNames[static_cast<size_t>(i)];
            g.drawFittedText(sName.isNotEmpty() ? sName : ("Scene " + juce::String(i + 1)),
                             row.withTrimmedLeft(84.0f).withTrimmedRight(8.0f).toNearestInt(),
                             juce::Justification::centredLeft, 1);
        }
    }

    // --- BOTTOM LCD STATUS LINE + 5 SOFT-KEY LABELS (ALIGNED ABOVE KNOBS A..E) ---
    const float softKeyH = 22.0f;
    const float softKeyY = lcdBounds_.getBottom() - softKeyH - 5.0f;

    // Thin horizontal separator above soft keys
    g.setColour(juce::Colour(0xFF5D6C82));
    g.fillRect(lcdBounds_.getX() + 4.0f, softKeyY - 19.0f, lcdBounds_.getWidth() - 8.0f, 1.0f);

    // Cyan status prompt (just like `↻ Scene` in the photo, or live sync/toast message!)
    auto promptRect = juce::Rectangle<float>(lcdBounds_.getX() + 10.0f, softKeyY - 18.0f,
                                             lcdBounds_.getWidth() - 20.0f, 16.0f);
    g.setFont(ConsoleLookAndFeel::uiFont(11.5f, true));
    if (toastMessage_.isNotEmpty()) {
        g.setColour(juce::Colour(0xFFF4EC4C));
        g.drawFittedText(toastMessage_, promptRect.toNearestInt(), juce::Justification::centredLeft, 1);
    } else if (processor_.hasHardwareMismatch()) {
        g.setColour(juce::Colour(0xFFF29B38));
        g.drawFittedText("Hardware on #" + juce::String(live.presetSlot).paddedLeft('0', 3)
                             + " " + live.presetName + "  -  Press UPLOAD to sync",
                         promptRect.toNearestInt(), juce::Justification::centredLeft, 1);
    } else {
        g.setColour(juce::Colour(0xFF3BD8F5));
        const juce::String hint = activePage_ == LcdPage::Home
            ? "VALUE Wheel: Scene   |   Knobs A-E: Quick Actions"
            : "Signal Chain View   |   Click Home for Scenes";
        g.drawFittedText(hint, promptRect.toNearestInt(), juce::Justification::centredLeft, 1);
    }

    // 5 Authentic Rounded-Outline Bottom Soft-Key Boxes
    static constexpr const char* kSoftKeys[5] = { "DOWNLOAD", "UPLOAD", "LAYOUT", "RIG INFO", "VAULT" };
    for (int i = 0; i < 5; ++i) {
        const auto sk = softKeyBounds_[static_cast<size_t>(i)];
        const bool highlight = (i == 2 && activePage_ == LcdPage::Layout);
        g.setColour(highlight ? juce::Colour(0xFF1589FF) : juce::Colour(0xFF1B202A));
        g.fillRoundedRectangle(sk, 4.0f);
        g.setColour(highlight ? juce::Colour(0xFF82C4FF) : juce::Colour(0xFF8FA2BC));
        g.drawRoundedRectangle(sk, 4.0f, 1.1f);
        g.setFont(ConsoleLookAndFeel::uiFont(10.5f, true));
        g.setColour(juce::Colours::white);
        g.drawFittedText(kSoftKeys[i], sk.toNearestInt(), juce::Justification::centred, 1);
    }

    // Subtle diagonal glass reflection across LCD
    juce::ColourGradient sheen(juce::Colours::white.withAlpha(0.04f), lcdBounds_.getRight(), lcdBounds_.getY(),
                               juce::Colours::transparentWhite, lcdBounds_.getCentreX(), lcdBounds_.getCentreY(), false);
    g.setGradientFill(sheen);
    g.fillRect(lcdBounds_);
}

void AxeFxHardwareView::drawRotaryKnob(juce::Graphics& g, juce::Rectangle<float> b, float angleRad, bool isLarge) {
    const float cx = b.getCentreX();
    const float cy = b.getCentreY();
    const float r = juce::jmin(b.getWidth(), b.getHeight()) * 0.46f;

    // Deep directional drop shadow on matte faceplate
    g.setColour(juce::Colour(0xAA000000));
    g.fillEllipse(cx - r + 2.0f, cy - r + 4.5f, r * 2.0f, r * 2.0f);

    // Outer recessed bezel socket
    g.setColour(juce::Colour(0xFF0E0F12));
    g.fillEllipse(cx - r - 2.0f, cy - r - 2.0f, (r + 2.0f) * 2.0f, (r + 2.0f) * 2.0f);

    // Outer knob skirt (satin anodized black)
    juce::ColourGradient skirt(juce::Colour(0xFF3E424A), cx - r * 0.4f, cy - r * 0.5f,
                               juce::Colour(0xFF16181C), cx + r * 0.7f, cy + r * 0.7f, true);
    g.setGradientFill(skirt);
    g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);

    // Inner chamfered top cap
    const float capR = r * (isLarge ? 0.78f : 0.74f);
    juce::ColourGradient cap(juce::Colour(0xFF31343B), cx - capR * 0.4f, cy - capR * 0.5f,
                             juce::Colour(0xFF1C1E23), cx + capR * 0.6f, cy + capR * 0.6f, true);
    g.setGradientFill(cap);
    g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

    // Top-left rim highlight
    g.setColour(juce::Colours::white.withAlpha(0.18f));
    g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.0f);

    // Subtle rotation dimple on VALUE wheel
    if (isLarge) {
        const float dx = cx + std::sin(angleRad) * (capR * 0.58f);
        const float dy = cy - std::cos(angleRad) * (capR * 0.58f);
        g.setColour(juce::Colour(0xFF121418));
        g.fillEllipse(dx - 4.0f, dy - 4.0f, 8.0f, 8.0f);
        g.setColour(juce::Colours::white.withAlpha(0.14f));
        g.drawEllipse(dx - 4.0f, dy - 4.0f, 8.0f, 8.0f, 0.8f);
    }
}

void AxeFxHardwareView::drawHardwareKey(juce::Graphics& g, juce::Rectangle<float> b,
                                        const juce::String& topLabel, const juce::String& capHint,
                                        bool pressed, juce::Colour accentCol) {
    // Silkscreen white label above physical key (exact Axe-Fx III style!)
    g.setFont(ConsoleLookAndFeel::uiFont(11.0f, true));
    g.setColour(juce::Colour(0xFFE6ECF5));
    g.drawText(topLabel, b.translated(0.0f, -18.0f).withHeight(15.0f).toNearestInt(),
               juce::Justification::centred);

    // Recessed key socket
    g.setColour(juce::Colour(0xFF0A0B0E));
    g.fillRoundedRectangle(b.expanded(2.0f), 5.0f);

    // 3D rubberized matte-black hardware keycap
    auto cap = b;
    if (pressed) cap.translate(0.0f, 1.5f);
    if (!pressed) {
        g.setColour(juce::Colour(0xAA000000));
        g.fillRoundedRectangle(cap.translated(0.0f, 2.0f), 4.0f);
    }

    juce::ColourGradient grad(juce::Colour(pressed ? 0xFF23262C : 0xFF343840), 0.0f, cap.getY(),
                              juce::Colour(0xFF1C1E23), 0.0f, cap.getBottom(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(cap, 4.0f);

    g.setColour(accentCol.isTransparent() ? juce::Colours::white.withAlpha(0.16f) : accentCol.withAlpha(0.75f));
    g.drawRoundedRectangle(cap.reduced(0.5f), 4.0f, 1.1f);

    if (capHint.isNotEmpty()) {
        g.setFont(ConsoleLookAndFeel::uiFont(9.5f, true));
        g.setColour(accentCol.isTransparent() ? juce::Colour(0xFFB8C2D2) : accentCol.brighter(0.2f));
        g.drawFittedText(capHint, cap.toNearestInt(), juce::Justification::centred, 1);
    }
}

void AxeFxHardwareView::drawBottomRightLogoPlate(juce::Graphics& g, juce::Rectangle<float> b) {
    // Signature recessed brushed plate with geometric bubble motif + AXE RECALL silkscreen
    g.setColour(juce::Colour(0xFF14161A));
    g.fillRoundedRectangle(b, 5.0f);
    g.setColour(juce::Colours::white.withAlpha(0.14f));
    g.drawRoundedRectangle(b, 5.0f, 1.0f);

    // Subtle geometric bubble arc motif (inspired by the hardware corner!)
    const float sx = b.getX() + 14.0f;
    const float sy = b.getCentreY() + 6.0f;
    g.setColour(juce::Colour(0xFFD5DCE6));
    g.fillEllipse(sx, sy - 3.0f, 5.0f, 5.0f);
    g.fillEllipse(sx + 8.0f, sy - 7.0f, 9.0f, 9.0f);
    g.fillEllipse(sx + 20.0f, sy - 13.0f, 13.0f, 13.0f);
    g.fillEllipse(sx + 36.0f, sy - 16.0f, 7.0f, 7.0f);

    g.setFont(ConsoleLookAndFeel::uiFont(14.5f, true));
    g.setColour(juce::Colour(0xFFE8EEF6));
    g.drawText("AXERECALL", b.withTrimmedLeft(50.0f).toNearestInt(), juce::Justification::centredLeft);
}

void AxeFxHardwareView::paint(juce::Graphics& g) {
    drawBrushedRackChassis(g);
    drawLcdScreen(g);

    // 5 Physical Hardware Knobs A..E directly below LCD soft keys
    static constexpr const char* kKnobLetters[5] = { "A", "B", "C", "D", "E" };
    for (int i = 0; i < 5; ++i) {
        const auto kb = knobBounds_[static_cast<size_t>(i)];
        g.setFont(ConsoleLookAndFeel::uiFont(12.5f, true));
        g.setColour(juce::Colour(0xFFE6ECF5));
        g.drawText(kKnobLetters[i], kb.translated(0.0f, -18.0f).withHeight(15.0f).toNearestInt(),
                   juce::Justification::centred);
        drawRotaryKnob(g, kb, 0.0f, false);
    }

    // Right-Side Hardware Controls (HOME, SKIN, Big VALUE Wheel, DOWNLOAD, UPLOAD, MENU)
    drawHardwareKey(g, btnHomeBounds_, "HOME", "", pressedKeyId_ == 1);
    drawHardwareKey(g, btnSkinBounds_, "SKIN", "STUDIO", pressedKeyId_ == 2, juce::Colour(StudioPalette::fractalCyan));

    g.setFont(ConsoleLookAndFeel::uiFont(12.0f, true));
    g.setColour(juce::Colour(0xFFE6ECF5));
    g.drawText("VALUE", valueWheelBounds_.translated(0.0f, -19.0f).withHeight(16.0f).toNearestInt(),
               juce::Justification::centred);
    drawRotaryKnob(g, valueWheelBounds_, valueWheelAngle_, true);

    drawHardwareKey(g, btnDownloadBounds_, "DOWNLOAD", "GET", pressedKeyId_ == 3, juce::Colour(StudioPalette::accent));
    drawHardwareKey(g, btnUploadBounds_, "UPLOAD", "SEND", pressedKeyId_ == 4, juce::Colour(StudioPalette::fractalCyan));
    drawHardwareKey(g, btnMenuBounds_, "MENU", "...", pressedKeyId_ == 5);

    auto logoPlate = juce::Rectangle<float>(btnDownloadBounds_.getX() - 4.0f,
                                            knobBounds_[0].getY() + 6.0f,
                                            btnMenuBounds_.getRight() - btnDownloadBounds_.getX() + 8.0f,
                                            40.0f);
    drawBottomRightLogoPlate(g, logoPlate);
}

void AxeFxHardwareView::resized() {
    const auto r = getLocalBounds().toFloat().reduced(38.0f, 22.0f);

    // Left 68%: LCD Screen + 5 A..E Knobs underneath
    const float lcdW = r.getWidth() * 0.67f;
    const float knobRowH = 68.0f;
    lcdBounds_ = juce::Rectangle<float>(r.getX(), r.getY(), lcdW, r.getHeight() - knobRowH - 14.0f);

    // LCD Top Bar interactive hitboxes
    auto topBar = lcdBounds_.withHeight(24.0f);
    lcdDeviceHitBounds_ = topBar.withWidth(145.0f).translated(8.0f, 0.0f);
    const float tabW = 58.0f;
    lcdVaultTabBounds_  = topBar.withX(topBar.getRight() - tabW - 6.0f).withWidth(tabW);
    lcdLayoutTabBounds_ = lcdVaultTabBounds_.translated(-tabW - 4.0f, 0.0f);
    lcdHomeTabBounds_   = lcdLayoutTabBounds_.translated(-tabW - 4.0f, 0.0f);

    // 8 Scene Row hitboxes inside LCD
    const float listTop = lcdBounds_.getY() + 58.0f;
    const float listBot = lcdBounds_.getBottom() - 48.0f;
    const float rowH = (listBot - listTop) / 8.0f;
    for (int i = 0; i < 8; ++i) {
        sceneRowBounds_[static_cast<size_t>(i)] = {
            lcdBounds_.getX() + 10.0f, listTop + static_cast<float>(i) * rowH,
            lcdBounds_.getWidth() - 20.0f, rowH - 1.0f
        };
    }

    // Signal Chain inside LCD when Layout tab is active
    layoutChainStrip_.setBounds(juce::Rectangle<float>(
        lcdBounds_.getX() + 8.0f, listTop + 10.0f,
        lcdBounds_.getWidth() - 16.0f, (listBot - listTop) - 20.0f).toNearestInt());

    // 5 Soft-Key Boxes & 5 Physical A..E Knobs aligned 1:1
    const float skGap = 6.0f;
    const float skW = (lcdBounds_.getWidth() - 16.0f - skGap * 4.0f) / 5.0f;
    const float skY = lcdBounds_.getBottom() - 27.0f;
    const float knobY = lcdBounds_.getBottom() + 26.0f;
    const float knobSize = 50.0f;

    for (int i = 0; i < 5; ++i) {
        const float sx = lcdBounds_.getX() + 8.0f + static_cast<float>(i) * (skW + skGap);
        softKeyBounds_[static_cast<size_t>(i)] = { sx, skY, skW, 22.0f };
        knobBounds_[static_cast<size_t>(i)] = { sx + (skW - knobSize) * 0.5f, knobY, knobSize, knobSize };
    }

    // Right 33%: Authentic Axe-Fx III Right-Side Control Column
    const float rightX = lcdBounds_.getRight() + 30.0f;
    const float rightW = r.getRight() - rightX;
    const float keyW = juce::jmin(64.0f, (rightW - 18.0f) / 3.0f);
    const float keyH = 30.0f;

    btnHomeBounds_ = { rightX, r.getY() + 22.0f, keyW, keyH };
    btnSkinBounds_ = { rightX + keyW + 14.0f, r.getY() + 22.0f, keyW, keyH };
    btnMenuBounds_ = { rightX + (keyW + 14.0f) * 2.0f, r.getY() + 22.0f, keyW, keyH };

    const float wheelSize = 96.0f;
    const float wheelCx = rightX + rightW * 0.48f;
    const float wheelCy = lcdBounds_.getCentreY() - 2.0f;
    valueWheelBounds_ = { wheelCx - wheelSize * 0.5f, wheelCy - wheelSize * 0.5f, wheelSize, wheelSize };

    const float botKeyY = lcdBounds_.getBottom() - keyH - 4.0f;
    const float bigKeyW = (rightW - 14.0f) * 0.5f;
    btnDownloadBounds_ = { rightX, botKeyY, bigKeyW, keyH + 4.0f };
    btnUploadBounds_   = { rightX + bigKeyW + 14.0f, botKeyY, bigKeyW, keyH + 4.0f };
}

void AxeFxHardwareView::mouseDown(const juce::MouseEvent& e) {
    const auto pt = e.position;

    if (lcdDeviceHitBounds_.contains(pt)) {
        if (onOpenDeviceMenu) onOpenDeviceMenu();
        return;
    }
    if (lcdHomeTabBounds_.contains(pt)) {
        activePage_ = LcdPage::Home;
        syncFromProcessor();
        return;
    }
    if (lcdLayoutTabBounds_.contains(pt)) {
        activePage_ = LcdPage::Layout;
        syncFromProcessor();
        return;
    }
    if (lcdVaultTabBounds_.contains(pt)) {
        if (onOpenVault) onOpenVault();
        return;
    }

    if (activePage_ == LcdPage::Home) {
        for (int i = 0; i < 8; ++i) {
            if (sceneRowBounds_[static_cast<size_t>(i)].contains(pt)) {
                processor_.selectSceneOnTrackAndHardware(i);
                repaint();
                return;
            }
        }
    }

    // Soft keys or A..E knobs
    for (int i = 0; i < 5; ++i) {
        if (softKeyBounds_[static_cast<size_t>(i)].contains(pt) ||
            knobBounds_[static_cast<size_t>(i)].contains(pt)) {
            if (i == 0 && onDownload) onDownload();
            else if (i == 1 && onUpload) onUpload();
            else if (i == 2) {
                activePage_ = (activePage_ == LcdPage::Home) ? LcdPage::Layout : LcdPage::Home;
                syncFromProcessor();
            } else if (i == 3 && onToggleRigDrawer) onToggleRigDrawer();
            else if (i == 4 && onOpenVault) onOpenVault();
            return;
        }
    }

    if (valueWheelBounds_.contains(pt)) {
        draggingWheel_ = true;
        wheelDragStartY_ = pt.y;
        wheelDragAccumSteps_ = 0;
        return;
    }

    if (btnHomeBounds_.contains(pt)) {
        pressedKeyId_ = 1;
        activePage_ = LcdPage::Home;
        syncFromProcessor();
    } else if (btnSkinBounds_.contains(pt)) {
        pressedKeyId_ = 2;
        if (onSwitchSkin) onSwitchSkin();
    } else if (btnDownloadBounds_.contains(pt)) {
        pressedKeyId_ = 3;
        if (onDownload) onDownload();
    } else if (btnUploadBounds_.contains(pt)) {
        pressedKeyId_ = 4;
        if (onUpload) onUpload();
    } else if (btnMenuBounds_.contains(pt)) {
        pressedKeyId_ = 5;
        if (onOpenOverflowMenu) onOpenOverflowMenu();
    }
    repaint();
}

void AxeFxHardwareView::mouseDrag(const juce::MouseEvent& e) {
    if (!draggingWheel_) return;
    const float dy = e.position.y - wheelDragStartY_;
    const int steps = static_cast<int>(dy / 20.0f);
    if (steps != wheelDragAccumSteps_) {
        stepSceneBy(steps - wheelDragAccumSteps_);
        wheelDragAccumSteps_ = steps;
    }
}

void AxeFxHardwareView::mouseUp(const juce::MouseEvent&) {
    draggingWheel_ = false;
    if (pressedKeyId_ != -1) {
        pressedKeyId_ = -1;
        repaint();
    }
}

void AxeFxHardwareView::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) {
    if (valueWheelBounds_.contains(e.position) || lcdBounds_.contains(e.position)) {
        if (std::abs(wheel.deltaY) > 0.02f)
            stepSceneBy(wheel.deltaY > 0.0f ? -1 : 1);
    }
}

} // namespace axerecall
