# Spin Cycle: AU, VST3, CLAP and Standalone. See BUILDING.md.
cmake_minimum_required(VERSION 3.22)
# Before project(), which otherwise fills these in with this machine's own and quietly drops the other half.
if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "")
endif()
# The one place the version lives. PATCH for fixes, MINOR for features, 1.0.0 only when released.
project(SpinCycle VERSION 0.1.0 LANGUAGES C CXX)   # C as well: juce_graphics has a C library in it
set(SC_VERSION_LABEL "0.1.0")   # what people see

# Off in tools/package-macos.sh, so a release build never leaves copies that hide the installed plugin.
option(SC_COPY_PLUGIN_AFTER_BUILD "Copy the plugins to ~/Library/Audio/Plug-Ins after building" ON)

if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    message(FATAL_ERROR "JUCE 8 not found: link or clone it to ./JUCE")
endif()
add_subdirectory(JUCE EXCLUDE_FROM_ALL)

set(SC_FORMATS VST3 Standalone)
if(APPLE)
    list(PREPEND SC_FORMATS AU)
endif()

juce_add_plugin(SpinCycle
    COMPANY_NAME                "AMFAS"
    COMPANY_WEBSITE             "https://allmyfriendsaresynths.com"
    PRODUCT_NAME                "Spin Cycle"
    DESCRIPTION                 "Sound goes in. Sound goes round. Sound comes out clean."
    BUNDLE_ID                   "com.amfas.spincycle"
    PLUGIN_MANUFACTURER_CODE    Amfs
    PLUGIN_CODE                 SpCy
    FORMATS                     ${SC_FORMATS}
    IS_SYNTH                    FALSE
    IS_MIDI_EFFECT              FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    AU_MAIN_TYPE                kAudioUnitType_Effect
    VST3_CATEGORIES             Fx Modulation
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT  "Spin Cycle puts what it hears in the wash."
    COPY_PLUGIN_AFTER_BUILD     ${SC_COPY_PLUGIN_AFTER_BUILD})

target_sources(SpinCycle PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/LaundryScene.cpp)
target_include_directories(SpinCycle PRIVATE Source)
juce_generate_juce_header(SpinCycle)
target_compile_features(SpinCycle PUBLIC cxx_std_17)
target_compile_definitions(SpinCycle PUBLIC JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 SC_VERSION_LABEL="${SC_VERSION_LABEL}")
target_link_libraries(SpinCycle
    PRIVATE juce::juce_audio_utils
    PUBLIC  juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

# CLAP, pinned to a commit.
include(FetchContent)
FetchContent_Declare(clap-juce-extensions
    GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
    GIT_TAG        16e9d4ca7b1e86c76e04584b2c08e85a764bcda8)
FetchContent_MakeAvailable(clap-juce-extensions)
clap_juce_extensions_plugin(TARGET SpinCycle CLAP_ID "com.amfas.spincycle" CLAP_FEATURES audio-effect granular glitch stereo)

# JUCE signs the AU and VST3 for local use; the CLAP wrapper signs nothing.
if(APPLE)
    add_custom_command(TARGET SpinCycle_CLAP POST_BUILD
        COMMAND /usr/bin/codesign --force --sign - "$<TARGET_BUNDLE_DIR:SpinCycle_CLAP>" VERBATIM)
    if(SC_COPY_PLUGIN_AFTER_BUILD)
        add_custom_command(TARGET SpinCycle_CLAP POST_BUILD
            COMMAND /usr/bin/codesign --force --sign - "$ENV{HOME}/Library/Audio/Plug-Ins/CLAP/Spin Cycle.clap" VERBATIM)
    endif()
endif()

# ---------- on demand: cmake --build build --target EngineTests ProcessorTests Snapshot Render Art ----------
add_executable(EngineTests EXCLUDE_FROM_ALL Tests/EngineTests.cpp)
target_include_directories(EngineTests PRIVATE Source)
target_compile_features(EngineTests PRIVATE cxx_std_17)
foreach(tool IN ITEMS ProcessorTests:Tests/ProcessorTests.cpp Snapshot:tools/ui-snapshot/Snapshot.cpp Render:tools/render/Render.cpp Art:tools/manual/Art.cpp)
    string(REPLACE ":" ";" pair ${tool})
    list(GET pair 0 name)
    list(GET pair 1 file)
    add_executable(${name} EXCLUDE_FROM_ALL ${file})
    # links the very code the plugins link, so it must see it the same way
    target_include_directories(${name} PRIVATE Source $<TARGET_PROPERTY:SpinCycle,INCLUDE_DIRECTORIES>)
    target_compile_definitions(${name} PRIVATE $<TARGET_PROPERTY:SpinCycle,COMPILE_DEFINITIONS>)
    target_link_libraries(${name} PRIVATE SpinCycle)
endforeach()

# Loads the finished VST3 the way a DAW does, rather than linking its code.
juce_add_console_app(HostTests)
set_target_properties(HostTests PROPERTIES EXCLUDE_FROM_ALL TRUE)
juce_generate_juce_header(HostTests)
target_sources(HostTests PRIVATE Tests/HostTests.cpp)
target_compile_features(HostTests PRIVATE cxx_std_17)
target_compile_definitions(HostTests PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(HostTests PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
