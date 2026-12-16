cmake_minimum_required(VERSION 3.22)

# Build Universal Binary on macOS (Apple Silicon + Intel)
if(APPLE AND NOT DEFINED CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Build architectures for macOS" FORCE)
endif()

if(APPLE AND NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS deployment version" FORCE)
endif()

project(DonKeyReverb VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

set(PLUGIN_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND PLUGIN_FORMATS AU)
endif()

juce_add_plugin(DonKeyReverb
    COMPANY_NAME "Don - Key Audio"
    COMPANY_WEBSITE "https://github.com/manueljcamargop/don-key-reverb"
    BUNDLE_ID "com.donkeyaudio.donkeyreverb"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE DnKy
    PLUGIN_CODE DkRv
    FORMATS ${PLUGIN_FORMATS}
    PRODUCT_NAME "Don - Key Reverb"
)

juce_add_binary_data(DonKeyReverbAssets
    SOURCES
        Resources/Images/catedral.jpg
        Resources/Images/cueva.jpg
        Resources/Images/bano.jpg
        Resources/Images/oficina.jpg
        Resources/Images/pasillo_hotel.jpg
        Resources/Images/bodega.jpg
        Resources/Images/auto.jpg
        Resources/Images/subway.jpg
        Resources/Images/teatro.jpg
        Resources/Images/ascensor.jpg
        assets/don-key-audio-logo.png
        Resources/Fonts/Inter-Regular.ttf
        Resources/Fonts/Inter-SemiBold.ttf
        Resources/Fonts/Montserrat-Bold.ttf
)

target_sources(DonKeyReverb
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/Presets.h
        Source/LookAndFeel.h
        Source/EnvelopeVisualizer.h
        Source/CreditsModal.h
        Source/ReverbDSP.h
)

target_compile_definitions(DonKeyReverb
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(DonKeyReverb
    PRIVATE
        DonKeyReverbAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# Standalone DSP verification test executable
enable_testing()
add_executable(DonKeyReverbTests
    Tests/DspTests.cpp
)
target_include_directories(DonKeyReverbTests PRIVATE Source)
target_compile_definitions(DonKeyReverbTests PRIVATE JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0)
target_link_libraries(DonKeyReverbTests
    PRIVATE
        juce::juce_dsp
        juce::juce_audio_basics
)
add_test(NAME DonKeyReverbTests COMMAND DonKeyReverbTests)
