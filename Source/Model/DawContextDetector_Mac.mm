#include "DawContextDetector.h"

#if JUCE_MAC
#import <Cocoa/Cocoa.h>

namespace axerecall {

static bool isIgnoredWindowTitle(const juce::String& t) {
    const auto lower = t.trim().toLowerCase();
    if (lower.isEmpty()) return true;
    static const char* kIgnored[] = {
        "axerecall", "preferences", "settings", "audio/midi", "mixer",
        "transport", "inspector", "library", "plug-in", "plugin",
        "about ", "console", "color", "fonts", "open", "save", "untitled"
    };
    for (const auto* word : kIgnored)
        if (lower == word || lower.startsWith(word))
            return true;
    return false;
}

juce::String DawContextDetector::parseProjectNameFromWindowTitle(const juce::String& rawTitle,
                                                                 const juce::String& hostAppName) {
    juce::String s = rawTitle.trim();
    if (s.isEmpty()) return {};

    // Remove common leading prefixes (Cubase, Nuendo, Pro Tools)
    static const char* kPrefixes[] = {
        "Cubase Pro Project - ", "Cubase Artist Project - ", "Cubase Elements Project - ",
        "Cubase Project - ", "Nuendo Project - ", "Edit: ", "Mix: "
    };
    for (const auto* pre : kPrefixes) {
        if (s.startsWithIgnoreCase(pre))
            s = s.substring(static_cast<int>(std::strlen(pre))).trim();
    }

    // Remove common trailing DAW suffixes
    const int dashReaper = s.indexOfIgnoreCase(" - REAPER");
    if (dashReaper > 0) s = s.substring(0, dashReaper).trim();

    const int dashAbleton = s.indexOfIgnoreCase(" - Ableton Live");
    if (dashAbleton > 0) s = s.substring(0, dashAbleton).trim();

    const int dashStudioOne = s.indexOfIgnoreCase(" - Studio One");
    if (dashStudioOne > 0) s = s.substring(0, dashStudioOne).trim();

    const int dashFL = s.indexOfIgnoreCase(" - FL Studio");
    if (dashFL > 0) s = s.substring(0, dashFL).trim();

    const int dashLuna = s.indexOfIgnoreCase(" - LUNA");
    if (dashLuna > 0) s = s.substring(0, dashLuna).trim();

    static const char* kSuffixes[] = {
        " - Tracks", " - Mixer", " - Score", " - Piano Roll", " - Smart Controls",
        " [modified]", " (modified)", " - Edited", " — Edited", "*"
    };
    for (const auto* suf : kSuffixes) {
        if (s.endsWithIgnoreCase(suf))
            s = s.dropLastCharacters(static_cast<int>(std::strlen(suf))).trim();
    }

    // Remove host app suffix if still present
    if (hostAppName.isNotEmpty() && s.endsWithIgnoreCase(" - " + hostAppName))
        s = s.dropLastCharacters(hostAppName.length() + 3).trim();

    // Strip known DAW project file extensions
    static const char* kExts[] = {
        ".logicx", ".song", ".als", ".rpp", ".cpr", ".npr", ".ptx", ".band", ".concert", ".flp", ".luna"
    };
    for (const auto* ext : kExts) {
        if (s.endsWithIgnoreCase(ext))
            s = s.dropLastCharacters(static_cast<int>(std::strlen(ext))).trim();
    }

    if (isIgnoredWindowTitle(s) || s.equalsIgnoreCase(hostAppName))
        return {};

    return s;
}

DetectedDawContext DawContextDetector::detectHostContext() {
    DetectedDawContext ctx;

    @autoreleasepool {
        NSRunningApplication* app = [NSRunningApplication currentApplication];
        NSString* appName = app.localizedName ?: @"";
        ctx.hostAppName = juce::String::fromUTF8([appName UTF8String]);
        ctx.isRunningInDaw = !ctx.hostAppName.equalsIgnoreCase("AxeRecall") && ctx.hostAppName.isNotEmpty();

        if (!ctx.isRunningInDaw)
            return ctx;

        // 1. Try NSDocumentController currentDocument first (Logic Pro, GarageBand, etc.)
        NSDocumentController* dc = [NSDocumentController sharedDocumentController];
        if (dc != nil) {
            NSDocument* doc = dc.currentDocument;
            if (doc == nil && dc.documents.count > 0)
                doc = dc.documents.firstObject;
            if (doc != nil) {
                NSString* disp = doc.displayName;
                if (disp != nil && disp.length > 0) {
                    const auto parsed = parseProjectNameFromWindowTitle(
                        juce::String::fromUTF8([disp UTF8String]), ctx.hostAppName);
                    if (parsed.isNotEmpty()) {
                        ctx.projectName = parsed;
                        return ctx;
                    }
                }
            }
        }

        // 2. Scan mainWindow & orderedWindows for the host DAW's primary project window
        if (NSApp != nil) {
            NSMutableArray<NSWindow*>* candidates = [NSMutableArray array];
            if (NSApp.mainWindow != nil)
                [candidates addObject:NSApp.mainWindow];
            if (NSApp.orderedWindows != nil)
                [candidates addObjectsFromArray:NSApp.orderedWindows];

            for (NSWindow* win in candidates) {
                if (win == nil || !win.isVisible) continue;
                NSString* title = win.title;
                if (title == nil || title.length == 0) continue;
                const auto raw = juce::String::fromUTF8([title UTF8String]);
                const auto parsed = parseProjectNameFromWindowTitle(raw, ctx.hostAppName);
                if (parsed.isNotEmpty()) {
                    ctx.projectName = parsed;
                    return ctx;
                }
            }
        }
    }

    return ctx;
}

} // namespace axerecall
#endif
