#pragma once

#include "PresetSnapshot.h"
#include <juce_core/juce_core.h>
#include <vector>

namespace axerecall {

struct VaultEntry {
    PresetSnapshot snapshot;
    juce::File file;
};

class VaultStore {
public:
    VaultStore();

    juce::File getVaultRoot() const { return vaultRoot_; }

    // Saves snapshot into Vault/<Project>/<SmartFilename>.axerecall (+ optional .syx sidecar)
    juce::File saveSnapshot(const PresetSnapshot& snapshot);

    // Reloads all .axerecall entries from Vault
    void reload();
    const std::vector<VaultEntry>& getEntries() const { return entries_; }

    void toggleFavorite(const juce::String& snapshotId);
    bool deleteEntry(const juce::String& snapshotId);

    // Remembers last used project name & custom guitars across plugin instances
    juce::String getLastProjectName() const;
    void setLastProjectName(const juce::String& name);

    juce::StringArray getAllProjectNames() const;
    juce::StringArray getAllGuitarNames() const;
    void addCustomGuitar(const juce::String& guitarName);

    juce::String getUiSkin() const;
    void setUiSkin(const juce::String& skin);

private:
    juce::File getSettingsFile() const;
    juce::var loadSettings() const;
    void saveSettings(const juce::var& settings) const;

    juce::File vaultRoot_;
    std::vector<VaultEntry> entries_;
};

} // namespace axerecall
