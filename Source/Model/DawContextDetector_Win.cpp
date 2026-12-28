#include "DawContextDetector.h"

#if JUCE_WINDOWS
#define NOMINMAX
#include <windows.h>
#include <cstring>

namespace axerecall {

static bool isIgnoredWindowTitle(const juce::String& t) {
    const auto lower = t.trim().toLowerCase();
    if (lower.isEmpty()) return true;
    static const char* kIgnored[] = {
        "axerecall", "preferences", "settings", "mixer", "transport",
        "plug-in", "plugin", "about ", "untitled"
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

    static const char* kPrefixes[] = {
        "Cubase Pro Project - ", "Cubase Artist Project - ", "Cubase Elements Project - ",
        "Cubase Project - ", "Nuendo Project - ", "Edit: ", "Mix: "
    };
    for (const auto* pre : kPrefixes) {
        if (s.startsWithIgnoreCase(pre))
            s = s.substring(static_cast<int>(std::strlen(pre))).trim();
    }

    const int dashReaper = s.indexOfIgnoreCase(" - REAPER");
    if (dashReaper > 0) s = s.substring(0, dashReaper).trim();

    const int dashAbleton = s.indexOfIgnoreCase(" - Ableton Live");
    if (dashAbleton > 0) s = s.substring(0, dashAbleton).trim();

    const int dashStudioOne = s.indexOfIgnoreCase(" - Studio One");
    if (dashStudioOne > 0) s = s.substring(0, dashStudioOne).trim();

    const int dashFL = s.indexOfIgnoreCase(" - FL Studio");
    if (dashFL > 0) s = s.substring(0, dashFL).trim();

    static const char* kSuffixes[] = { " [modified]", " (modified)", "*" };
    for (const auto* suf : kSuffixes) {
        if (s.endsWithIgnoreCase(suf))
            s = s.dropLastCharacters(static_cast<int>(std::strlen(suf))).trim();
    }

    static const char* kExts[] = { ".song", ".als", ".rpp", ".cpr", ".npr", ".ptx", ".flp" };
    for (const auto* ext : kExts) {
        if (s.endsWithIgnoreCase(ext))
            s = s.dropLastCharacters(static_cast<int>(std::strlen(ext))).trim();
    }

    if (isIgnoredWindowTitle(s) || s.equalsIgnoreCase(hostAppName))
        return {};

    return s;
}

namespace {
struct EnumCtx {
    DWORD pid = 0;
    juce::String hostAppName;
    juce::String foundProject;
};

BOOL CALLBACK enumWindowsProc(HWND hwnd, LPARAM lParam) {
    auto* ctx = reinterpret_cast<EnumCtx*>(lParam);
    DWORD winPid = 0;
    GetWindowThreadProcessId(hwnd, &winPid);
    if (winPid != ctx->pid || !IsWindowVisible(hwnd))
        return TRUE;

    wchar_t buf[512] = {};
    const int len = GetWindowTextW(hwnd, buf, 511);
    if (len > 0) {
        const juce::String raw(buf);
        const auto parsed = DawContextDetector::parseProjectNameFromWindowTitle(raw, ctx->hostAppName);
        if (parsed.isNotEmpty()) {
            ctx->foundProject = parsed;
            return FALSE; // stop enumerating
        }
    }
    return TRUE;
}
} // namespace

DetectedDawContext DawContextDetector::detectHostContext() {
    DetectedDawContext ctx;
    wchar_t exePath[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    ctx.hostAppName = juce::File(juce::String(exePath)).getFileNameWithoutExtension();
    ctx.isRunningInDaw = !ctx.hostAppName.equalsIgnoreCase("AxeRecall") && ctx.hostAppName.isNotEmpty();

    if (!ctx.isRunningInDaw)
        return ctx;

    EnumCtx ectx;
    ectx.pid = GetCurrentProcessId();
    ectx.hostAppName = ctx.hostAppName;
    EnumWindows(enumWindowsProc, reinterpret_cast<LPARAM>(&ectx));
    ctx.projectName = ectx.foundProject;
    return ctx;
}

} // namespace axerecall
#endif
