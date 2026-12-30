cmake_minimum_required(VERSION 3.22)
project(Ditty VERSION 1.3.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>") # no VC++ redistributable needed

option(DITTY_TESTS "Build the test programs" OFF)
set(JUCE_PATH "" CACHE PATH "Use a local JUCE checkout instead of downloading it")

if(JUCE_PATH)
    add_subdirectory(${JUCE_PATH} JUCE EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(Ditty
    PRODUCT_NAME "Ditty"
    COMPANY_NAME "Ditty"
    BUNDLE_ID com.ditty.melodygenerator
    PLUGIN_MANUFACTURER_CODE Dtty
    PLUGIN_CODE Dty1
    FORMATS VST3
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    VST3_CATEGORIES Instrument Generator
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(DittyAssets SOURCES
    Assets/ChakraPetch-Medium.ttf Assets/ChakraPetch-Bold.ttf Assets/ZenDots-Regular.ttf)

target_sources(Ditty PRIVATE Source/Engine.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(Ditty PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0)
target_link_libraries(Ditty
    PRIVATE DittyAssets juce::juce_audio_processors juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

if(DITTY_TESTS)
    add_executable(EngineTests Tests/EngineTests.cpp Source/Engine.cpp)

    juce_add_console_app(PluginTests)
    target_sources(PluginTests PRIVATE Tests/PluginTests.cpp Source/Engine.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(PluginTests PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0)
    target_link_libraries(PluginTests PRIVATE DittyAssets juce::juce_audio_processors juce::juce_gui_basics juce::juce_recommended_config_flags)
endif()
