cmake_minimum_required(VERSION 3.22)
project(KinglyAmbience VERSION 1.0.1)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4)
FetchContent_MakeAvailable(JUCE)
file(GLOB OGG CONFIGURE_DEPENDS assets/*.ogg)
juce_add_binary_data(Assets SOURCES logo.png Cinzel.ttf ${OGG})
set_target_properties(Assets PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

juce_add_plugin(KingAmb PRODUCT_NAME "Kingly Ambience" COMPANY_NAME "ON Productions"
  PLUGIN_MANUFACTURER_CODE Onpr PLUGIN_CODE KgAm BUNDLE_ID com.onproductions.kinglyambience
  ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/icon.png"
  FORMATS VST3 AU Standalone IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE)
target_sources(KingAmb PRIVATE Plugin.cpp)
target_compile_definitions(KingAmb PUBLIC KA_NAME="Kingly Ambience" JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(KingAmb PRIVATE Assets juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
