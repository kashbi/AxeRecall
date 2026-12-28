#include "VaultView.h"

namespace axerecall {

class VaultView::RowComponent : public juce::Component {
public:
    RowComponent(VaultView& owner) : owner_(owner) {
        addAndMakeVisible(favBtn_);
        addAndMakeVisible(loadBtn_);
        addAndMakeVisible(recallBtn_);
        addAndMakeVisible(deleteBtn_);

        favBtn_.getProperties().set("style", "ghost");
        favBtn_.getProperties().set("fontSize", 12.0f);

        loadBtn_.getProperties().set("fontSize", 12.0f);
        loadBtn_.getProperties().set("bold", true);

        recallBtn_.getProperties().set("style", "uploadCTA");
        recallBtn_.getProperties().set("fontSize", 12.0f);

        deleteBtn_.getProperties().set("style", "ghost");
        deleteBtn_.getProperties().set("fontSize", 13.0f);

        favBtn_.onClick = [this] {
            if (entry_.snapshot.id.isNotEmpty()) {
                owner_.store_.toggleFavorite(entry_.snapshot.id);
                owner_.refresh();
            }
        };
        loadBtn_.onClick = [this] {
            if (owner_.onSelectSnapshot)
                owner_.onSelectSnapshot(entry_.snapshot, false);
        };
        recallBtn_.onClick = [this] {
            if (owner_.onSelectSnapshot)
                owner_.onSelectSnapshot(entry_.snapshot, true);
        };
        deleteBtn_.onClick = [this] {
            if (entry_.snapshot.id.isNotEmpty()) {
                owner_.store_.deleteEntry(entry_.snapshot.id);
                owner_.refresh();
                if (owner_.onStatusMessage)
                    owner_.onStatusMessage("Removed '" + entry_.snapshot.presetName + "' from Vault");
            }
        };
    }

    void setEntry(const VaultEntry& e) {
        entry_ = e;
        favBtn_.setButtonText(e.snapshot.isFavorite ? "Pinned" : "Pin");
        favBtn_.setToggleState(e.snapshot.isFavorite, juce::dontSendNotification);
        repaint();
    }

    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().reduced(0, 3).toFloat();
        g.setColour(juce::Colour(StudioPalette::drawerBg));
        g.fillRoundedRectangle(r, 8.0f);
        g.setColour(juce::Colour(StudioPalette::hairline));
        g.drawRoundedRectangle(r.reduced(0.5f), 8.0f, 1.0f);

        const auto& s = entry_.snapshot;
        auto content = r.reduced(14.0f, 8.0f);
        content.removeFromRight(265.0f);

        auto topLine = content.removeFromTop(22.0f);
        g.setFont(ConsoleLookAndFeel::monoFont(12.0f, true));
        if (s.hasEmbeddedSyx()) {
            g.setColour(juce::Colour(StudioPalette::fractalGreen));
            g.drawText("SYX", topLine.removeFromLeft(44.0f).toNearestInt(), juce::Justification::centredLeft);
        } else {
            g.setColour(juce::Colour(StudioPalette::accent));
            g.drawText("#" + juce::String(s.presetSlot).paddedLeft('0', 3),
                       topLine.removeFromLeft(44.0f).toNearestInt(), juce::Justification::centredLeft);
        }

        g.setFont(ConsoleLookAndFeel::uiFont(15.0f, true));
        g.setColour(juce::Colour(StudioPalette::textPrimary));
        const auto title = s.presetName.isNotEmpty() ? s.presetName : "Untitled Preset";
        g.drawFittedText(title, topLine.removeFromLeft(240.0f).toNearestInt(), juce::Justification::centredLeft, 1);

        juce::String tags = fractalModelName(s.hardwareModel) + "  |  S" + juce::String(s.activeScene + 1)
                            + "  |  Orig #" + juce::String(s.presetSlot).paddedLeft('0', 3);
        g.setFont(ConsoleLookAndFeel::uiMediumFont(11.5f));
        g.setColour(juce::Colour(StudioPalette::textMuted));
        g.drawFittedText(tags, topLine.toNearestInt(), juce::Justification::centredLeft, 1);

