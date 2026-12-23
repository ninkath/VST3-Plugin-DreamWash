cmake_minimum_required(VERSION 3.22)

project(DreamWash VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Link the MSVC runtime statically so the plugin runs without the VC++ redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# JUCE is fetched at configure time. Point DREAMWASH_JUCE_PATH at a local copy to skip the download.
if(DEFINED DREAMWASH_JUCE_PATH)
    add_subdirectory("${DREAMWASH_JUCE_PATH}" juce EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.9
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(DreamWash
    COMPANY_NAME                "DreamWash"
    PLUGIN_MANUFACTURER_CODE    Drwh
    PLUGIN_CODE                 Dwsh
    FORMATS                     VST3
    PRODUCT_NAME                "DreamWash"
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES             Fx Reverb Delay Modulation
    COPY_PLUGIN_AFTER_BUILD     FALSE)

juce_add_binary_data(DreamWashData SOURCES
    Assets/Fonts/BebasNeue-Regular.ttf
    Assets/Fonts/Michroma-Regular.ttf
    Assets/Fonts/ArchivoBlack-Regular.ttf
    Assets/Fonts/DMSerifDisplay-Regular.ttf
    Assets/Fonts/Righteous-Regular.ttf
    Assets/Fonts/ShadowsIntoLight.ttf)

set_target_properties(DreamWashData PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

target_sources(DreamWash PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/ui/Controls.h
    Source/ui/Pedals.h
    Source/ui/Table.h
    Source/dsp/Common.h
    Source/dsp/ReverbCore.h
    Source/dsp/Tvilling.h
    Source/dsp/Nordlys.h
    Source/dsp/Ekko.h
    Source/dsp/Natt.h)

target_include_directories(DreamWash PRIVATE Source)

target_compile_definitions(DreamWash PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0)

if(MSVC)
    target_compile_options(DreamWash PRIVATE /utf-8)
endif()

target_link_libraries(DreamWash
    PRIVATE
        DreamWashData
        juce::juce_audio_processors
        juce::juce_gui_basics
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
