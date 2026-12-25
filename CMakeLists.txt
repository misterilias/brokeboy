cmake_minimum_required(VERSION 3.22)
project(Brokeboy VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 9.0.7
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

# ---- the plugin -------------------------------------------------------------
juce_add_plugin(Brokeboy
  COMPANY_NAME "Brokeboy"
  PRODUCT_NAME "Brokeboy"
  PLUGIN_MANUFACTURER_CODE Brkb
  PLUGIN_CODE Brk1
  FORMATS VST3
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE
  VST3_CATEGORIES Fx)

file(GLOB_RECURSE BROKEBOY_SOURCES CONFIGURE_DEPENDS src/*.cpp src/*.h)
target_sources(Brokeboy PRIVATE ${BROKEBOY_SOURCES})
target_include_directories(Brokeboy PUBLIC src)
target_compile_definitions(Brokeboy PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0)
# PUBLIC so the test program sees the same JUCE headers and settings.
target_link_libraries(Brokeboy
  PUBLIC juce::juce_audio_utils juce::juce_dsp
         juce::juce_recommended_config_flags)
target_link_libraries(Brokeboy PRIVATE juce::juce_recommended_warning_flags)

# ---- tests --------------------------------------------------------------------
enable_testing()

# Sound-processing tests: plain C++, no JUCE.
file(GLOB DSP_SOURCES CONFIGURE_DEPENDS src/dsp/*.cpp)
add_executable(dsp_tests tests/dsp_tests.cpp ${DSP_SOURCES})
target_include_directories(dsp_tests PRIVATE src/dsp)
add_test(NAME dsp_tests COMMAND dsp_tests)

# Plugin tests: drive the real processor and editor.
add_executable(plugin_tests tests/plugin_tests.cpp)
target_compile_definitions(plugin_tests PRIVATE BROKEBOY_BUILD_DIR="${CMAKE_BINARY_DIR}")
target_link_libraries(plugin_tests PRIVATE Brokeboy)
add_test(NAME plugin_tests COMMAND plugin_tests)
