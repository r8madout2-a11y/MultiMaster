cmake_minimum_required(VERSION 3.22)
project(MultiMaster VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(MultiMaster
    COMPANY_NAME "DJ MXIKE"
    PLUGIN_MANUFACTURER_CODE Mxik
    PLUGIN_CODE Mmst
    FORMATS VST3 Standalone
    VST3_CATEGORIES Fx Mastering
    PRODUCT_NAME "MultiMaster")
target_sources(MultiMaster PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(MultiMaster PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(MultiMaster PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
