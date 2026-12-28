#pragma once

#include "../Model/PresetSnapshot.h"
#include "ConsoleLookAndFeel.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>

namespace axerecall {

class SignalChainStrip : public juce::Component {
public:
    SignalChainStrip() = default;

    void setBlocks(const std::vector<SnapshotBlockInfo>& blocks);
    void paint(juce::Graphics& g) override;

private:
    static juce::Colour accentForCategory(BlockCategory cat);
    static void drawGearGlyph(juce::Graphics& g, BlockCategory cat, juce::Rectangle<float> box, juce::Colour col);
    std::vector<juce::Rectangle<float>> computeModuleRects() const;

    std::vector<SnapshotBlockInfo> blocks_;
};

} // namespace axerecall
