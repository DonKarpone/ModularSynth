cmake_minimum_required(VERSION 3.22)

project(ModularSynth VERSION 1.0.0 LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# JUCE setup
# Note: Adjust this path to your JUCE installation
# Option 1: If JUCE is installed via CMake (JUCE 7.0+)
# find_package(JUCE CONFIG REQUIRED)

# Option 2: If JUCE modules are in a local directory
if(NOT DEFINED JUCE_DIR)
    # Default path - adjust to your JUCE installation
    # This assumes JUCE modules are at ../../modules relative to this file
    set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../modules" CACHE PATH "Path to JUCE modules")
endif()

# Include JUCE CMake module
# For JUCE 7.0+, this should be juce.cmake in the JUCE modules directory
# For older versions, you may need to use a different approach
list(APPEND CMAKE_MODULE_PATH "${JUCE_DIR}")
if(EXISTS "${JUCE_DIR}/juce.cmake")
    include(juce.cmake)
else()
    message(FATAL_ERROR "JUCE not found. Please set JUCE_DIR to the path containing juce.cmake or install JUCE via CMake.")
endif()

# Plugin configuration
juce_add_plugin(ModularSynth
    COMPANY_NAME "MyCompany"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE MyCo
    PLUGIN_CODE ModS
    FORMATS AU Standalone AUv3
    PRODUCT_ID "ModS"
    VERSION 1.0.0
)

# Source files
target_sources(ModularSynth
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/Oscillator.cpp
        Source/Oscillator.h
        Source/ADSREnvelope.cpp
        Source/ADSREnvelope.h
        Source/LowPassFilter.cpp
        Source/LowPassFilter.h
        Source/LFO.cpp
        Source/LFO.h
        Source/SynthVoice.cpp
        Source/SynthVoice.h
        Source/VoiceManager.cpp
        Source/VoiceManager.h
        Source/Arpeggiator.cpp
        Source/Arpeggiator.h
        Source/LevelMeter.cpp
        Source/LevelMeter.h
        Source/EnvelopeDisplay.cpp
        Source/EnvelopeDisplay.h
        Source/WaveformSelector.cpp
        Source/WaveformSelector.h
        Source/HardwareLookAndFeel.cpp
        Source/HardwareLookAndFeel.h
)

# Include directories
target_include_directories(ModularSynth
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${CMAKE_CURRENT_SOURCE_DIR}/JuceLibraryCode
)

# Compiler options for macOS
if(APPLE)
    target_compile_options(ModularSynth
        PRIVATE
            -Wall
            -Wextra
            -Wpedantic
    )
    
    # Enable optimizations for release builds
    set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")
endif()

# Link libraries
# Add any additional libraries here if needed
# target_link_libraries(ModularSynth PRIVATE ...)

# AUv3 specific settings (macOS only)
if(APPLE AND JucePlugin_Build_AUv3)
    set_target_properties(ModularSynth
        PROPERTIES
            XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "com.mycompany.ModularSynth"
            XCODE_ATTRIBUTE_CODE_SIGN_ENTITLEMENTS ""
    )
endif()

# Standalone app icon (macOS)
if(APPLE)
    if(TARGET ModularSynth_Standalone)
        set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/ModularSynth.icns
            PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")
        target_sources(ModularSynth_Standalone PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/ModularSynth.icns)
        set_target_properties(ModularSynth_Standalone
            PROPERTIES
                MACOSX_BUNDLE_ICON_FILE "ModularSynth.icns"
        )
    endif()
endif()
