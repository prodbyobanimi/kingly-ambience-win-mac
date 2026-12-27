cmake_minimum_required(VERSION 3.22)
project(DronePad VERSION 0.1.0)
set(CMAKE_CXX_STANDARD 17)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(DronePad
  PRODUCT_NAME "Kingly Ambience" COMPANY_NAME "ON Productions" PLUGIN_MANUFACTURER_CODE Mine PLUGIN_CODE Drn1
  FORMATS VST3 AU Standalone IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE)
target_sources(DronePad PRIVATE Plugin.cpp)
juce_add_binary_data(Assets SOURCES logo.png)
target_compile_definitions(DronePad PUBLIC JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(DronePad PRIVATE Assets juce::juce_audio_utils juce::juce_dsp PUBLIC juce::juce_recommended_config_flags)
