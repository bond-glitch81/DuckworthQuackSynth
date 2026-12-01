cmake_minimum_required(VERSION 3.22)
project(DuckworthQuackSynth VERSION 0.1.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(DUCK_OPENGL "Attach an OpenGL context to the editor" OFF)

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                     GIT_TAG 8.0.6 GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

set(DUCK_FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND DUCK_FORMATS AU)
endif()
# AAX needs the Avid SDK (not redistributable): set env AAX_SDK_PATH to enable
if(DEFINED ENV{AAX_SDK_PATH})
  juce_set_aax_sdk_path($ENV{AAX_SDK_PATH})
  list(APPEND DUCK_FORMATS AAX)
endif()

juce_add_binary_data(DuckAssets SOURCES Assets/header.png Assets/mascot.png)

juce_add_plugin(DuckworthQuackSynth
  COMPANY_NAME "Duckworth Audio"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  PLUGIN_MANUFACTURER_CODE Dkwt
  PLUGIN_CODE Dkqs
  FORMATS ${DUCK_FORMATS}
  PRODUCT_NAME "Duckworth Quack Synth"
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(DuckworthQuackSynth PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(DuckworthQuackSynth PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
  DUCK_OPENGL=$<BOOL:${DUCK_OPENGL}>)
set(DUCK_LIBS DuckAssets juce::juce_audio_utils juce::juce_audio_formats juce::juce_dsp)
if(DUCK_OPENGL)
  list(APPEND DUCK_LIBS juce::juce_opengl)
endif()
target_link_libraries(DuckworthQuackSynth
  PRIVATE ${DUCK_LIBS}
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
