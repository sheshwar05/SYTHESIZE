cmake_minimum_required(VERSION 3.22)

project(SYTHESIZE VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Fetch JUCE from a pinned release tag for reproducible builds (shallow clone).
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.12
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(SYTHESIZE
    COMPANY_NAME                "Sheshwar"
    BUNDLE_ID                   "com.sheshwar.sythesize"
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    PLUGIN_MANUFACTURER_CODE    Shsh
    PLUGIN_CODE                 Syth
    FORMATS                     VST3
    PRODUCT_NAME                "SYTHESIZE"
)

target_sources(SYTHESIZE
    PRIVATE
        Source/Parameters.h
        Source/Parameters.cpp
        Source/PromptInterpreter.h
        Source/PromptInterpreter.cpp
        Source/DSP/SynthParams.h
        Source/DSP/SynthVoice.h
        Source/DSP/SynthVoice.cpp
        Source/DSP/SynthEngine.h
        Source/DSP/SynthEngine.cpp
        Source/UI/HardwareLookAndFeel.h
        Source/UI/HardwareLookAndFeel.cpp
        Source/PluginProcessor.h
        Source/PluginProcessor.cpp
        Source/PluginEditor.h
        Source/PluginEditor.cpp
)

target_include_directories(SYTHESIZE
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Source"
)

if(MSVC)
    target_compile_options(SYTHESIZE PRIVATE /utf-8)
endif()

target_compile_definitions(SYTHESIZE
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(SYTHESIZE
    PRIVATE
        juce::juce_audio_processors
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

# Headless DSP test suite (no GUI / VST3 wrapper overhead).
enable_testing()

juce_add_console_app(SYTHESIZE_DspTests
    PRODUCT_NAME "SYTHESIZE_DspTests"
)

target_sources(SYTHESIZE_DspTests
    PRIVATE
        Tests/DspTests.cpp
        Source/DSP/SynthParams.h
        Source/DSP/SynthVoice.h
        Source/DSP/SynthVoice.cpp
        Source/DSP/SynthEngine.h
        Source/DSP/SynthEngine.cpp
)

target_include_directories(SYTHESIZE_DspTests
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Source"
)

if(MSVC)
    target_compile_options(SYTHESIZE_DspTests PRIVATE /utf-8)
endif()

target_compile_definitions(SYTHESIZE_DspTests
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
)

target_link_libraries(SYTHESIZE_DspTests
    PRIVATE
        juce::juce_audio_basics
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

add_test(NAME DspTests COMMAND SYTHESIZE_DspTests)
