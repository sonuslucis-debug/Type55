cmake_minimum_required(VERSION 3.22)

project(Type55 VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(external/JUCE)

# VST3 everywhere; AU as well on macOS for Logic/GarageBand.
set(TYPE55_FORMATS VST3 Standalone)

if (APPLE)
    list(APPEND TYPE55_FORMATS AU)
endif()

juce_add_plugin(Type55
    COMPANY_NAME "Sonus Lucis"
    BUNDLE_ID "com.sonuslucis.type55"
    VERSION 0.1.0
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE "Snus"
    PLUGIN_CODE "Ty55"
    FORMATS ${TYPE55_FORMATS}
    PRODUCT_NAME "Type 55"
)

juce_add_binary_data(Type55BinaryData
    SOURCES
        mockups/fonts/MontserratMedium.ttf
        mockups/fonts/MontserratSemiBold.ttf
)

target_sources(Type55 PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/dsp/Type55Engine.cpp
    Source/ui/Controls.cpp
    Source/ui/ExtendedOverlay.cpp
    Source/ui/Faceplate.cpp
    Source/ui/Keyboard.cpp
    Source/ui/MeterDisplay.cpp
    Source/ui/PresetDisplay.cpp
    Source/ui/Section.cpp
    Source/ui/Type55LookAndFeel.cpp
    Source/presets/PresetManager.cpp
    Source/midi/MidiLearnManager.cpp
    Source/tuning/TuningManager.cpp
)

target_compile_definitions(Type55 PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_STANDALONE_APPLICATION=1
)

target_link_libraries(Type55 PRIVATE
    Type55BinaryData
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

#------------------------------------------------------------------------------------------
# Offline engine smoke test (no GUI): proves the voice makes sound and releases cleanly.
juce_add_console_app(Type55EngineTest PRODUCT_NAME "Type55EngineTest")

target_sources(Type55EngineTest PRIVATE
    tests/EngineSmoke.cpp
    Source/dsp/Type55Engine.cpp
)

target_include_directories(Type55EngineTest PRIVATE Source)

target_compile_definitions(Type55EngineTest PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
)

target_link_libraries(Type55EngineTest PRIVATE
    juce::juce_audio_basics
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)
