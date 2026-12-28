#include "ConsoleLookAndFeel.h"

namespace axerecall {

ConsoleLookAndFeel::ConsoleLookAndFeel() {
    setColour(juce::ResizableWindow::backgroundColourId, juce::Colour(StudioPalette::bgBottom));
    setColour(juce::TextEditor::backgroundColourId, juce::Colour(StudioPalette::controlWell));
    setColour(juce::TextEditor::textColourId, juce::Colour(StudioPalette::textPrimary));
    setColour(juce::TextEditor::highlightColourId, juce::Colour(StudioPalette::accent).withAlpha(0.30f));
    setColour(juce::TextEditor::highlightedTextColourId, juce::Colour(StudioPalette::textPrimary));
    setColour(juce::TextEditor::outlineColourId, juce::Colour(StudioPalette::hairline));
    setColour(juce::TextEditor::focusedOutlineColourId, juce::Colour(StudioPalette::accent));
    setColour(juce::CaretComponent::caretColourId, juce::Colour(StudioPalette::accent));

    setColour(juce::ComboBox::backgroundColourId, juce::Colour(StudioPalette::controlWell));
    setColour(juce::ComboBox::textColourId, juce::Colour(StudioPalette::textPrimary));
    setColour(juce::ComboBox::outlineColourId, juce::Colour(StudioPalette::hairline));
    setColour(juce::ComboBox::arrowColourId, juce::Colour(StudioPalette::textSecondary));

    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xFF232833));
    setColour(juce::PopupMenu::textColourId, juce::Colour(StudioPalette::textPrimary));
    setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(StudioPalette::accent));
    setColour(juce::PopupMenu::highlightedTextColourId, juce::Colour(0xFF14171F));
}

juce::Font ConsoleLookAndFeel::uiFont(float size, bool bold) {
#if JUCE_MAC
    return juce::Font(juce::FontOptions("Helvetica Neue", size, bold ? juce::Font::bold : juce::Font::plain));
#else
    return juce::Font(juce::FontOptions("Segoe UI", size, bold ? juce::Font::bold : juce::Font::plain));
#endif
}

juce::Font ConsoleLookAndFeel::uiMediumFont(float size) {
    // Use Bold weight for strong, non-thin studio legibility at all UI sizes
#if JUCE_MAC
    return juce::Font(juce::FontOptions("Helvetica Neue", size, juce::Font::bold));
#else
    return juce::Font(juce::FontOptions("Segoe UI", size, juce::Font::bold));
#endif
}

juce::Font ConsoleLookAndFeel::monoFont(float size, bool bold) {
#if JUCE_MAC
    return juce::Font(juce::FontOptions("Menlo", size, bold ? juce::Font::bold : juce::Font::plain));
#else
    return juce::Font(juce::FontOptions("Consolas", size, bold ? juce::Font::bold : juce::Font::plain));
#endif
}

void ConsoleLookAndFeel::drawGlowingLED(juce::Graphics& g, float cx, float cy, float radius, juce::Colour col, bool lit) {
    // Machined metallic bezel ring
    g.setColour(juce::Colour(0xCC0A0C10));
    g.fillEllipse(cx - radius - 1.5f, cy - radius - 1.5f, (radius + 1.5f) * 2.0f, (radius + 1.5f) * 2.0f);
    g.setColour(juce::Colours::white.withAlpha(0.18f));
    g.drawEllipse(cx - radius - 1.2f, cy - radius - 1.2f, (radius + 1.2f) * 2.0f, (radius + 1.2f) * 2.0f, 0.7f);

    if (lit) {
        juce::ColourGradient halo(col.withAlpha(0.50f), cx, cy, col.withAlpha(0.0f), cx + radius * 3.2f, cy, true);
        g.setGradientFill(halo);
        g.fillEllipse(cx - radius * 3.2f, cy - radius * 3.2f, radius * 6.4f, radius * 6.4f);

        juce::ColourGradient core(col.brighter(0.65f), cx - radius * 0.25f, cy - radius * 0.25f,
                                  col.darker(0.20f), cx + radius, cy + radius, true);
        g.setGradientFill(core);
        g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

        // Glass dome specular highlight
        g.setColour(juce::Colours::white.withAlpha(0.85f));
        g.fillEllipse(cx - radius * 0.45f, cy - radius * 0.48f, radius * 0.6f, radius * 0.55f);
    } else {
        juce::ColourGradient offDome(juce::Colour(0xFF333A4A), cx - radius * 0.3f, cy - radius * 0.3f,
                                     juce::Colour(0xFF181C24), cx + radius, cy + radius, true);
        g.setGradientFill(offDome);
        g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
    }
}

