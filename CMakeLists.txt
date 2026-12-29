cmake_minimum_required(VERSION 3.22)
project(monotoneX1 VERSION 1.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(
    juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
)

set(JUCE_BUILD_HELPER_TOOLS OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(juce)

set(MONOTONE_BINARY_SOURCES "")
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Assets/background_main.png")
    list(APPEND MONOTONE_BINARY_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/Assets/background_main.png")
endif()
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Assets/RobotoCondensed-Regular.ttf")
    list(APPEND MONOTONE_BINARY_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/Assets/RobotoCondensed-Regular.ttf")
endif()
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Assets/FactoryPresets")
    file(GLOB_RECURSE FACTORY_PRESET_FILES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/Assets/FactoryPresets/*.xml"
    )
    list(APPEND MONOTONE_BINARY_SOURCES ${FACTORY_PRESET_FILES})
endif()

if(MONOTONE_BINARY_SOURCES)
    juce_add_binary_data(monotoneAssets
        SOURCES ${MONOTONE_BINARY_SOURCES}
    )
    set_target_properties(monotoneAssets PROPERTIES POSITION_INDEPENDENT_CODE ON)
endif()

if(APPLE)
    set(MONOTONE_FORMATS VST3 AU Standalone)
    if(NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET OR CMAKE_OSX_DEPLOYMENT_TARGET STREQUAL "")
        set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Minimum macOS deployment target")
    endif()
    if(NOT DEFINED CMAKE_OSX_ARCHITECTURES OR CMAKE_OSX_ARCHITECTURES STREQUAL "")
        set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "Build architectures")
    endif()
else()
    set(MONOTONE_FORMATS VST3 Standalone)
endif()

set(MONOTONE_ICON_ARGS "")
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Assets/icon.png")
    set(MONOTONE_ICON_ARGS
        ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Assets/icon.png"
        ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Assets/icon.png"
    )
endif()

option(MONOTONE_X1_ENABLE_KEYBOARD "Enable read-only MIDI note monitor keyboard" ON)

juce_add_plugin(monotoneX1
    COMPANY_NAME "NetAndif"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    IS_MIDI_EFFECT FALSE
    SUPPORTS_MIDI_SINGLE_TO_MULTI_CHANNEL_ROUTING FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Neom
    PLUGIN_CODE Mnx1
    FORMATS ${MONOTONE_FORMATS}
    PRODUCT_NAME "monotoneX1"
    PLUGIN_NAME "monotone X1"
    ${MONOTONE_ICON_ARGS}
)

juce_generate_juce_header(monotoneX1)

target_sources(monotoneX1
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
		Source/PresetManager.h
        Source/Parameters/ParameterIDs.h
        Source/UI/MonotoneX1Layout.h
        Source/UI/SxFaderLookAndFeel.h
        Source/UI/SlideSwitch.h
        Source/UI/MetalToggleSwitch.h
        Source/DSP/MonotoneSynthEngine.h
        Source/DSP/PolyBlepOscillator.h
        Source/DSP/SxEnvelope.h
        Source/DSP/SxFilter.h
        Source/DSP/VibratoLfo.h
)

target_include_directories(monotoneX1
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Source"
)

if(UNIX AND NOT APPLE)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(FREETYPE REQUIRED freetype2)
    target_include_directories(monotoneX1 PRIVATE ${FREETYPE_INCLUDE_DIRS})
endif()

if(TARGET monotoneAssets)
    target_link_libraries(monotoneX1 PRIVATE monotoneAssets)
endif()

target_link_libraries(monotoneX1
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

target_compile_definitions(monotoneX1
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
)
target_compile_definitions(monotoneX1 PRIVATE
    MONOTONE_X1_ENABLE_KEYBOARD=$<BOOL:${MONOTONE_X1_ENABLE_KEYBOARD}>
)

target_compile_definitions(monotoneX1 PRIVATE
    MONOTONE_VERSION_STRING="${PROJECT_VERSION}"
)

if(MONOTONE_X1_ENABLE_KEYBOARD)
    target_sources(monotoneX1 PRIVATE
        Source/UI/KeyboardMonitor.h
        Source/UI/KeyboardMonitor.cpp
    )
endif()