cmake_minimum_required(VERSION 3.22)
project(KinglyAmbience VERSION 0.3.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4)
FetchContent_MakeAvailable(JUCE)
file(GLOB OGG CONFIGURE_DEPENDS assets/*.ogg)
juce_add_binary_data(Assets SOURCES logo.png ${OGG})
set_target_properties(Assets PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

# Two products from one codebase, so you can install and compare both
function(add_version target code name midiArp)
  juce_add_plugin(${target} PRODUCT_NAME "${name}" COMPANY_NAME "ON Productions"
    PLUGIN_MANUFACTURER_CODE Onpr PLUGIN_CODE ${code} BUNDLE_ID com.onproductions.${target}
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/icon.png"
    FORMATS VST3 AU Standalone IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE)
  target_sources(${target} PRIVATE Plugin.cpp)
  target_compile_definitions(${target} PUBLIC KA_MIDI_ARP=${midiArp} KA_NAME="${name}"
    JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
  target_link_libraries(${target} PRIVATE Assets juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
endfunction()
add_version(KALoops KaLp "Kingly Ambience Loops" 0)
add_version(KAPluck KaPk "Kingly Ambience Pluck" 1)
