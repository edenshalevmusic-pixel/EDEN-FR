cmake_minimum_required(VERSION 3.22)
project(EdenFR VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Static link ALL MinGW runtime libs so no external DLLs needed
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -static-libgcc -static-libstdc++")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -static-libgcc")
set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -static -lpthread")
set(CMAKE_MODULE_LINKER_FLAGS "${CMAKE_MODULE_LINKER_FLAGS} -static -lpthread")

# Use JUCE 7 which supports MinGW
add_subdirectory("C:/JUCE7" "${CMAKE_CURRENT_BINARY_DIR}/JUCE")

juce_add_plugin(EdenFR
    COMPANY_NAME "Eden Audio"
    PLUGIN_MANUFACTURER_CODE Eden
    PLUGIN_CODE Edfr
    FORMATS VST3
    PRODUCT_NAME "EDEN FR"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(EdenFR
    PRIVATE
        src/PluginProcessor.cpp
        src/PluginEditor.cpp
        src/PhotoWheelKnob.cpp
        src/GearboxPanel.cpp
        src/SpeedEffect.cpp
        src/BackfireEffect.cpp
        src/IntroAnimation.cpp)

juce_generate_juce_header(EdenFR)

target_compile_definitions(EdenFR
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(EdenFR
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
