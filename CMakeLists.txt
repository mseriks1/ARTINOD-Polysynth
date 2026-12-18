cmake_minimum_required(VERSION 3.22)
project(ARTINOD_Polysynth VERSION 0.8.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(POLY_BUILD_PLUGIN "Build the JUCE plugin (needs JUCE)" ON)
option(POLY_BUILD_TESTS "Build the DSP unit tests (no JUCE needed)" ON)

# Framework-independent DSP core: header-only, testable on any platform.
add_library(polysynth_dsp INTERFACE)
target_include_directories(polysynth_dsp INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/dsp/include")

include(FetchContent)

if(POLY_BUILD_PLUGIN)
  # JUCE is fetched at configure time and never stored in the repository.
  # Pass -DJUCE_SOURCE_DIR=... to use a local checkout instead.
  if(DEFINED JUCE_SOURCE_DIR AND EXISTS "${JUCE_SOURCE_DIR}/CMakeLists.txt")
    add_subdirectory("${JUCE_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/juce" EXCLUDE_FROM_ALL)
  else()
    FetchContent_Declare(juce
      GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
      GIT_TAG 8.0.12
      GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
  endif()

  set(POLY_FORMATS VST3 Standalone)
  if(APPLE)
    list(APPEND POLY_FORMATS AU)
  endif()

  juce_add_plugin(ARTINOD_Polysynth
    COMPANY_NAME "ARTINOD"
    BUNDLE_ID "no.artinod.j8"
    PLUGIN_MANUFACTURER_CODE Artn
    PLUGIN_CODE Apl8
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    AU_SANDBOX_SAFE TRUE
    FORMATS ${POLY_FORMATS}
    PRODUCT_NAME "ARTINOD J8"
    COPY_PLUGIN_AFTER_BUILD FALSE)

  target_sources(ARTINOD_Polysynth PRIVATE
    plugin/src/Parameters.cpp
    plugin/src/PluginProcessor.cpp
    plugin/src/PluginEditor.cpp
    plugin/src/PanelControls.cpp
    plugin/src/Presets.cpp)

  target_compile_definitions(ARTINOD_Polysynth PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

  target_link_libraries(ARTINOD_Polysynth
    PRIVATE
      polysynth_dsp
      juce::juce_audio_utils
      juce::juce_dsp
    PUBLIC
      juce::juce_recommended_config_flags
      juce::juce_recommended_lto_flags
      juce::juce_recommended_warning_flags)

  # Developer tool: hosts the built VST3 and checks every factory program.
  option(POLY_BUILD_AUDIT "Build the preset audit host" OFF)
  if(POLY_BUILD_AUDIT)
    juce_add_console_app(polysynth_preset_audit PRODUCT_NAME "polysynth_preset_audit")
    target_sources(polysynth_preset_audit PRIVATE tools/PresetAudit.cpp)
    target_compile_definitions(polysynth_preset_audit PRIVATE
      JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(polysynth_preset_audit PRIVATE
      juce::juce_audio_processors juce::juce_audio_formats
      juce::juce_recommended_config_flags)
  endif()
endif()

if(POLY_BUILD_TESTS)
  add_executable(polysynth_render_demo tools/RenderDemo.cpp)
  target_link_libraries(polysynth_render_demo PRIVATE polysynth_dsp)

  FetchContent_Declare(Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.16.1
    GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(Catch2)

  add_executable(polysynth_tests
    tests/VcoTests.cpp
    tests/FilterTests.cpp
    tests/EnvelopeTests.cpp
    tests/LayerTests.cpp
    tests/ArpTests.cpp
    tests/SynthTests.cpp
    tests/AnalogTests.cpp
    tests/CircuitTests.cpp
    tests/CalibrationTests.cpp)
  target_compile_definitions(polysynth_tests PRIVATE POLY_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/data")
  target_link_libraries(polysynth_tests PRIVATE polysynth_dsp Catch2::Catch2WithMain)
  if(NOT MSVC)
    target_compile_options(polysynth_tests PRIVATE -Wall -Wextra -Werror)
  endif()

  include(CTest)
  include("${catch2_SOURCE_DIR}/extras/Catch.cmake")
  catch_discover_tests(polysynth_tests)
endif()

# ---------------------------------------------------------------------------------------------
# New circuit-level engine (rebuild from Dec 2026). Header-only, tested against SPICE.
add_library(j8_engine INTERFACE)
target_include_directories(j8_engine INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/engine/include")
target_compile_features(j8_engine INTERFACE cxx_std_20)
if(TARGET Catch2::Catch2WithMain)
  add_executable(j8_engine_tests engine/tests/VcoCoreTests.cpp)
  target_link_libraries(j8_engine_tests PRIVATE j8_engine Catch2::Catch2WithMain)
endif()