        auto botLine = content;
        botLine.removeFromLeft(44.0f);
        juce::String meta = s.projectName + "  /  " + s.trackName + "  /  " + s.guitarName;
        if (s.pickupPosition.isNotEmpty()) meta += " (" + s.pickupPosition + ")";
        if (s.tuning.isNotEmpty()) meta += "  |  " + s.tuning;
        if (s.primaryAmpModel.isNotEmpty()) meta += "  |  " + s.primaryAmpModel;

        g.setFont(ConsoleLookAndFeel::uiMediumFont(12.5f));
        g.setColour(juce::Colour(StudioPalette::textSecondary));
        g.drawFittedText(meta, botLine.toNearestInt(), juce::Justification::centredLeft, 1);
    }

    void resized() override {
        auto r = getLocalBounds().reduced(12, 13);
        auto right = r.removeFromRight(255);
        deleteBtn_.setBounds(right.removeFromRight(28));
        right.removeFromRight(6);
        recallBtn_.setBounds(right.removeFromRight(92));
        right.removeFromRight(6);
        loadBtn_.setBounds(right.removeFromRight(64));
        right.removeFromRight(6);
        favBtn_.setBounds(right.removeFromRight(52));
    }

private:
    VaultView& owner_;
    VaultEntry entry_;
    juce::TextButton favBtn_ { "Pin" };
    juce::TextButton loadBtn_ { "Load" };
    juce::TextButton recallBtn_ { "Upload" };
    juce::TextButton deleteBtn_ { "X" };
};

