#include "VaultStore.h"
#include <algorithm>

namespace axerecall {

VaultStore::VaultStore() {
    auto appData = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
    vaultRoot_ = appData.getChildFile("AxeControl Studio")
                        .getChildFile("AxeRecall")
                        .getChildFile("Vault");
    vaultRoot_.createDirectory();
    reload();
}

juce::File VaultStore::saveSnapshot(const PresetSnapshot& snapshot) {
    auto projectDir = vaultRoot_.getChildFile(snapshot.smartRelativeFolder());
    projectDir.createDirectory();

    const auto baseName = snapshot.smartDisplayFilename();
    auto targetFile = projectDir.getChildFile(baseName + ".axerecall");

    // If an entry with the same snapshot ID exists elsewhere, replace it cleanly
    for (const auto& e : entries_) {
        if (e.snapshot.id == snapshot.id && e.file != targetFile && e.file.existsAsFile()) {
            e.file.deleteFile();
            auto oldSyx = e.file.withFileExtension(".syx");
            if (oldSyx.existsAsFile()) oldSyx.deleteFile();
        }
    }

    const auto json = juce::JSON::toString(snapshot.toVar(true), true);
    targetFile.replaceWithText(json);

    // Also mirror a standard Fractal .syx sidecar so it's directly usable with Fractal-Bot / Axe-Edit
    if (snapshot.hasEmbeddedSyx()) {
        auto syxFile = targetFile.withFileExtension(".syx");
        syxFile.replaceWithData(snapshot.syxData.getData(), snapshot.syxData.getSize());
    }

    if (snapshot.projectName.isNotEmpty() && snapshot.projectName != "Untitled Session")
        setLastProjectName(snapshot.projectName);

    reload();
    return targetFile;
}

void VaultStore::reload() {
    entries_.clear();
    if (!vaultRoot_.isDirectory()) return;

    auto files = vaultRoot_.findChildFiles(juce::File::findFiles, true, "*.axerecall");
    for (const auto& f : files) {
        auto parsed = juce::JSON::parse(f);
        if (parsed.isObject()) {
            VaultEntry entry;
            entry.snapshot = PresetSnapshot::fromVar(parsed);
            entry.file = f;
            entries_.push_back(std::move(entry));
        }
    }

    std::sort(entries_.begin(), entries_.end(), [](const VaultEntry& a, const VaultEntry& b) {
        if (a.snapshot.isFavorite != b.snapshot.isFavorite)
            return a.snapshot.isFavorite > b.snapshot.isFavorite;
        return a.snapshot.capturedAtEpochMs > b.snapshot.capturedAtEpochMs;
    });
}

void VaultStore::toggleFavorite(const juce::String& snapshotId) {
    for (auto& e : entries_) {
        if (e.snapshot.id == snapshotId) {
            e.snapshot.isFavorite = !e.snapshot.isFavorite;
            e.file.replaceWithText(juce::JSON::toString(e.snapshot.toVar(true), true));
            break;
        }
    }
    reload();
}

bool VaultStore::deleteEntry(const juce::String& snapshotId) {
    for (const auto& e : entries_) {
        if (e.snapshot.id == snapshotId) {
            bool ok = e.file.deleteFile();
            auto syx = e.file.withFileExtension(".syx");
            if (syx.existsAsFile()) syx.deleteFile();
            reload();
            return ok;
        }
    }
    return false;
}

juce::File VaultStore::getSettingsFile() const {
    return vaultRoot_.getParentDirectory().getChildFile("settings.json");
}

juce::var VaultStore::loadSettings() const {
    auto f = getSettingsFile();
    if (f.existsAsFile()) {
        auto v = juce::JSON::parse(f);
        if (v.isObject()) return v;
    }
    return juce::var(new juce::DynamicObject());
}

void VaultStore::saveSettings(const juce::var& settings) const {
    auto f = getSettingsFile();
    f.getParentDirectory().createDirectory();
    f.replaceWithText(juce::JSON::toString(settings, true));
}

juce::String VaultStore::getLastProjectName() const {
    auto v = loadSettings();
    if (auto* obj = v.getDynamicObject()) {
        auto name = obj->getProperty("lastProjectName").toString().trim();
        if (name.isNotEmpty()) return name;
    }
    return "Untitled Session";
}

void VaultStore::setLastProjectName(const juce::String& name) {
    auto v = loadSettings();
    if (auto* obj = v.getDynamicObject()) {
        obj->setProperty("lastProjectName", name.trim());
        saveSettings(v);
    }
}

juce::StringArray VaultStore::getAllProjectNames() const {
    juce::StringArray names;
    for (const auto& e : entries_) {
        if (e.snapshot.projectName.isNotEmpty())
            names.addIfNotAlreadyThere(e.snapshot.projectName);
    }
    names.sortNatural();
    return names;
}

juce::StringArray VaultStore::getAllGuitarNames() const {
    auto guitars = defaultGuitarOptions();
    auto v = loadSettings();
    if (auto* obj = v.getDynamicObject()) {
        if (auto* arr = obj->getProperty("customGuitars").getArray()) {
            for (const auto& item : *arr) {
                auto g = item.toString().trim();
                if (g.isNotEmpty()) guitars.addIfNotAlreadyThere(g);
            }
        }
    }
    for (const auto& e : entries_) {
        if (e.snapshot.guitarName.isNotEmpty())
            guitars.addIfNotAlreadyThere(e.snapshot.guitarName);
    }
    return guitars;
}

void VaultStore::addCustomGuitar(const juce::String& guitarName) {
    const auto trimmed = guitarName.trim();
    if (trimmed.isEmpty()) return;
    auto v = loadSettings();
    if (auto* obj = v.getDynamicObject()) {
        juce::Array<juce::var> arr;
        if (auto* existing = obj->getProperty("customGuitars").getArray())
            arr = *existing;
        bool exists = false;
        for (const auto& item : arr)
            if (item.toString().equalsIgnoreCase(trimmed)) exists = true;
        if (!exists) {
            arr.add(trimmed);
            obj->setProperty("customGuitars", arr);
            saveSettings(v);
        }
    }
}

juce::String VaultStore::getUiSkin() const {
    auto v = loadSettings();
    if (auto* obj = v.getDynamicObject()) {
        auto s = obj->getProperty("uiSkin").toString().trim();
        if (s == "console" || s == "axefx3")
            return s;
    }
    return "axefx3";
}

void VaultStore::setUiSkin(const juce::String& skin) {
    auto v = loadSettings();
    if (auto* obj = v.getDynamicObject()) {
        obj->setProperty("uiSkin", skin);
        saveSettings(v);
    }
}

} // namespace axerecall
