cmake_minimum_required(VERSION 3.22)
project(DESKTWIN_LINK VERSION 1.0.0)

# Use a local JUCE checkout if given (-DJUCE_DIR=...), otherwise fetch the pinned release.
if(DEFINED JUCE_DIR)
  add_subdirectory(${JUCE_DIR} juce)
else()
  include(FetchContent)
  FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.15 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(juce)
endif()

set(DT_FORMATS VST3)
if(APPLE)
  list(APPEND DT_FORMATS AU AAX)
elseif(WIN32)
  list(APPEND DT_FORMATS AAX)
endif()

juce_add_plugin(DeskTwinLink
  COMPANY_NAME "Ben Cloud Solutions"
  COMPANY_EMAIL "bencloudsolutions@gmail.com"
  BUNDLE_ID com.bencloudsolutions.desktwin.plugin
  PLUGIN_MANUFACTURER_CODE Bcsl
  PLUGIN_CODE Dtlk
  PRODUCT_NAME "DeskTwin"
  FORMATS ${DT_FORMATS}
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  VST3_CATEGORIES Fx Analyzer
  AU_MAIN_TYPE kAudioUnitType_Effect
  COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(DeskTwinLink PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)

# Optional console edition that starts preset to one desk, e.g. -DDT_DESK_NAME="Audient ASP8024-HE" -DDT_DESK_CH=48.
set(DT_DESK_NAME "" CACHE STRING "Console a dedicated edition starts with")
set(DT_DESK_CH 0 CACHE STRING "Channel count for that console")
if(DT_DESK_NAME)
  target_compile_definitions(DeskTwinLink PUBLIC DT_DESK_NAME="${DT_DESK_NAME}" DT_DESK_CH=${DT_DESK_CH})
endif()
target_compile_features(DeskTwinLink PRIVATE cxx_std_17)
target_compile_definitions(DeskTwinLink PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(DeskTwinLink
  PRIVATE juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# Optional self-test that also renders the plugin window to a PNG (not built for releases).
option(DT_SNAPSHOT "Build the plugin self-test" OFF)
if(DT_SNAPSHOT)
  juce_add_console_app(DeskTwinSnapshot)
  target_sources(DeskTwinSnapshot PRIVATE test/snapshot.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
  target_compile_features(DeskTwinSnapshot PRIVATE cxx_std_17)
  target_compile_definitions(DeskTwinSnapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1 JucePlugin_Name="DeskTwin")
  target_link_libraries(DeskTwinSnapshot PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
