cmake_minimum_required(VERSION 3.22)
project(VocalTune VERSION 1.0.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_OSX_DEPLOYMENT_TARGET "13.0")

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

set(PluginName VocalTune)
set(PluginManufacturer FatalAI)

juce_add_plugin(${PluginName}
    VERSION ${PROJECT_VERSION}
    COMPANY_NAME ${PluginManufacturer}
    FORMATS AU VST3 AAX
    PRODUCT_NAME "VocalTune"
    PLUGIN_MANUFACTURER_CODE Ftal
    PLUGIN_CODE VcTn
    DESCRIPTION "Professional AI-powered vocal pitch correction plugin"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    AU_SANDBOX_SAFE TRUE
    AAX_CATEGORY PitchShift
    COPY_PLUGIN_AFTER_BUILD TRUE
)

target_sources(${PluginName} PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/PitchDetector.cpp
    Source/PitchShifter.cpp
    Source/FormantShifter.cpp
    Source/ScaleQuantizer.cpp
    Source/KeyDetector.cpp
)

target_compile_features(${PluginName} PUBLIC cxx_std_17)

target_link_libraries(${PluginName} PRIVATE
    juce::juce_audio_basics
    juce::juce_audio_plugin_client
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_graphics
    juce::juce_gui_basics
    juce::juce_dsp
    juce::juce_events
)

if(APPLE)
    set_target_properties(${PluginName} PROPERTIES
        XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "Apple Development"
        XCODE_ATTRIBUTE_DEVELOPMENT_TEAM ""
    )
endif()
