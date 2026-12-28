cmake_minimum_required(VERSION 3.22)

project(AxeRecall VERSION 1.0.3 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "13.0" CACHE STRING "Minimum macOS deployment version")

add_subdirectory(external/JUCE)

if(APPLE)
    set(AXERECALL_FORMATS AU VST3 Standalone)
else()
    set(AXERECALL_FORMATS VST3 Standalone)
endif()

juce_add_plugin(AxeRecall
    COMPANY_NAME "AxeControl Studio"
    BUNDLE_ID "com.axecontrol.axerecall"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE AxCs
    PLUGIN_CODE AxRl
    FORMATS ${AXERECALL_FORMATS}
    PRODUCT_NAME "AxeRecall"
    AU_MAIN_TYPE kAudioUnitType_Effect
)

target_sources(AxeRecall
    PRIVATE
        Source/Protocol/FractalSysex.h
        Source/Protocol/FractalSysex.cpp
        Source/Protocol/FractalMidiEngine.h
        Source/Protocol/FractalMidiEngine.cpp
        Source/Model/PresetSnapshot.h
        Source/Model/PresetSnapshot.cpp
        Source/Model/VaultStore.h
        Source/Model/VaultStore.cpp
        Source/Model/DawContextDetector.h
        $<$<BOOL:${APPLE}>:Source/Model/DawContextDetector_Mac.mm>
        $<$<BOOL:${WIN32}>:Source/Model/DawContextDetector_Win.cpp>
        Source/UI/ConsoleLookAndFeel.h
        Source/UI/ConsoleLookAndFeel.cpp
        Source/UI/SignalChainStrip.h
        Source/UI/SignalChainStrip.cpp
        Source/UI/AxeFxHardwareView.h
        Source/UI/AxeFxHardwareView.cpp
        Source/UI/VaultView.h
        Source/UI/VaultView.cpp
        Source/PluginProcessor.h
        Source/PluginProcessor.cpp
        Source/PluginEditor.h
        Source/PluginEditor.cpp
)

target_include_directories(AxeRecall
    PRIVATE
        Source
)

target_compile_definitions(AxeRecall
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0
)

target_link_libraries(AxeRecall
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
