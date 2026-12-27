cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
project(NocturneVX3 VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.8
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

if(APPLE)
    set(RM_FORMATS VST3 AU Standalone)
else()
    set(RM_FORMATS VST3 Standalone)
endif()

juce_add_plugin(NocturneVX3
    COMPANY_NAME "Daft Grunge Audio"
    PRODUCT_NAME "Nocturne VX-3"
    PLUGIN_MANUFACTURER_CODE Dgau
    PLUGIN_CODE Nvx3
    BUNDLE_ID com.daftgrunge.nocturnevx3
    AU_MAIN_TYPE kAudioUnitType_Effect
    HARDENED_RUNTIME_ENABLED FALSE
    FORMATS ${RM_FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    VST3_CATEGORIES Fx Reverb
    COPY_PLUGIN_AFTER_BUILD FALSE)

file(GLOB RM_ASSETS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/Assets/*.png ${CMAKE_CURRENT_SOURCE_DIR}/Assets/*.jpg ${CMAKE_CURRENT_SOURCE_DIR}/Assets/*.ttf)
juce_add_binary_data(VXAssets SOURCES ${RM_ASSETS})
set_target_properties(VXAssets PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_sources(NocturneVX3 PRIVATE
    Source/Parameters.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_include_directories(NocturneVX3 PRIVATE Source)

target_compile_definitions(NocturneVX3 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(NocturneVX3
    PRIVATE
        VXAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Offline test tool (Linux CI / local checks): renders audio through the processor
# and a snapshot of the editor. Not needed to build the plugin.
option(RM_BUILD_TESTS "Build the offline test tool" OFF)
if(RM_BUILD_TESTS)
    juce_add_console_app(VXTest PRODUCT_NAME "VXTest")
    target_sources(VXTest PRIVATE tests/OfflineTest.cpp Source/Parameters.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_include_directories(VXTest PRIVATE Source)
    target_compile_definitions(VXTest PRIVATE JucePlugin_Name="Nocturne VX-3" JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 RM_OFFLINE_TEST=1)
    target_link_libraries(VXTest PRIVATE VXAssets juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
