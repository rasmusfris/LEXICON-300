cmake_policy(SET CMP0091 NEW)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")
cmake_minimum_required(VERSION 3.22)
if(WIN32)
    add_compile_definitions(JUCE_ASIO=1)
    include_directories(C:/ASIOSDK/common C:/ASIOSDK/host C:/ASIOSDK/host/pc)
endif()
project(ContemPlate300 VERSION 9.9.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)
endif()
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.6 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(ContemPlate300 COMPANY_NAME "Wirelamps" IS_SYNTH FALSE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE IS_MIDI_EFFECT FALSE EDITOR_WANTS_KEYBOARD_FOCUS FALSE COPY_PLUGIN_AFTER_BUILD TRUE PLUGIN_MANUFACTURER_CODE Wlmp PLUGIN_CODE Lx3p FORMATS AU VST3 Standalone PRODUCT_NAME "Lexicon 300 Reverb")
target_sources(ContemPlate300 PRIVATE PluginProcessor.cpp PluginProcessor.h PluginEditor.cpp PluginEditor.h engines/RichPlateEngine.h engines/RandomHallEngine.h engines/AmbienceEngine.h)
target_compile_definitions(ContemPlate300 PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(ContemPlate300 PRIVATE juce::juce_audio_utils juce::juce_dsp PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)



foreach(t ContemPlate300 ContemPlate300_Standalone ContemPlate300_VST3)
  if(TARGET ${t})
  endif()
endforeach()


foreach(t ContemPlate300 ContemPlate300_Standalone ContemPlate300_VST3)
  if(TARGET ${t})
  endif()
endforeach()


foreach(t ContemPlate300 ContemPlate300_Standalone ContemPlate300_VST3)
  if(TARGET ${t})
    set_property(TARGET ${t} PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded")
  endif()
endforeach()


