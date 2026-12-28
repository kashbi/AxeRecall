#include "PresetSnapshot.h"

namespace axerecall {

juce::String PresetSnapshot::sanitizePathComponent(const juce::String& raw, const juce::String& fallback) {
    juce::String cleaned = raw.trim();
    const juce::String illegal = "/\\:*?\"<>|";
    for (int i = 0; i < illegal.length(); ++i)
        cleaned = cleaned.replaceCharacter(illegal[i], '-');
    while (cleaned.contains("  "))
        cleaned = cleaned.replace("  ", " ");
    cleaned = cleaned.trim();
    return cleaned.isEmpty() ? fallback : cleaned.substring(0, 64);
}

juce::String PresetSnapshot::smartRelativeFolder() const {
    return sanitizePathComponent(projectName, "Untitled Session");
}

juce::String PresetSnapshot::smartDisplayFilename() const {
    const auto track = sanitizePathComponent(trackName, "Guitar Track");
    const auto guitar = sanitizePathComponent(guitarName, "Guitar");
    const auto preset = sanitizePathComponent(presetName, "Preset");
    const auto sceneTag = "S" + juce::String(juce::jlimit(0, 7, activeScene) + 1);
    juce::String name = track + " - " + guitar;
    if (pickupPosition.isNotEmpty())
        name += " (" + sanitizePathComponent(pickupPosition, "Bridge") + ")";
    name += " [" + preset + " " + sceneTag + "]";
    return name;
}

juce::String PresetSnapshot::smartVaultPreviewPath() const {
    return "Vault / " + smartRelativeFolder() + " / " + smartDisplayFilename() + ".axerecall";
}

juce::var PresetSnapshot::toVar(bool includeSyx) const {
    auto* obj = new juce::DynamicObject();
    obj->setProperty("version", 1);
    obj->setProperty("id", id.isNotEmpty() ? id : juce::Uuid().toString());
    obj->setProperty("projectName", projectName);
    obj->setProperty("trackName", trackName);
    obj->setProperty("guitarName", guitarName);
    obj->setProperty("pickupPosition", pickupPosition);
    obj->setProperty("tuning", tuning);
    obj->setProperty("notes", notes);
    obj->setProperty("isFavorite", isFavorite);
    obj->setProperty("capturedAtEpochMs", capturedAtEpochMs);

    obj->setProperty("hardwareModel", static_cast<int>(hardwareModel));
    obj->setProperty("presetSlot", presetSlot);
    obj->setProperty("presetName", presetName);
    obj->setProperty("activeScene", activeScene);
    obj->setProperty("tempoBpm", tempoBpm);
    obj->setProperty("primaryAmpModel", primaryAmpModel);
    obj->setProperty("primaryCabModel", primaryCabModel);

    juce::Array<juce::var> scenesArr;
    for (const auto& s : sceneNames)
        scenesArr.add(s);
    obj->setProperty("sceneNames", scenesArr);

    juce::Array<juce::var> chainArr;
    for (const auto& b : signalChain) {
        auto* bObj = new juce::DynamicObject();
        bObj->setProperty("blockID", b.blockID);
        bObj->setProperty("column", b.column);
        bObj->setProperty("row", b.row);
        bObj->setProperty("bypassed", b.bypassed);
        bObj->setProperty("channelIndex", b.channelIndex);
        bObj->setProperty("label", b.label);
        bObj->setProperty("modelName", b.modelName);
        chainArr.add(juce::var(bObj));
    }
    obj->setProperty("signalChain", chainArr);

    if (includeSyx && syxData.getSize() > 0)
        obj->setProperty("syxBase64", syxData.toBase64Encoding());

    return juce::var(obj);
}

PresetSnapshot PresetSnapshot::fromVar(const juce::var& v) {
    PresetSnapshot s;
    auto* obj = v.getDynamicObject();
    if (obj == nullptr) return s;

    s.id = obj->getProperty("id").toString();
    if (s.id.isEmpty()) s.id = juce::Uuid().toString();

    if (obj->hasProperty("projectName")) s.projectName = obj->getProperty("projectName").toString();
    if (obj->hasProperty("trackName")) s.trackName = obj->getProperty("trackName").toString();
    if (obj->hasProperty("guitarName")) s.guitarName = obj->getProperty("guitarName").toString();
    if (obj->hasProperty("pickupPosition")) s.pickupPosition = obj->getProperty("pickupPosition").toString();
    if (obj->hasProperty("tuning")) s.tuning = obj->getProperty("tuning").toString();
    if (obj->hasProperty("notes")) s.notes = obj->getProperty("notes").toString();
    s.isFavorite = static_cast<bool>(obj->getProperty("isFavorite"));
    s.capturedAtEpochMs = static_cast<juce::int64>(obj->getProperty("capturedAtEpochMs"));

    const int modelInt = static_cast<int>(obj->getProperty("hardwareModel"));
    if (modelInt == static_cast<int>(FractalModel::FM3)) s.hardwareModel = FractalModel::FM3;
    else if (modelInt == static_cast<int>(FractalModel::FM9)) s.hardwareModel = FractalModel::FM9;
    else s.hardwareModel = FractalModel::AxeFxIII;

    s.presetSlot = static_cast<int>(obj->getProperty("presetSlot"));
    s.presetName = obj->getProperty("presetName").toString();
    s.activeScene = juce::jlimit(0, 7, static_cast<int>(obj->getProperty("activeScene")));
    const int bpm = static_cast<int>(obj->getProperty("tempoBpm"));
    s.tempoBpm = (bpm >= 30 && bpm <= 250) ? bpm : 120;
    s.primaryAmpModel = obj->getProperty("primaryAmpModel").toString();
    s.primaryCabModel = obj->getProperty("primaryCabModel").toString();

    if (auto* scenesArr = obj->getProperty("sceneNames").getArray()) {
        for (int i = 0; i < juce::jmin(8, scenesArr->size()); ++i)
            s.sceneNames[static_cast<size_t>(i)] = (*scenesArr)[i].toString();
    }

    if (auto* chainArr = obj->getProperty("signalChain").getArray()) {
        for (const auto& item : *chainArr) {
            if (auto* bObj = item.getDynamicObject()) {
                SnapshotBlockInfo b;
                b.blockID = static_cast<int>(bObj->getProperty("blockID"));
                b.column = static_cast<int>(bObj->getProperty("column"));
                b.row = static_cast<int>(bObj->getProperty("row"));
                b.bypassed = static_cast<bool>(bObj->getProperty("bypassed"));
                b.channelIndex = static_cast<int>(bObj->getProperty("channelIndex"));
                b.label = bObj->getProperty("label").toString();
                b.modelName = bObj->getProperty("modelName").toString();
                s.signalChain.push_back(b);
            }
        }
    }

    const auto b64 = obj->getProperty("syxBase64").toString();
    if (b64.isNotEmpty())
        s.syxData.fromBase64Encoding(b64);

    return s;
}

} // namespace axerecall