VaultView::VaultView(VaultStore& store) : store_(store) {
    searchBox_.setTextToShowWhenEmpty("Search presets, projects, tracks, guitars...",
                                      juce::Colour(StudioPalette::textMuted));
    searchBox_.setFont(ConsoleLookAndFeel::uiMediumFont(13.5f));
    searchBox_.setIndents(10, 6);
    searchBox_.onTextChange = [this] { applyFilters(); };
    addAndMakeVisible(searchBox_);

    projectFilter_.onChange = [this] { applyFilters(); };
    guitarFilter_.onChange = [this] { applyFilters(); };
    addAndMakeVisible(projectFilter_);
    addAndMakeVisible(guitarFilter_);

    favOnlyBtn_.setClickingTogglesState(true);
    favOnlyBtn_.getProperties().set("fontSize", 12.0f);
    favOnlyBtn_.onClick = [this] { applyFilters(); };
    addAndMakeVisible(favOnlyBtn_);

    syxOnlyBtn_.setClickingTogglesState(true);
    syxOnlyBtn_.getProperties().set("fontSize", 12.0f);
    syxOnlyBtn_.onClick = [this] { applyFilters(); };
    addAndMakeVisible(syxOnlyBtn_);

    openFolderBtn_.getProperties().set("style", "ghost");
    openFolderBtn_.getProperties().set("fontSize", 12.0f);
    openFolderBtn_.onClick = [this] { store_.getVaultRoot().revealToUser(); };
    addAndMakeVisible(openFolderBtn_);

    listBox_.setModel(this);
    listBox_.setRowHeight(66);
    listBox_.setColour(juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    addAndMakeVisible(listBox_);

    refresh();
}

void VaultView::refresh() {
    store_.reload();

    const auto prevProj = projectFilter_.getText();
    projectFilter_.clear(juce::dontSendNotification);
    projectFilter_.addItem("All Projects", 1);
    int idx = 2;
    for (const auto& p : store_.getAllProjectNames())
        projectFilter_.addItem(p, idx++);
    if (prevProj.isNotEmpty() && prevProj != "All Projects") {
        for (int i = 0; i < projectFilter_.getNumItems(); ++i)
            if (projectFilter_.getItemText(i) == prevProj)
                projectFilter_.setSelectedItemIndex(i, juce::dontSendNotification);
    }
    if (projectFilter_.getSelectedId() == 0)
        projectFilter_.setSelectedId(1, juce::dontSendNotification);

    const auto prevGtr = guitarFilter_.getText();
    guitarFilter_.clear(juce::dontSendNotification);
    guitarFilter_.addItem("All Guitars", 1);
    idx = 2;
    for (const auto& g : store_.getAllGuitarNames())
        guitarFilter_.addItem(g, idx++);
    if (prevGtr.isNotEmpty() && prevGtr != "All Guitars") {
        for (int i = 0; i < guitarFilter_.getNumItems(); ++i)
            if (guitarFilter_.getItemText(i) == prevGtr)
                guitarFilter_.setSelectedItemIndex(i, juce::dontSendNotification);
    }
    if (guitarFilter_.getSelectedId() == 0)
        guitarFilter_.setSelectedId(1, juce::dontSendNotification);

    applyFilters();
}

void VaultView::applyFilters() {
    filtered_.clear();
    const auto q = searchBox_.getText().trim().toLowerCase();
    const auto projFilter = projectFilter_.getSelectedId() > 1 ? projectFilter_.getText() : juce::String();
    const auto gtrFilter = guitarFilter_.getSelectedId() > 1 ? guitarFilter_.getText() : juce::String();
    const bool favOnly = favOnlyBtn_.getToggleState();
    const bool syxOnly = syxOnlyBtn_.getToggleState();

    for (const auto& e : store_.getEntries()) {
        const auto& s = e.snapshot;
        if (favOnly && !s.isFavorite) continue;
        if (syxOnly && !s.hasEmbeddedSyx()) continue;
        if (projFilter.isNotEmpty() && s.projectName != projFilter) continue;
        if (gtrFilter.isNotEmpty() && s.guitarName != gtrFilter) continue;

        if (q.isNotEmpty()) {
            const auto haystack = (s.presetName + " " + s.projectName + " " + s.trackName + " "
                                   + s.guitarName + " " + s.pickupPosition + " " + s.tuning + " "
                                   + s.primaryAmpModel + " " + s.primaryCabModel + " " + s.notes).toLowerCase();
            if (!haystack.contains(q)) continue;
        }
        filtered_.push_back(e);
    }

    listBox_.updateContent();
    repaint();
}

void VaultView::paint(juce::Graphics& g) {
    if (filtered_.empty()) {
        g.setFont(ConsoleLookAndFeel::uiMediumFont(14.0f));
        g.setColour(juce::Colour(StudioPalette::textMuted));
        const juce::String msg = store_.getEntries().empty()
            ? "Your Vault is empty. Capture a preset from the Rig view to archive it here."
            : "No presets match your current filters.";
        g.drawFittedText(msg, listBox_.getBounds().reduced(32), juce::Justification::centred, 2);
    }
}

void VaultView::resized() {
    auto area = getLocalBounds();
    auto top = area.removeFromTop(34);

    openFolderBtn_.setBounds(top.removeFromRight(72));
    top.removeFromRight(8);
    syxOnlyBtn_.setBounds(top.removeFromRight(52));
    top.removeFromRight(6);
    favOnlyBtn_.setBounds(top.removeFromRight(70));
    top.removeFromRight(10);
    guitarFilter_.setBounds(top.removeFromRight(146));
    top.removeFromRight(8);
    projectFilter_.setBounds(top.removeFromRight(146));
    top.removeFromRight(10);
    searchBox_.setBounds(top);

    area.removeFromTop(12);
    listBox_.setBounds(area);
}

int VaultView::getNumRows() {
    return static_cast<int>(filtered_.size());
}

void VaultView::paintListBoxItem(int, juce::Graphics&, int, int, bool) {}

juce::Component* VaultView::refreshComponentForRow(int rowNumber, bool, juce::Component* existing) {
    if (rowNumber < 0 || rowNumber >= static_cast<int>(filtered_.size()))
        return nullptr;
    auto* row = dynamic_cast<RowComponent*>(existing);
    if (row == nullptr)
        row = new RowComponent(*this);
    row->setEntry(filtered_[static_cast<size_t>(rowNumber)]);
    return row;
}

} // namespace axerecall
