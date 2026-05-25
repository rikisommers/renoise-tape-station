cmake_minimum_required(VERSION 3.15)
project(Smackos808Sim VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
# Fetch JUCE
# ---------------------------------------------------------------------------
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        7.0.12
)
FetchContent_MakeAvailable(JUCE)

# ---------------------------------------------------------------------------
# Embed all 34 WAV samples as binary data
# ---------------------------------------------------------------------------
juce_add_binary_data(Smackos808SimData SOURCES
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/BD tone 1 decay 1-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/BD tone 1 decay 3-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/BD tone 2 decay 1-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/BD tone 2 decay 2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/BD tone 2 decay 3-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/BD tone 3 decay 3-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/BD tone 4 decay 1-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/BD tone 4 decay 4-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/SN tone 2 snap 1-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/SN tone 3 snap 2-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/SN tone 4 snap 3-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/SN tone 4 snap 4-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/Handclap 2-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/SnHandclap 1-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/SnHandclap 4-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/ClosedHat 1-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/ClosedHat 2-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/OpenHat decay 1-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/OpenHat decay 4-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/Oh+Ch-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/Claves-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/CowBell-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/Maracas-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/RimShot-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/TriggerZap-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/HiConga 3-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/MidConga 3-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/LowConga 3-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/HiTom 2-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/MidTom 3-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/LowTom 3-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/Cymbal tone 1 decay 1-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/Cymbal tone 2 decay 3-2.wav"
    "../resources/Smackos808simJuniorGnomeVersion/Samples/Imported/Cymbal tone 4 decay 4-2.wav"
)

# ---------------------------------------------------------------------------
# Plugin target
# ---------------------------------------------------------------------------
juce_add_plugin(Smackos808Sim
    COMPANY_NAME            "Smackos"
    PLUGIN_MANUFACTURER_CODE Smck
    PLUGIN_CODE             S808
    FORMATS                 VST3 AU Standalone
    PRODUCT_NAME            "Smackos 808 Sim"
    IS_SYNTH                TRUE
    NEEDS_MIDI_INPUT        TRUE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES         "Instrument|Drums"
    AU_MAIN_TYPE            kAudioUnitType_MusicDevice
)

target_sources(Smackos808Sim PRIVATE
    Source/DrumPadSound.cpp
    Source/DrumVoice.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_compile_definitions(Smackos808Sim PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(Smackos808Sim PRIVATE
    Smackos808SimData
    juce::juce_audio_utils
    juce::juce_audio_plugin_client
    juce::juce_dsp
)
