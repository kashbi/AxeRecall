#pragma once

#include "../Model/VaultStore.h"
#include "ConsoleLookAndFeel.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <vector>

namespace axerecall {

class VaultView : public juce::Component,
                  private juce::ListBoxModel {
public:
    explicit VaultView(VaultStore& store);

    void refresh();
    void paint(juce::Graphics& g) override;
    void resized() override;

    std::function<void(const PresetSnapshot&, bool recallLive)> onSelectSnapshot;
    std::function<void(const juce::String&)> onStatusMessage;

private:
    int getNumRows() override;
    void paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) override;
    juce::Component* refreshComponentForRow(int rowNumber, bool isRowSelected, juce::Component* existingComponentToUpdate) override;

    void applyFilters();

    class RowComponent;

    VaultStore& store_;
    std::vector<VaultEntry> filtered_;

    juce::TextEditor searchBox_;
    juce::ComboBox projectFilter_;
    juce::ComboBox guitarFilter_;
    juce::TextButton favOnlyBtn_ { "PINNED" };
    juce::TextButton syxOnlyBtn_ { "SYX" };
    juce::TextButton openFolderBtn_ { "FINDER" };
    juce::ListBox listBox_;
};

} // namespace axerecall
