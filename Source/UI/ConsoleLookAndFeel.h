#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace axerecall {

// Authentic Fractal Audio Axe-Fx III Inspired 3D Studio Palette
struct StudioPalette {
    static constexpr uint32_t bgTop          = 0xFF272C37; // Brushed Gunmetal Anodized Rack
    static constexpr uint32_t bgBottom       = 0xFF1A1E26; // Deep Rack Chassis
    static constexpr uint32_t lcdBg          = 0xFF0A0F16; // Axe-Fx III Front-Panel LCD Glass
    static constexpr uint32_t stageBg        = 0xFF121620; // Deep Recessed Grid Bay
    static constexpr uint32_t drawerBg       = 0xFF1F242E; // Collapsible Rig Drawer
    static constexpr uint32_t controlSurface = 0xFF2C3240;
    static constexpr uint32_t controlWell    = 0xFF10141C;

    static constexpr uint32_t hairline       = 0x22A8D8FF; // Subtle cool cyan-tinted metallic edge
    static constexpr uint32_t hairlineStrong = 0x42A8D8FF;

    static constexpr uint32_t fractalCyan    = 0xFF25C8F2; // Signature Fractal Axe-Fx III Cyan
    static constexpr uint32_t fractalGreen   = 0xFF2CE57D; // Classic Fractal LED Green
    static constexpr uint32_t accent         = 0xFFF29B38; // Warm Studio Gold-Amber
    static constexpr uint32_t accentBright   = 0xFFFFB759;
    static constexpr uint32_t teal           = 0xFF25C8F2; // Fractal Cyan for Upload / Active
    static constexpr uint32_t copper         = 0xFFE37E4B; // Amp Copper
    static constexpr uint32_t steelBlue      = 0xFF4FB3F6; // Cab Ice Blue
    static constexpr uint32_t violet         = 0xFF8C7EF0; // Reverb Violet

    static constexpr uint32_t textPrimary    = 0xFFF6F9FC;
    static constexpr uint32_t textSecondary  = 0xFFB8C4D4;
    static constexpr uint32_t textMuted      = 0xFF7B889C;
};

class ConsoleLookAndFeel : public juce::LookAndFeel_V4 {
public:
    ConsoleLookAndFeel();

    // Bold, crisp, high-legibility studio typography
    static juce::Font uiFont(float size, bool bold = false);
    static juce::Font uiMediumFont(float size);
    static juce::Font monoFont(float size, bool bold = false);

    // 3D Hardware Geometry & Vector Icons
    static void drawGlowingLED(juce::Graphics& g, float cx, float cy, float radius, juce::Colour col, bool lit = true);
    static void drawRecessedBevel(juce::Graphics& g, juce::Rectangle<float> bounds, float radius);
    static void drawFractalEmblem(juce::Graphics& g, juce::Rectangle<float> box, juce::Colour col);
    static void drawFractalGridBackdrop(juce::Graphics& g, juce::Rectangle<float> bounds);
    static void drawDownloadIcon(juce::Graphics& g, juce::Rectangle<float> box, juce::Colour col);
    static void drawUploadIcon(juce::Graphics& g, juce::Rectangle<float> box, juce::Colour col);
    static void drawGuitarIcon(juce::Graphics& g, juce::Rectangle<float> box, juce::Colour col);
    static void drawChevronIcon(juce::Graphics& g, juce::Rectangle<float> box, bool expanded, juce::Colour col);
    static void drawRefreshIcon(juce::Graphics& g, juce::Rectangle<float> box, juce::Colour col);
    static void drawSlidersIcon(juce::Graphics& g, juce::Rectangle<float> box, juce::Colour col);

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;

    void drawButtonText(juce::Graphics& g, juce::TextButton& button,
                        bool shouldDrawButtonAsHighlighted,
                        bool shouldDrawButtonAsDown) override;

    void fillTextEditorBackground(juce::Graphics& g, int width, int height, juce::TextEditor& editor) override;
    void drawTextEditorOutline(juce::Graphics& g, int width, int height, juce::TextEditor& editor) override;

    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override;

    juce::Font getComboBoxFont(juce::ComboBox& box) override;
    void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override;

    void drawPopupMenuBackground(juce::Graphics& g, int width, int height) override;
    void drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                           bool isSeparator, bool isActive, bool isHighlighted,
                           bool isTicked, bool hasSubMenu,
                           const juce::String& text, const juce::String& shortcutKeyText,
                           const juce::Drawable* icon, const juce::Colour* textColour) override;

    void drawScrollbar(juce::Graphics& g, juce::ScrollBar& scrollbar,
                       int x, int y, int width, int height,
                       bool isScrollbarVertical, int thumbStartPosition, int thumbSize,
                       bool isMouseOver, bool isMouseDown) override;
};

} // namespace axerecall
