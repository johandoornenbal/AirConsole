cmake_minimum_required(VERSION 3.22)
if(CMAKE_HOST_APPLE)
  set(CMAKE_OSX_ARCHITECTURES arm64 CACHE STRING "Supported Mac architecture")
  if(NOT CMAKE_OSX_ARCHITECTURES STREQUAL "arm64")
    message(FATAL_ERROR "AirConsole supports native Apple Silicon arm64 builds")
  endif()
  set(CMAKE_OSX_DEPLOYMENT_TARGET 11.0 CACHE STRING "Minimum macOS version")
endif()
project(AirConsole VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(CTest)
add_library(console_engine Source/PurestConsole4Engine.cpp)
set_target_properties(console_engine PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(console_engine PUBLIC Source)
if(MSVC)
  target_compile_definitions(console_engine PUBLIC _USE_MATH_DEFINES)
endif()
if(BUILD_TESTING)
  add_executable(reference_PurestConsole4 tests/ReferencePurestConsole4.cpp)
  target_include_directories(reference_PurestConsole4 PRIVATE tests/shim)
  target_link_libraries(reference_PurestConsole4 PRIVATE console_engine)
  add_test(NAME upstream_PurestConsole4 COMMAND reference_PurestConsole4)
endif()
option(AIRCONSOLE_DSP_ONLY "Build the engine and upstream comparison test without JUCE" OFF)
if(AIRCONSOLE_DSP_ONLY)
  return()
endif()
include(FetchContent)
set(JUCE_PATH "" CACHE PATH "Optional existing JUCE 8.0.12 checkout")
if(JUCE_PATH)
  add_subdirectory("${JUCE_PATH}" "${CMAKE_BINARY_DIR}/JUCE")
else()
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 29396c22c93392d6738e021b83196283d6e4d850)
  FetchContent_MakeAvailable(JUCE)
endif()
juce_add_plugin(AirConsole
  COMPANY_NAME "Doornenbal Audio" BUNDLE_ID "nl.doornenbal.airconsole"
  PLUGIN_MANUFACTURER_CODE Jdau PLUGIN_CODE Acn4 PRODUCT_NAME "AirConsole"
  FORMATS VST3 IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE VST3_CATEGORIES Fx)
juce_generate_juce_header(AirConsole)
target_sources(AirConsole PRIVATE Source/Plugin.cpp Source/Editor.cpp third_party/airwindows-meter/MeterView.cpp)
target_compile_definitions(AirConsole PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(AirConsole PRIVATE console_engine juce::juce_audio_processors juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags)
set(console_resources "${CMAKE_BINARY_DIR}/AirConsole_artefacts/$<CONFIG>/VST3/AirConsole.vst3/Contents/Resources")
add_custom_command(TARGET AirConsole_VST3 POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E make_directory "${console_resources}"
  COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE" "${CMAKE_CURRENT_SOURCE_DIR}/THIRD_PARTY.md" "${console_resources}"
  COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/third_party/airwindows/LICENSE" "${console_resources}/PurestConsole4-LICENSE"
  COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/third_party/airwindows-meter/LICENSE" "${console_resources}/Airwindows-Meter-LICENSE"
  VERBATIM)

if(BUILD_TESTING)
  add_executable(plugin_checks tests/PluginChecks.cpp)
  target_include_directories(plugin_checks PRIVATE Source "${JUCE_MODULES_DIR}"
    "${CMAKE_CURRENT_BINARY_DIR}/AirConsole_artefacts/JuceLibraryCode")
  target_compile_definitions(plugin_checks PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
  target_link_libraries(plugin_checks PRIVATE AirConsole console_engine)
  add_test(NAME modes_state_and_displays COMMAND plugin_checks)
endif()
