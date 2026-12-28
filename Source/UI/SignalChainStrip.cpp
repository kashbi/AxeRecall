#include "SignalChainStrip.h"
#include <algorithm>
#include <cmath>

namespace axerecall {

void SignalChainStrip::setBlocks(const std::vector<SnapshotBlockInfo>& blocks) {
    blocks_ = blocks;
    std::sort(blocks_.begin(), blocks_.end(), [](const SnapshotBlockInfo& a, const SnapshotBlockInfo& b) {
        if (a.column != b.column) return a.column < b.column;
        return a.row < b.row;
    });
    repaint();
}

juce::Colour SignalChainStrip::accentForCategory(BlockCategory cat) {
    switch (cat) {
        case BlockCategory::Amp:    return juce::Colour(StudioPalette::copper);
        case BlockCategory::Cab:    return juce::Colour(StudioPalette::steelBlue);
        case BlockCategory::Drive:  return juce::Colour(StudioPalette::accent);
        case BlockCategory::Delay:  return juce::Colour(StudioPalette::teal);
        case BlockCategory::Reverb: return juce::Colour(StudioPalette::violet);
        case BlockCategory::Comp:   return juce::Colour(0xFF7BC47F);
        case BlockCategory::EQ:     return juce::Colour(0xFFD686B8);
        case BlockCategory::Mod:    return juce::Colour(0xFF66B3E8);
        case BlockCategory::Gate:   return juce::Colour(0xFF9EA6B8);
        case BlockCategory::Pitch:  return juce::Colour(0xFFBA84F0);
        case BlockCategory::Input:
        case BlockCategory::Output: return juce::Colour(0xFF7A8294);
        case BlockCategory::Other:  return juce::Colour(0xFF8C94A6);
    }
    return juce::Colour(0xFF8C94A6);
}

void SignalChainStrip::drawGearGlyph(juce::Graphics& g, BlockCategory cat, juce::Rectangle<float> box, juce::Colour col) {
    const float cx = box.getCentreX();
    const float cy = box.getCentreY();
    g.setColour(col);

    switch (cat) {
        case BlockCategory::Amp: {
            // Tube Amp Head silhouette: chassis + grill + 4 knobs + glowing jewel lamp
            auto head = box.reduced(4.0f, 5.0f);
            g.drawRoundedRectangle(head, 3.0f, 1.6f);
            const float splitY = head.getY() + head.getHeight() * 0.56f;
            g.drawLine(head.getX() + 1.5f, splitY, head.getRight() - 1.5f, splitY, 1.2f);
            // Grill cloth subtle diagonal/horizontal vents
            g.setColour(col.withAlpha(0.35f));
            for (float gy = head.getY() + 4.0f; gy < splitY - 2.0f; gy += 3.5f)
                g.drawLine(head.getX() + 4.0f, gy, head.getRight() - 4.0f, gy, 1.0f);
            // Control knobs along lower faceplate
            g.setColour(col);
            const float ky = splitY + (head.getBottom() - splitY) * 0.52f;
            for (int k = 0; k < 4; ++k) {
                const float kx = head.getX() + 6.5f + static_cast<float>(k) * ((head.getWidth() - 13.0f) / 3.0f);
                g.fillEllipse(kx - 1.7f, ky - 1.7f, 3.4f, 3.4f);
            }
            break;
        }
        case BlockCategory::Cab: {
            // 4x12 Speaker Cabinet: frame + 4 speaker cones with dust caps
            auto cab = box.reduced(6.0f, 3.5f);
            g.drawRoundedRectangle(cab, 3.0f, 1.5f);
            const float r = juce::jmin(cab.getWidth(), cab.getHeight()) * 0.20f;
            for (int gx = 0; gx < 2; ++gx) {
                for (int gy = 0; gy < 2; ++gy) {
                    const float sx = cab.getX() + cab.getWidth() * (gx == 0 ? 0.30f : 0.70f);
                    const float sy = cab.getY() + cab.getHeight() * (gy == 0 ? 0.30f : 0.70f);
                    g.drawEllipse(sx - r, sy - r, r * 2.0f, r * 2.0f, 1.3f);
                    g.fillEllipse(sx - r * 0.34f, sy - r * 0.34f, r * 0.68f, r * 0.68f);
                }
            }
            break;
        }
        case BlockCategory::Drive: {
            // Overdrive Stompbox Pedal: 3 knobs + footswitch
            auto ped = box.reduced(9.0f, 2.5f);
            g.drawRoundedRectangle(ped, 3.0f, 1.5f);
            const float ky = ped.getY() + 6.5f;
            for (int k = 0; k < 3; ++k) {
                const float kx = ped.getX() + 4.5f + static_cast<float>(k) * ((ped.getWidth() - 9.0f) / 2.0f);
                g.fillEllipse(kx - 1.7f, ky - 1.7f, 3.4f, 3.4f);
            }
            // Footswitch button
            g.drawEllipse(cx - 3.8f, ped.getBottom() - 10.5f, 7.6f, 7.6f, 1.4f);
            g.fillEllipse(cx - 1.5f, ped.getBottom() - 8.2f, 3.0f, 3.0f);
            break;
        }
        case BlockCategory::Delay: {
            // Concentric echo pulses
            for (int i = 0; i < 3; ++i) {
                const float ox = cx - 7.0f + static_cast<float>(i) * 6.5f;
                const float h = 16.0f - static_cast<float>(i) * 4.0f;
                g.setColour(col.withAlpha(1.0f - static_cast<float>(i) * 0.28f));
                g.drawLine(ox, cy - h * 0.5f, ox, cy + h * 0.5f, 2.4f);
            }
            break;
        }
        case BlockCategory::Reverb: {
            // Acoustic chamber decay waves
            juce::Path wave;
            wave.startNewSubPath(box.getX() + 5.0f, cy + 7.0f);
            wave.lineTo(box.getX() + 9.0f, cy - 7.0f);
            wave.quadraticTo(cx + 2.0f, cy - 4.0f, box.getRight() - 5.0f, cy + 7.0f);
            g.strokePath(wave, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(col.withAlpha(0.25f));
            wave.closeSubPath();
            g.fillPath(wave);
            break;
        }
        case BlockCategory::Comp:
        case BlockCategory::Gate: {
            // Dynamics knee curve
            juce::Path p;
            p.startNewSubPath(box.getX() + 6.0f, box.getBottom() - 5.0f);
            p.lineTo(cx, cy - 1.0f);
            p.lineTo(box.getRight() - 6.0f, box.getY() + 6.0f);
            g.strokePath(p, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            break;
        }
        case BlockCategory::EQ: {
            // 3 vertical EQ sliders
            for (int i = 0; i < 3; ++i) {
                const float sx = cx - 8.0f + static_cast<float>(i) * 8.0f;
                g.setColour(col.withAlpha(0.45f));
                g.drawLine(sx, box.getY() + 5.0f, sx, box.getBottom() - 5.0f, 1.4f);
                const float ky = cy + (i == 1 ? -4.0f : (i == 0 ? 3.0f : 1.0f));
                g.setColour(col);
                g.fillRoundedRectangle(sx - 2.6f, ky - 2.0f, 5.2f, 4.0f, 1.0f);
            }
            break;
        }
        case BlockCategory::Input:
        case BlockCategory::Output: {
            // 1/4" Audio Jack ring + sleeve
            g.drawEllipse(cx - 7.0f, cy - 7.0f, 14.0f, 14.0f, 1.6f);
            g.fillEllipse(cx - 3.2f, cy - 3.2f, 6.4f, 6.4f);
            break;
        }
        case BlockCategory::Mod:
        case BlockCategory::Pitch:
        case BlockCategory::Other: {
            // Sine / Modulation wave
            juce::Path p;
            for (int i = 0; i <= 16; ++i) {
                const float t = static_cast<float>(i) / 16.0f;
                const float px = box.getX() + 5.0f + t * (box.getWidth() - 10.0f);
                const float py = cy - std::sin(t * juce::MathConstants<float>::twoPi) * 6.5f;
                if (i == 0) p.startNewSubPath(px, py);
                else p.lineTo(px, py);
            }
            g.strokePath(p, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            break;
        }
    }
}

std::vector<juce::Rectangle<float>> SignalChainStrip::computeModuleRects() const {
    std::vector<juce::Rectangle<float>> rects;
    if (blocks_.empty()) return rects;

    auto area = getLocalBounds().toFloat().reduced(8.0f, 4.0f);
    const int count = static_cast<int>(blocks_.size());
    const float gap = 14.0f;
    const float maxW = 104.0f;
    const float modW = juce::jmin(maxW, (area.getWidth() - gap * static_cast<float>(count - 1)) / static_cast<float>(count));
    const float totalW = modW * static_cast<float>(count) + gap * static_cast<float>(count - 1);
    float x = area.getCentreX() - totalW * 0.5f;
    const float modH = juce::jmin(94.0f, area.getHeight() - 4.0f);
    const float y = area.getCentreY() - modH * 0.5f;

    rects.reserve(static_cast<size_t>(count));
    for (int i = 0; i < count; ++i) {
        rects.emplace_back(x, y, modW, modH);
        x += modW + gap;
    }
    return rects;
}

void SignalChainStrip::paint(juce::Graphics& g) {
    auto area = getLocalBounds().toFloat();

    if (blocks_.empty()) {
        g.setColour(juce::Colour(StudioPalette::textMuted));
        g.setFont(ConsoleLookAndFeel::uiMediumFont(14.0f));
        g.drawFittedText("Connect your Fractal unit and press Capture — or drop a .syx preset here",
                         area.toNearestInt(), juce::Justification::centred, 1);
        return;
    }

    const auto rects = computeModuleRects();
    if (rects.size() > 1) {
        // Patch cable bus with soft glow behind modules
        const float cy = area.getCentreY();
        const float xStart = rects.front().getCentreX();
        const float xEnd = rects.back().getCentreX();
        g.setColour(juce::Colour(0x88000000));
        g.drawLine(xStart, cy + 2.0f, xEnd, cy + 2.0f, 4.0f);
        g.setColour(juce::Colour(0x55A8B4C8));
        g.drawLine(xStart, cy, xEnd, cy, 2.2f);
    }

    static constexpr const char* kChanLetters[4] = { "A", "B", "C", "D" };

    for (size_t i = 0; i < blocks_.size() && i < rects.size(); ++i) {
        const auto& b = blocks_[i];
        const auto tile = rects[i];
        const auto cat = FractalSysex::categoryForBlockID(b.blockID);
        const auto accent = accentForCategory(cat);
        const bool isIO = (cat == BlockCategory::Input || cat == BlockCategory::Output);

        // Deep multi-layer 3D cast shadow on pedalboard floor
        g.setColour(juce::Colour(0x55000000));
        g.fillRoundedRectangle(tile.translated(0.0f, 6.0f).expanded(1.5f, 0.5f), 10.0f);
        g.setColour(juce::Colour(0x99000000));
        g.fillRoundedRectangle(tile.translated(0.0f, 3.0f), 9.5f);

        // 3D metallic 1/4" input/output jack nuts on left & right sides
        const float jackY = tile.getCentreY() - 4.5f;
        g.setColour(juce::Colour(0xFF474F61));
        g.fillRoundedRectangle(tile.getX() - 3.0f, jackY, 3.5f, 9.0f, 1.2f);
        g.fillRoundedRectangle(tile.getRight() - 0.5f, jackY, 3.5f, 9.0f, 1.2f);

        // 3D extruded lower chassis skirt (gives physical stompbox thickness!)
        g.setColour(juce::Colour(b.bypassed ? 0xFF0E1016 : 0xFF13161E));
        g.fillRoundedRectangle(tile, 9.0f);

        auto face = tile.withTrimmedBottom(4.0f);

        // Hardware module metallic top faceplate
        const juce::Colour topC = juce::Colour(b.bypassed ? 0xFF1D212B : 0xFF32394A);
        const juce::Colour botC = juce::Colour(b.bypassed ? 0xFF161922 : 0xFF212633);
        juce::ColourGradient grad(topC, 0.0f, face.getY(), botC, 0.0f, face.getBottom(), false);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(face, 8.5f);

        // Subtle top category glow wash
        if (!b.bypassed && !isIO) {
            juce::ColourGradient wash(accent.withAlpha(0.20f), face.getCentreX(), face.getY(),
                                      accent.withAlpha(0.0f), face.getCentreX(), face.getBottom(), false);
            g.setGradientFill(wash);
            g.fillRoundedRectangle(face, 8.5f);
        }

        // Top 3D specular chamfer catchlight
        g.setColour(juce::Colours::white.withAlpha(b.bypassed ? 0.08f : 0.24f));
        g.drawLine(face.getX() + 10.0f, face.getY() + 1.0f, face.getRight() - 10.0f, face.getY() + 1.0f, 1.2f);

        // Top colored anodized accent bar
        if (!isIO) {
            auto bar = face.withHeight(3.8f).reduced(10.0f, 0.0f);
            g.setColour(b.bypassed ? accent.withAlpha(0.22f) : accent);
            g.fillRoundedRectangle(bar, 1.9f);
        }

        // Crisp 3D rim border
        g.setColour(b.bypassed ? juce::Colour(0x1CFFFFFF)
                               : accent.withAlpha(isIO ? 0.30f : 0.55f));
        g.drawRoundedRectangle(face.reduced(0.5f), 8.5f, 1.1f);

        // Real glowing 3D dome jewel LED in top-right
        if (!isIO) {
            ConsoleLookAndFeel::drawGlowingLED(g, face.getRight() - 11.5f, face.getY() + 13.5f, 3.0f,
                                               accent, !b.bypassed);
        }

        auto inner = face.reduced(8.0f, 8.0f);

        // Custom Vector Hardware Graphic (centerpiece of each module!)
        auto glyphBox = inner.removeFromTop(34.0f).withSizeKeepingCentre(36.0f, 30.0f);
        drawGearGlyph(g, cat, glyphBox,
                      b.bypassed ? juce::Colour(StudioPalette::textMuted).withAlpha(0.45f)
                                 : (isIO ? juce::Colour(StudioPalette::textSecondary) : accent.brighter(0.2f)));

        inner.removeFromTop(3.0f);

        // Crisp Bold Module Title (13pt Avenir Next)
        g.setFont(ConsoleLookAndFeel::uiFont(13.0f, true));
        g.setColour(juce::Colour(b.bypassed ? StudioPalette::textMuted : StudioPalette::textPrimary));
        g.drawFittedText(b.label.isNotEmpty() ? b.label : FractalSysex::shortLabelForBlockID(b.blockID),
                         inner.removeFromTop(18.0f).toNearestInt(), juce::Justification::centred, 1);

        // Channel / Model / Bypass subtitle (Axe-Edit III ABCD indicator pills!)
        if (isIO) {
            g.setFont(ConsoleLookAndFeel::uiFont(11.0f, true));
            g.setColour(juce::Colour(StudioPalette::textMuted));
            g.drawFittedText(cat == BlockCategory::Input ? "Input" : "Output",
                             inner.toNearestInt(), juce::Justification::centred, 1);
        } else if (b.bypassed) {
            g.setFont(ConsoleLookAndFeel::uiFont(10.5f, true));
            g.setColour(juce::Colour(StudioPalette::textMuted));
            g.drawFittedText("BYPASSED", inner.toNearestInt(), juce::Justification::centred, 1);
        } else {
            // Crisp Axe-Edit style A B C D mini channel strip
            const float chW = 14.0f;
            const float chGap = 3.0f;
            const float totalChW = chW * 4.0f + chGap * 3.0f;
            float cx = inner.getCentreX() - totalChW * 0.5f;
            const float cy = inner.getCentreY() - 6.5f;
            for (int c = 0; c < 4; ++c) {
                const bool activeCh = (c == juce::jlimit(0, 3, b.channelIndex));
                juce::Rectangle<float> chBox(cx, cy, chW, 13.0f);
                if (activeCh) {
                    g.setColour(accent.withAlpha(0.28f));
                    g.fillRoundedRectangle(chBox, 3.0f);
                    g.setColour(accent);
                    g.drawRoundedRectangle(chBox, 3.0f, 0.9f);
                }
                g.setFont(ConsoleLookAndFeel::monoFont(9.0f, true));
                g.setColour(activeCh ? juce::Colour(StudioPalette::textPrimary)
                                     : juce::Colour(StudioPalette::textMuted).withAlpha(0.45f));
                g.drawText(kChanLetters[c], chBox.toNearestInt(), juce::Justification::centred);
                cx += chW + chGap;
            }
        }
    }
}

} // namespace axerecall