void ConsoleLookAndFeel::drawRecessedBevel(juce::Graphics& g, juce::Rectangle<float> r, float radius) {
    // Deep inset top/side shadow (makes bay look physically carved into the faceplate)
    g.setColour(juce::Colour(0xCC06080C));
    g.drawRoundedRectangle(r.reduced(0.5f), radius, 1.8f);

    juce::ColourGradient topShadow(juce::Colour(0x88000000), 0.0f, r.getY(),
                                   juce::Colours::transparentBlack, 0.0f, r.getY() + 14.0f, false);
    g.setGradientFill(topShadow);
    g.fillRoundedRectangle(r.withHeight(16.0f), radius);

    // Subtle bright catchlight along bottom outer rim
    g.setColour(juce::Colours::white.withAlpha(0.14f));
    g.drawLine(r.getX() + radius, r.getBottom() + 0.6f, r.getRight() - radius, r.getBottom() + 0.6f, 1.0f);
}

void ConsoleLookAndFeel::drawFractalEmblem(juce::Graphics& g, juce::Rectangle<float> box, juce::Colour col) {
    const float cx = box.getCentreX();
    const float cy = box.getCentreY();
    const float r = juce::jmin(box.getWidth(), box.getHeight()) * 0.45f;

    // Outer geometric diamond prism (recursive fractal silhouette)
    juce::Path outer;
    outer.startNewSubPath(cx, cy - r);
    outer.lineTo(cx + r, cy);
    outer.lineTo(cx, cy + r);
    outer.lineTo(cx - r, cy);
    outer.closeSubPath();

    // Inner nested rotated diamond
    const float r2 = r * 0.56f;
    juce::Path inner;
    inner.startNewSubPath(cx - r2, cy - r2 * 0.1f);
    inner.lineTo(cx, cy - r2);
    inner.lineTo(cx + r2, cy - r2 * 0.1f);
    inner.lineTo(cx, cy + r2);
    inner.closeSubPath();

    g.setColour(col.withAlpha(0.18f));
    g.fillPath(outer);
    g.setColour(col);
    g.strokePath(outer, juce::PathStrokeType(1.6f));
    g.setColour(col.brighter(0.35f));
    g.strokePath(inner, juce::PathStrokeType(1.2f));
    g.fillEllipse(cx - 1.8f, cy - 1.8f, 3.6f, 3.6f);
}

void ConsoleLookAndFeel::drawFractalGridBackdrop(juce::Graphics& g, juce::Rectangle<float> r) {
    // Subtle precision Axe-Edit 6x14 style grid lines + faint geometric fractal tessellation
    g.saveState();
    juce::Path clip;
    clip.addRoundedRectangle(r, 11.0f);
    g.reduceClipRegion(clip);

    g.setColour(juce::Colour(StudioPalette::fractalCyan).withAlpha(0.045f));
    const float step = 28.0f;
    for (float x = r.getX() + step; x < r.getRight(); x += step)
        g.drawLine(x, r.getY(), x, r.getBottom(), 0.75f);
    for (float y = r.getY() + step; y < r.getBottom(); y += step)
        g.drawLine(r.getX(), y, r.getRight(), y, 0.75f);

    // Subtle geometric diagonal prism lines radiating from center (signature fractal texture)
    g.setColour(juce::Colour(StudioPalette::fractalCyan).withAlpha(0.035f));
    const float cx = r.getCentreX();
    const float cy = r.getCentreY();
    for (int k = 1; k <= 4; ++k) {
        const float dr = static_cast<float>(k) * 52.0f;
        juce::Path d;
        d.startNewSubPath(cx, cy - dr * 0.55f);
        d.lineTo(cx + dr, cy);
        d.lineTo(cx, cy + dr * 0.55f);
        d.lineTo(cx - dr, cy);
        d.closeSubPath();
        g.strokePath(d, juce::PathStrokeType(1.0f));
    }
    g.restoreState();
}

