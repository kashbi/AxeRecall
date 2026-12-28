#pragma once

#include <juce_core/juce_core.h>

namespace axerecall {

struct DetectedDawContext {
    juce::String hostAppName;
    juce::String projectName;
    bool isRunningInDaw = false;
};

class DawContextDetector {
public:
    // Inspects the host DAW process windows/documents (macOS AppKit / Windows Win32)
    static DetectedDawContext detectHostContext();

    // Cleans a raw DAW window title into a clean song/project name
    static juce::String parseProjectNameFromWindowTitle(const juce::String& rawTitle,
                                                        const juce::String& hostAppName);
};

} // namespace axerecall
