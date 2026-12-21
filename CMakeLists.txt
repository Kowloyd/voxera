cmake_minimum_required(VERSION 3.22)

# Universal macOS binary (Apple Silicon + Intel) unless the caller overrides it
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures")
endif()
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")

project(VOXERA VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    add_compile_options(/MP /utf-8)
endif()

option(VOXERA_BUILD_PLUGIN "Build the JUCE plug-in (VST3/AU/Standalone)" ON)
option(VOXERA_BUILD_TESTS  "Build the DSP core test-suite" ON)
option(VOXERA_COPY_AFTER_BUILD "Copy plug-ins into the user's plug-in folders after building" OFF)
set(VOXERA_JUCE_PATH "" CACHE PATH "Path to a local JUCE checkout (leave empty to download JUCE 8.0.4)")

# ------------------------------------------------------------------ DSP core (no JUCE dependency)
add_library(voxera_core STATIC
    Source/Core/Params.cpp
    Source/Synth/Synth.cpp
    Source/Effects/FXChain.cpp
    Source/Engines/VocalSampleEngine/VocalRenderer.cpp
    Source/Presets/PresetFormat.cpp
    Source/Presets/FactoryPresets.cpp)
target_include_directories(voxera_core PUBLIC Source)
if(NOT MSVC)
    target_compile_options(voxera_core PRIVATE -Wall -Wextra)
endif()

# ------------------------------------------------------------------ tests
if(VOXERA_BUILD_TESTS)
    enable_testing()
    add_executable(VoxeraCoreTests Tests/CoreTests.cpp)
    target_link_libraries(VoxeraCoreTests PRIVATE voxera_core)
    add_test(NAME VoxeraCoreTests COMMAND VoxeraCoreTests)
    set_tests_properties(VoxeraCoreTests PROPERTIES TIMEOUT 1200)

    add_executable(VoxeraComputeTrims Tests/tools/ComputeTrims.cpp)
    target_link_libraries(VoxeraComputeTrims PRIVATE voxera_core)
    find_package(Threads)
    if(Threads_FOUND)
        target_link_libraries(VoxeraComputeTrims PRIVATE Threads::Threads)
    endif()

    add_executable(VoxeraExportFactory Tests/tools/ExportFactoryContent.cpp)
    target_link_libraries(VoxeraExportFactory PRIVATE voxera_core)
    if(APPLE)
        # std::filesystem needs macOS 10.15; only this developer tool, the plug-in itself stays at 10.13
        set_target_properties(VoxeraExportFactory PROPERTIES XCODE_ATTRIBUTE_MACOSX_DEPLOYMENT_TARGET "10.15")
        target_compile_options(VoxeraExportFactory PRIVATE -mmacosx-version-min=10.15)
        target_link_options(VoxeraExportFactory PRIVATE -mmacosx-version-min=10.15)
    endif()
endif()

# ------------------------------------------------------------------ plug-in
if(VOXERA_BUILD_PLUGIN)
    if(VOXERA_JUCE_PATH)
        add_subdirectory(${VOXERA_JUCE_PATH} ${CMAKE_BINARY_DIR}/JUCE)
    else()
        include(FetchContent)
        FetchContent_Declare(JUCE
            GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
            GIT_TAG 8.0.4
            GIT_SHALLOW ON)
        FetchContent_MakeAvailable(JUCE)
    endif()

    set(VOXERA_FORMATS VST3 Standalone)
    if(APPLE)
        list(APPEND VOXERA_FORMATS AU)
    endif()

    juce_add_plugin(VOXERA
        PRODUCT_NAME "VOXERA"
        COMPANY_NAME "VOXERA Audio"
        COMPANY_WEBSITE "https://github.com/"
        BUNDLE_ID "com.voxera.hybridvocalsynth"
        PLUGIN_MANUFACTURER_CODE Voxr
        PLUGIN_CODE Vxr1
        FORMATS ${VOXERA_FORMATS}
        IS_SYNTH TRUE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD ${VOXERA_COPY_AFTER_BUILD}
        VST3_CATEGORIES Instrument Synth
        AU_MAIN_TYPE kAudioUnitType_MusicDevice
        MICROPHONE_PERMISSION_ENABLED FALSE
        HARDENED_RUNTIME_ENABLED TRUE)

    juce_generate_juce_header(VOXERA)

    juce_add_binary_data(VoxeraBinaryData SOURCES
        Resources/Fonts/Inter-Regular.otf
        Resources/Fonts/Inter-SemiBold.otf
        Resources/Fonts/InterDisplay-Black.otf)

    target_sources(VOXERA PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/SampleManager/SampleManager.cpp
        Source/Presets/PresetManager.cpp
        Source/GUI/LookAndFeel.cpp
        Source/GUI/Controls.cpp
        Source/GUI/Visuals.cpp
        Source/GUI/Panels.cpp)

    target_compile_definitions(VOXERA PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_REPORT_APP_USAGE=0
        JUCE_STRICT_REFCOUNTEDPOINTER=1)

    target_link_libraries(VOXERA
        PRIVATE
            voxera_core
            VoxeraBinaryData
            juce::juce_audio_utils
            juce::juce_audio_processors
            juce::juce_audio_formats
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)
endif()

# ------------------------------------------------------------------ optional: headless GUI snapshot tool
option(VOXERA_BUILD_SNAPSHOT "Build the GUI snapshot tool (renders editor pages to PNG)" OFF)
if(VOXERA_BUILD_PLUGIN AND VOXERA_BUILD_SNAPSHOT)
    juce_add_console_app(VoxeraGuiSnapshot PRODUCT_NAME "VoxeraGuiSnapshot")
    juce_generate_juce_header(VoxeraGuiSnapshot)
    target_include_directories(VoxeraGuiSnapshot PRIVATE Source)
    target_sources(VoxeraGuiSnapshot PRIVATE Tests/tools/GuiSnapshot.cpp
        Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/SampleManager/SampleManager.cpp
        Source/Presets/PresetManager.cpp Source/GUI/LookAndFeel.cpp Source/GUI/Controls.cpp
        Source/GUI/Visuals.cpp Source/GUI/Panels.cpp)
    target_compile_definitions(VoxeraGuiSnapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JucePlugin_VersionString="1.0.0" JUCE_STANDALONE_APPLICATION=1 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(VoxeraGuiSnapshot PRIVATE voxera_core VoxeraBinaryData juce::juce_audio_utils
        juce::juce_audio_processors juce::juce_audio_formats juce::juce_recommended_config_flags)
endif()