void ConsoleLookAndFeel::drawDownloadIcon(juce::Graphics& g, juce::Rectangle<float> box, juce::Colour col) {
    const float cx = box.getCentreX();
    const float top = box.getY() + 2.5f;
    const float bot = box.getBottom() - 2.5f;
    g.setColour(col);

    // Bold down arrow into tray (Download from Fractal -> DAW Track)
    juce::Path arrow;
    arrow.startNewSubPath(cx, top);
    arrow.lineTo(cx, bot - 4.5f);
    arrow.startNewSubPath(cx - 5.0f, bot - 9.0f);
    arrow.lineTo(cx, bot - 4.0f);
    arrow.lineTo(cx + 5.0f, bot - 9.0f);
    g.strokePath(arrow, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path tray;
    tray.startNewSubPath(box.getX() + 2.5f, bot - 4.5f);
    tray.lineTo(box.getX() + 2.5f, bot);
    tray.lineTo(box.getRight() - 2.5f, bot);
    tray.lineTo(box.getRight() - 2.5f, bot - 4.5f);
    g.strokePath(tray, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void ConsoleLookAndFeel::drawUploadIcon(juce::Graphics& g, juce::Rectangle<float> box, juce::Colour col) {
    const float cx = box.getCentreX();
    const float top = box.getY() + 2.5f;
    const float bot = box.getBottom() - 2.5f;
    g.setColour(col);

    // Bold up arrow from tray (Upload from DAW Track -> Fractal Hardware)
    juce::Path arrow;
    arrow.startNewSubPath(cx, bot - 4.5f);
    arrow.lineTo(cx, top + 0.5f);
    arrow.startNewSubPath(cx - 5.0f, top + 5.5f);
    arrow.lineTo(cx, top + 0.5f);
    arrow.lineTo(cx + 5.0f, top + 5.5f);
    g.strokePath(arrow, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path tray;
    tray.startNewSubPath(box.getX() + 2.5f, bot - 4.5f);
    tray.lineTo(box.getX() + 2.5f, bot);
    tray.lineTo(box.getRight() - 2.5f, bot);
    tray.lineTo(box.getRight() - 2.5f, bot - 4.5f);
    g.strokePath(tray, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void ConsoleLookAndFeel::drawGuitarIcon(juce::Graphics& g, juce::Rectangle<float> box, juce::Colour col) {
    const float cx = box.getCentreX();
    const float cy = box.getCentreY();
    g.setColour(col);
    juce::Path body;
    body.addEllipse(cx - 6.5f, cy - 0.5f, 9.0f, 7.5f);
    g.fillPath(body);
    g.drawLine(cx + 0.5f, cy + 1.0f, cx + 7.0f, cy - 6.5f, 2.2f);
    g.fillEllipse(cx + 5.5f, cy - 8.0f, 3.6f, 3.2f);
}

void ConsoleLookAndFeel::drawChevronIcon(juce::Graphics& g, juce::Rectangle<float> box, bool expanded, juce::Colour col) {
    const float cx = box.getCentreX();
    const float cy = box.getCentreY();
    juce::Path p;
    if (expanded) {
        p.startNewSubPath(cx - 4.5f, cy + 2.0f);
        p.lineTo(cx, cy - 2.5f);
        p.lineTo(cx + 4.5f, cy + 2.0f);
    } else {
        p.startNewSubPath(cx - 4.5f, cy - 2.0f);
        p.lineTo(cx, cy + 2.5f);
        p.lineTo(cx + 4.5f, cy - 2.0f);
    }
    g.setColour(col);
    g.strokePath(p, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void ConsoleLookAndFeel::drawRefreshIcon(juce::Graphics& g, juce::Rectangle<float> box, juce::Colour col) {
    const float cx = box.getCentreX();
    const float cy = box.getCentreY();
    const float r = juce::jmin(box.getWidth(), box.getHeight()) * 0.38f;
    juce::Path p;
    p.addCentredArc(cx, cy, r, r, 0.0f, 0.6f, juce::MathConstants<float>::twoPi - 0.35f, true);
    g.setColour(col);
    g.strokePath(p, juce::PathStrokeType(1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const float ax = cx + r * std::sin(0.6f);
    const float ay = cy - r * std::cos(0.6f);
    juce::Path head;
    head.startNewSubPath(ax - 3.8f, ay - 1.0f);
    head.lineTo(ax + 0.8f, ay + 0.6f);
    head.lineTo(ax - 1.2f, ay + 4.2f);
    g.strokePath(head, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void ConsoleLookAndFeel::drawSlidersIcon(juce::Graphics& g, juce::Rectangle<float> box, juce::Colour col) {
    g.setColour(col);
    const float x1 = box.getX() + 3.0f;
    const float x2 = box.getRight() - 3.0f;
    const float y1 = box.getY() + box.getHeight() * 0.30f;
    const float y2 = box.getY() + box.getHeight() * 0.70f;
    g.drawLine(x1, y1, x2, y1, 1.8f);
    g.drawLine(x1, y2, x2, y2, 1.8f);
    g.fillEllipse(x1 + (x2 - x1) * 0.65f - 2.8f, y1 - 2.8f, 5.6f, 5.6f);
    g.fillEllipse(x1 + (x2 - x1) * 0.30f - 2.8f, y2 - 2.8f, 5.6f, 5.6f);
}

void ConsoleLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                              const juce::Colour&,
                                              bool isOver, bool isDown) {
    auto r = button.getLocalBounds().toFloat();
    const juce::String style = button.getProperties().getWithDefault("style", "").toString();
    const bool isToggleOn = button.getToggleState();
    const bool enabled = button.isEnabled();

    // 1. 3D Sculpted Hardware Push-Buttons: DOWNLOAD (Amber) & UPLOAD (Titanium/Teal)
    if (style == "downloadCTA" || style == "uploadCTA") {
        const bool isDownload = (style == "downloadCTA");

        // Recessed machined bezel well around button
        g.setColour(juce::Colour(0xFF0E1118));
        g.fillRoundedRectangle(r, 10.0f);
        g.setColour(juce::Colours::white.withAlpha(0.10f));
        g.drawRoundedRectangle(r.reduced(0.5f), 10.0f, 1.0f);

        auto cap = r.reduced(2.5f);
        const float lift = isDown ? 0.5f : 3.0f;

        // 3D extruded lower skirt / thickness edge
        auto skirt = cap;
        auto face = cap.withTrimmedBottom(lift);
        if (isDown) face.translate(0.0f, 2.0f);

        if (isDownload) {
            // Extruded deep bronze base
            g.setColour(juce::Colour(0xFF8C4E0F));
            g.fillRoundedRectangle(skirt, 8.0f);

            // Top sculpted warm gold-amber metallic cap
            const auto topC = juce::Colour(isDown ? 0xFFD98426 : (isOver ? 0xFFFFBE63 : 0xFFF7A63E));
            const auto botC = juce::Colour(isDown ? 0xFFB86716 : 0xFFD67C1E);
            juce::ColourGradient grad(topC, 0.0f, face.getY(), botC, 0.0f, face.getBottom(), false);
            g.setGradientFill(grad);
            g.fillRoundedRectangle(face, 8.0f);

            // Bright 3D top specular catchlight
            g.setColour(juce::Colours::white.withAlpha(0.50f));
            g.drawLine(face.getX() + 9.0f, face.getY() + 1.0f, face.getRight() - 9.0f, face.getY() + 1.0f, 1.4f);
            g.setColour(juce::Colours::white.withAlpha(0.24f));
            g.drawRoundedRectangle(face.reduced(0.5f), 8.0f, 1.0f);
        } else {
            // Extruded dark steel base
            g.setColour(juce::Colour(0xFF131822));
            g.fillRoundedRectangle(skirt, 8.0f);

            // Top sculpted brushed titanium cap
            const auto topC = juce::Colour(isDown ? 0xFF252C3B : (isOver ? 0xFF3E475C : 0xFF343D4F));
            const auto botC = juce::Colour(isDown ? 0xFF1B202B : 0xFF232936);
            juce::ColourGradient grad(topC, 0.0f, face.getY(), botC, 0.0f, face.getBottom(), false);
            g.setGradientFill(grad);
            g.fillRoundedRectangle(face, 8.0f);

            // Subtle teal illumination glow along top edge
            if (enabled) {
                juce::ColourGradient tealWash(juce::Colour(StudioPalette::teal).withAlpha(isOver ? 0.24f : 0.14f),
                                              face.getCentreX(), face.getY(),
                                              juce::Colours::transparentBlack,
                                              face.getCentreX(), face.getBottom(), false);
                g.setGradientFill(tealWash);
                g.fillRoundedRectangle(face, 8.0f);
            }

            // Crisp 3D top specular highlight + mint-teal bevel rim
            g.setColour(juce::Colours::white.withAlpha(0.22f));
            g.drawLine(face.getX() + 9.0f, face.getY() + 1.0f, face.getRight() - 9.0f, face.getY() + 1.0f, 1.2f);
            g.setColour(enabled ? juce::Colour(StudioPalette::teal).withAlpha(isOver ? 0.90f : 0.60f)
                                : juce::Colour(0x18FFFFFF));
            g.drawRoundedRectangle(face.reduced(0.5f), 8.0f, 1.2f);
        }
        return;
    }

    // 2. 3D Tactile Scene Footswitch Pads
    if (style == "scene") {
        auto pad = r.reduced(0.5f);
        // 3D base shadow / thickness
        g.setColour(juce::Colour(0xAA0A0C12));
        g.fillRoundedRectangle(pad.translated(0.0f, 1.5f), 6.5f);

        auto face = pad.withTrimmedBottom(isDown ? 0.0f : 2.0f);
        if (isDown) face.translate(0.0f, 1.2f);

        if (isToggleOn) {
            juce::ColourGradient grad(juce::Colour(0xFF173545), 0.0f, face.getY(),
                                      juce::Colour(0xFF0E212D), 0.0f, face.getBottom(), false);
            g.setGradientFill(grad);
            g.fillRoundedRectangle(face, 6.0f);
            g.setColour(juce::Colour(StudioPalette::fractalCyan));
            g.drawRoundedRectangle(face.reduced(0.5f), 6.0f, 1.4f);
            g.setColour(juce::Colours::white.withAlpha(0.30f));
            g.drawLine(face.getX() + 8.0f, face.getY() + 1.0f, face.getRight() - 8.0f, face.getY() + 1.0f, 1.0f);
        } else {
            juce::ColourGradient grad(juce::Colour(isOver ? 0xFF353C4D : 0xFF292F3D), 0.0f, face.getY(),
                                      juce::Colour(isOver ? 0xFF262B38 : 0xFF1E222D), 0.0f, face.getBottom(), false);
            g.setGradientFill(grad);
            g.fillRoundedRectangle(face, 6.0f);
            g.setColour(juce::Colours::white.withAlpha(0.14f));
            g.drawLine(face.getX() + 7.0f, face.getY() + 1.0f, face.getRight() - 7.0f, face.getY() + 1.0f, 1.0f);
            g.setColour(juce::Colour(0x26FFFFFF));
            g.drawRoundedRectangle(face.reduced(0.5f), 6.0f, 1.0f);
        }
        return;
    }

    // 3. 3D Segmented Nav Tab
    if (style == "navTab") {
        auto tab = r.reduced(0.5f);
        if (isToggleOn) {
            juce::ColourGradient grad(juce::Colour(0xFF3E4658), 0.0f, tab.getY(),
                                      juce::Colour(0xFF2B313F), 0.0f, tab.getBottom(), false);
            g.setGradientFill(grad);
            g.fillRoundedRectangle(tab, 6.0f);
            g.setColour(juce::Colours::white.withAlpha(0.25f));
            g.drawLine(tab.getX() + 6.0f, tab.getY() + 1.0f, tab.getRight() - 6.0f, tab.getY() + 1.0f, 1.0f);
            g.setColour(juce::Colour(0x36FFFFFF));
            g.drawRoundedRectangle(tab, 6.0f, 1.0f);
        } else if (isOver) {
            g.setColour(juce::Colours::white.withAlpha(0.07f));
            g.fillRoundedRectangle(tab, 6.0f);
        }
        return;
    }

    // 4. Ghost Button
    if (style == "ghost") {
        if (isOver || isDown) {
            g.setColour(juce::Colours::white.withAlpha(isDown ? 0.12f : 0.08f));
            g.fillRoundedRectangle(r.reduced(0.5f), 6.0f);
        }
        return;
    }

    // Default 3D Studio Button (Vault rows)
    auto btn = r.reduced(0.5f);
    g.setColour(juce::Colour(0x88000000));
    g.fillRoundedRectangle(btn.translated(0.0f, 1.5f), 6.0f);
    const auto topC = juce::Colour(isToggleOn ? 0xFF473B28 : (isOver ? 0xFF3B4354 : 0xFF303645));
    const auto botC = topC.darker(0.24f);
    juce::ColourGradient grad(topC, 0.0f, btn.getY(), botC, 0.0f, btn.getBottom(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(btn, 6.0f);
    g.setColour(juce::Colour(isToggleOn ? StudioPalette::accent : StudioPalette::hairlineStrong));
    g.drawRoundedRectangle(btn, 6.0f, 1.0f);
}

void ConsoleLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& button, bool isOver, bool isDown) {
    const juce::String style = button.getProperties().getWithDefault("style", "").toString();
    const bool isToggleOn = button.getToggleState();

    // Custom Icon + Bold Label for Download & Upload 3D Push-Buttons
    if (style == "downloadCTA" || style == "uploadCTA") {
        const bool isDownload = (style == "downloadCTA");
        auto area = button.getLocalBounds().toFloat().reduced(14.0f, 0.0f);
        area.translate(0.0f, isDown ? 1.0f : -1.0f);

        const juce::Colour fg = isDownload
            ? juce::Colour(0xFF14171F)
            : (button.isEnabled() ? juce::Colour(StudioPalette::textPrimary)
                                  : juce::Colour(StudioPalette::textMuted));
        const juce::Colour iconCol = isDownload
            ? juce::Colour(0xFF14171F)
            : (button.isEnabled() ? juce::Colour(StudioPalette::teal)
                                  : juce::Colour(StudioPalette::textMuted));

        auto font = uiFont(15.0f, true);
        g.setFont(font);
        const float textW = juce::GlyphArrangement::getStringWidth(font, button.getButtonText());
        const float totalW = 20.0f + 9.0f + textW;
        const float startX = area.getCentreX() - totalW * 0.5f;

        juce::Rectangle<float> iconBox(startX, area.getCentreY() - 10.0f, 20.0f, 20.0f);
        if (isDownload)
            drawDownloadIcon(g, iconBox, iconCol);
        else
            drawUploadIcon(g, iconBox, iconCol);

        g.setColour(fg);
        g.drawText(button.getButtonText(),
                   juce::Rectangle<float>(startX + 29.0f, area.getY(), textW + 6.0f, area.getHeight()).toNearestInt(),
                   juce::Justification::centredLeft);
        return;
    }

    const float fontSize = static_cast<float>(button.getProperties().getWithDefault("fontSize", 13.0f));
    const bool isMono = static_cast<bool>(button.getProperties().getWithDefault("mono", false));
    g.setFont(isMono ? monoFont(fontSize, true) : uiFont(fontSize, true));

    juce::Colour col = juce::Colour(StudioPalette::textPrimary);
    if (!button.isEnabled())
        col = juce::Colour(StudioPalette::textMuted);
    else if (style == "scene")
        col = isToggleOn ? juce::Colour(StudioPalette::fractalCyan).brighter(0.25f)
                         : (isOver ? juce::Colour(StudioPalette::textPrimary)
                                   : juce::Colour(StudioPalette::textSecondary));
    else if (style == "navTab")
        col = isToggleOn ? juce::Colour(StudioPalette::textPrimary) : juce::Colour(StudioPalette::textSecondary);
    else if (style == "ghost")
        col = isOver ? juce::Colour(StudioPalette::textPrimary) : juce::Colour(StudioPalette::textSecondary);

    auto area = button.getLocalBounds().reduced(8, 0);
    if (button.getProperties().contains("leftPad"))
        area.removeFromLeft(static_cast<int>(button.getProperties()["leftPad"]));
    if (button.getProperties().contains("rightPad"))
        area.removeFromRight(static_cast<int>(button.getProperties()["rightPad"]));

    const bool alignLeft = static_cast<bool>(button.getProperties().getWithDefault("alignLeft", false));
    g.setColour(col);
    g.drawFittedText(button.getButtonText(), area,
                     alignLeft ? juce::Justification::centredLeft : juce::Justification::centred, 1);
}

void ConsoleLookAndFeel::fillTextEditorBackground(juce::Graphics& g, int width, int height, juce::TextEditor&) {
    auto r = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height));
    g.setColour(juce::Colour(StudioPalette::controlWell));
    g.fillRoundedRectangle(r, 6.0f);
    // Recessed inner top shadow
    g.setColour(juce::Colour(0x77000000));
    g.drawLine(4.0f, 1.2f, static_cast<float>(width) - 4.0f, 1.2f, 1.4f);
}

void ConsoleLookAndFeel::drawTextEditorOutline(juce::Graphics& g, int width, int height, juce::TextEditor& editor) {
    auto r = juce::Rectangle<float>(0.5f, 0.5f, static_cast<float>(width) - 1.0f, static_cast<float>(height) - 1.0f);
    const bool focused = editor.hasKeyboardFocus(true);
    g.setColour(juce::Colour(focused ? StudioPalette::accent : StudioPalette::hairline));
    g.drawRoundedRectangle(r, 6.0f, focused ? 1.5f : 1.0f);
}

void ConsoleLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool,
                                      int, int, int, int, juce::ComboBox& box) {
    auto r = juce::Rectangle<float>(0.5f, 0.5f, static_cast<float>(width) - 1.0f, static_cast<float>(height) - 1.0f);
    g.setColour(juce::Colour(StudioPalette::controlWell));
    g.fillRoundedRectangle(r, 6.0f);
    g.setColour(juce::Colour(0x77000000));
    g.drawLine(4.0f, 1.2f, static_cast<float>(width) - 4.0f, 1.2f, 1.4f);

    g.setColour(juce::Colour(box.hasKeyboardFocus(true) ? StudioPalette::accent : StudioPalette::hairline));
    g.drawRoundedRectangle(r, 6.0f, 1.0f);

    drawChevronIcon(g, { static_cast<float>(width) - 22.0f, 0.0f, 16.0f, static_cast<float>(height) },
                    false, juce::Colour(StudioPalette::textSecondary));
}

juce::Font ConsoleLookAndFeel::getComboBoxFont(juce::ComboBox&) {
    return uiFont(13.5f, true);
}

void ConsoleLookAndFeel::positionComboBoxText(juce::ComboBox& box, juce::Label& label) {
    label.setBounds(10, 1, box.getWidth() - 28, box.getHeight() - 2);
    label.setFont(getComboBoxFont(box));
}

void ConsoleLookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int width, int height) {
    auto r = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height));
    g.setColour(juce::Colour(0xFF232833));
    g.fillRoundedRectangle(r, 8.0f);
    g.setColour(juce::Colour(StudioPalette::hairlineStrong));
    g.drawRoundedRectangle(r.reduced(0.5f), 8.0f, 1.0f);
}

void ConsoleLookAndFeel::drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                                           bool isSeparator, bool isActive, bool isHighlighted,
                                           bool isTicked, bool,
                                           const juce::String& text, const juce::String&,
                                           const juce::Drawable*, const juce::Colour*) {
    if (isSeparator) {
        g.setColour(juce::Colour(StudioPalette::hairline));
        g.fillRect(area.reduced(10, 0).withHeight(1).withCentre(area.getCentre()));
        return;
    }

    auto r = area.reduced(5, 1).toFloat();
    if (isHighlighted && isActive) {
        g.setColour(juce::Colour(StudioPalette::accent));
        g.fillRoundedRectangle(r, 5.0f);
    }

    g.setFont(uiFont(13.0f, true));
    g.setColour(isHighlighted && isActive ? juce::Colour(0xFF14171F)
                                          : (isActive ? juce::Colour(StudioPalette::textPrimary)
                                                      : juce::Colour(StudioPalette::textMuted)));
    auto textArea = area.reduced(14, 0);
    if (isTicked) {
        g.fillEllipse(static_cast<float>(textArea.getX()), static_cast<float>(textArea.getCentreY() - 3), 6.0f, 6.0f);
        textArea.removeFromLeft(12);
    }
    g.drawFittedText(text, textArea, juce::Justification::centredLeft, 1);
}

void ConsoleLookAndFeel::drawScrollbar(juce::Graphics& g, juce::ScrollBar&,
                                       int x, int y, int width, int height,
                                       bool isVertical, int thumbStartPosition, int thumbSize,
                                       bool isMouseOver, bool isMouseDown) {
    juce::Rectangle<float> thumb;
    if (isVertical)
        thumb = { static_cast<float>(x) + 2.0f, static_cast<float>(thumbStartPosition),
                  static_cast<float>(width) - 4.0f, static_cast<float>(thumbSize) };
    else
        thumb = { static_cast<float>(thumbStartPosition), static_cast<float>(y) + 2.0f,
                  static_cast<float>(thumbSize), static_cast<float>(height) - 4.0f };

    g.setColour(juce::Colour(isMouseDown ? StudioPalette::accent : (isMouseOver ? 0x55FFFFFF : 0x2EFFFFFF)));
    g.fillRoundedRectangle(thumb, 3.0f);
}

} // namespace axerecall
