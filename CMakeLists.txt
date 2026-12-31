# RoutedMidi v0.2.11.11 · Build 107 · 30.12.2026 · Pre-Alpha (Phase 1)
# Aufbau wie Housi-Shuttered (JUCE 8.0.4, VST3 + Standalone, Windows).
cmake_minimum_required(VERSION 3.22)

# C++-Laufzeit fest einbauen -> Benutzer brauchen kein Visual C++ Redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# =====================================================================
#  VERSION: vier Zahlen Major.Minor.Patch.Revision (Versionsregel RoutedMidi, 21.11.2026):
#    - jede Aenderung: letzte Zahl +1 (Claude macht das automatisch)
#    - bei "update": dritte Zahl +1, letzte Zahl wieder 0
#  BUILD: fortlaufend von Hand hochzählen (Regelwerk, keine Zeitstempel)
# =====================================================================
project(RoutedMidi VERSION 0.2.11.11)
set(ROUTEDMIDI_BUILD 107)
set(ROUTEDMIDI_PHASE PreAlpha)

message(STATUS "RoutedMidi v${PROJECT_VERSION} ${ROUTEDMIDI_PHASE} (Build ${ROUTEDMIDI_BUILD})")

configure_file(Source/Version.h.in "${CMAKE_CURRENT_BINARY_DIR}/generated/Version.h" @ONLY)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE wird beim ersten Build automatisch von GitHub geladen (wie bei Shuttered)
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    ON
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(RoutedMidi
    COMPANY_NAME              "Housi Guntern"
    BUNDLE_ID                 "com.housiguntern.routedmidi"
    COMPANY_COPYRIGHT         "(c) Housi Guntern - Instagram / TikTok @housi_666"
    COMPANY_WEBSITE           "https://github.com/housi666/RoutedMidi"
    PLUGIN_MANUFACTURER_CODE  Hous
    PLUGIN_CODE               Rmid
    FORMATS                   VST3 Standalone
    PRODUCT_NAME              "RoutedMidi"
    VERSION                   ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}.${PROJECT_VERSION_PATCH}   # JUCE kennt nur drei Zahlen
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          TRUE
    NEEDS_MIDI_OUTPUT         TRUE
    IS_MIDI_EFFECT            TRUE
    COPY_PLUGIN_AFTER_BUILD   FALSE
    # Icon fuer App und Plugin: ab 48 px das grosse, bis 32 px die eigene kleine Fassung
    ICON_BIG                  "${CMAKE_CURRENT_SOURCE_DIR}/Logos/RoutedMidi-Icon-1024.png"
    ICON_SMALL                "${CMAKE_CURRENT_SOURCE_DIR}/Logos/RoutedMidi-Icon-klein-32.png"
    VST3_CATEGORIES           Fx
)

# JUCE erzeugt die Dateiversion (Eigenschaften > Details) sonst nur neu, wenn sich das Icon aendert (Vorbild Shuttered)
if(WIN32)
    get_target_property(ROUTEDMIDI_INFO_FILE RoutedMidi JUCE_INFO_FILE)
    get_target_property(ROUTEDMIDI_GEN_DIR RoutedMidi JUCE_GENERATED_SOURCES_DIRECTORY)
    add_custom_command(OUTPUT "${ROUTEDMIDI_GEN_DIR}/RoutedMidi_resources.rc" APPEND DEPENDS "${ROUTEDMIDI_INFO_FILE}")
endif()

# Schriften liegen gemeinsam fuer alle Plugins in "Claude Plugins\Fonts" (eine Ebene ueber dem Projektordner)
juce_add_binary_data(RoutedMidiFonts SOURCES
    ../Fonts/Inter-Regular.ttf
    ../Fonts/Inter-Bold.ttf
    ../Fonts/RussoOne-Regular.ttf
    Logos/RoutedMidi-Titel.svg
    Logos/Housi-Logo-Neu-Weiss.svg
    Rechtstexte.txt
)

target_sources(RoutedMidi PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_include_directories(RoutedMidi PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}/generated"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"
)

target_compile_definitions(RoutedMidi PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(RoutedMidi
    PRIVATE
        RoutedMidiFonts
        juce::juce_audio_utils
        juce::juce_cryptography
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
