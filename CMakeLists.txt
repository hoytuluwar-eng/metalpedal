cmake_minimum_required(VERSION 3.22)

# macOS: Universal Binary (Apple Silicon + Intel). Muss VOR project() stehen.
if (CMAKE_HOST_APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "")
endif()

project(DeepAmp VERSION 0.1.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows: Laufzeitbibliothek einbinden, damit das Plugin auch ohne Visual-C++-Redistributable laeuft
if (MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.15
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(DeepAmp
    COMPANY_NAME                "DeepAmp"
    PRODUCT_NAME                "DeepAmp"
    PLUGIN_MANUFACTURER_CODE    Dpam
    PLUGIN_CODE                 Dpa1
    FORMATS                     VST3 Standalone
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    MICROPHONE_PERMISSION_ENABLED TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE)

# Schriften einbetten (flache Ordnerstruktur: alle Dateien liegen im Hauptordner)
juce_add_binary_data(DeepAmpAssets SOURCES Title.ttf Label.ttf)
set_target_properties(DeepAmpAssets PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

target_sources(DeepAmp PRIVATE
    PluginProcessor.cpp
    PluginEditor.cpp)

target_compile_definitions(DeepAmp PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_include_directories(DeepAmp PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(DeepAmp
    PRIVATE
        DeepAmpAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
