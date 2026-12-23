# HYDRATE — the plugin (VST3) and the standalone app, with JUCE 8.
#   cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release
# JUCE comes from GitHub (or -DHYDRATE_JUCE_DIR=/path/to/JUCE).
cmake_minimum_required(VERSION 3.22)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    endif()
endif()
# Windows: build the MSVC runtime into the plugin (no MSVCP140.dll needed). Must be set before project(),
# and MSVC is not known yet there, so check WIN32. Otherwise hosts with an older runtime DLL fail to scan it.
if(WIN32)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

project(HYDRATE VERSION 3.5 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(HYDRATE_JUCE_DIR "" CACHE PATH "a JUCE checkout (empty: from GitHub)")
if(HYDRATE_JUCE_DIR)
    add_subdirectory(${HYDRATE_JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.15
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()

set(HYDRATE_DSP dsp/Engine.cpp dsp/Params.cpp dsp/Presets.cpp dsp/Waves.cpp dsp/Fx.cpp dsp/Phrases.cpp)

option(HYDRATE_PLUGIN "build the plugin" ON)
if(HYDRATE_PLUGIN)
    set(HYDRATE_FORMATS VST3 Standalone)
    if(APPLE)
        list(APPEND HYDRATE_FORMATS AU)
    endif()
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        list(APPEND HYDRATE_FORMATS LV2)
    endif()
    juce_add_plugin(Hydrate
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/res/icon.png"    # the app icon (tools/icon/make_icon.py in swtd-common)
        PRODUCT_NAME "DURST"
        COMPANY_NAME "swtdr34mz"
        BUNDLE_ID "com.swtdr34mz.hydrate"
        LV2URI "https://github.com/swtdr34mz-afk/HYDRATE"
        PLUGIN_MANUFACTURER_CODE Swtd
        PLUGIN_CODE Hydr
        FORMATS ${HYDRATE_FORMATS}
        IS_SYNTH TRUE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE
        VST3_CATEGORIES Instrument Synth
        AU_MAIN_TYPE kAudioUnitType_MusicDevice
        MICROPHONE_PERMISSION_ENABLED FALSE
    # the standalone's Audio/MIDI settings have a "Bluetooth MIDI" button; without this text macOS kills the app
    BLUETOOTH_PERMISSION_ENABLED TRUE
    BLUETOOTH_PERMISSION_TEXT "DURST uses Bluetooth to connect Bluetooth MIDI keyboards and controllers.")
    target_sources(Hydrate PRIVATE swtd-remote/SwtdRemote.cpp src/PluginProcessor.cpp src/PluginEditor.cpp src/ClassicPanel.cpp src/ui/Look.cpp src/ui/Lcd.cpp ${HYDRATE_DSP})
    target_include_directories(Hydrate PRIVATE dsp src swtd-remote)
    target_compile_definitions(Hydrate PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)
    target_link_libraries(Hydrate PRIVATE
        HydrateData
        juce::juce_audio_utils
        PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# CLAP (Bitwig, Reaper, FL Studio, Studio One ...) from the free-audio JUCE extension: the same plugin, one more format
include(FetchContent)
FetchContent_Declare(clap_juce_extensions
    GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
    GIT_TAG 1a1f724153f7fe9960804b045d8d708f3eb29ac3)   # (main, 9.12.2026: the tags are older than JUCE 8)
FetchContent_MakeAvailable(clap_juce_extensions)
clap_juce_extensions_plugin(TARGET Hydrate
    CLAP_ID "com.swtdr34mz.durst"
    CLAP_FEATURES instrument synthesizer stereo)

endif()

# ORIGINAL's chassis, knobs and buttons (tools/parts/render_original.py)
file(GLOB ORIGINAL_PARTS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/res/original/*.png ${CMAKE_CURRENT_SOURCE_DIR}/res/original/*.jpg)
juce_add_binary_data(HydrateData SOURCES
    ${ORIGINAL_PARTS}
    fonts/FiraSans-SemiBold.ttf
    fonts/FiraSans-Bold.ttf
    fonts/FiraSans-ExtraBold.ttf
    fonts/AnonymousPro-Bold.ttf
    res/swtdr34mz-tag.png)

# a picture of the editor, without a window (tools/snapshot.cpp): -DHYDRATE_SNAPSHOT=ON
option(HYDRATE_SNAPSHOT "build HydrateShot, the editor's picture" OFF)
if(HYDRATE_SNAPSHOT)
    juce_add_console_app(HydrateShot PRODUCT_NAME "HydrateShot")
    target_sources(HydrateShot PRIVATE tools/snapshot.cpp swtd-remote/SwtdRemote.cpp src/PluginProcessor.cpp src/PluginEditor.cpp src/ClassicPanel.cpp src/ui/Look.cpp src/ui/Lcd.cpp ${HYDRATE_DSP})
    target_include_directories(HydrateShot PRIVATE dsp src swtd-remote)
    target_compile_definitions(HydrateShot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1
        JucePlugin_Build_Standalone=0 JUCE_ALSA=0 JUCE_JACK=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XSHM=0
        JUCE_USE_XRENDER=0 JUCE_USE_XCURSOR=0)
    target_link_libraries(HydrateShot PRIVATE HydrateData juce::juce_audio_utils juce::juce_recommended_config_flags)
    # the MPC skin's renderer (mpc/skin/render_skin.cpp): each MPC page with the VST3's art, every control at every value
    juce_add_console_app(HydrateSkin PRODUCT_NAME "HydrateSkin")
    target_sources(HydrateSkin PRIVATE mpc/skin/render_skin.cpp swtd-remote/SwtdRemote.cpp src/PluginProcessor.cpp src/PluginEditor.cpp src/ClassicPanel.cpp src/ui/Look.cpp src/ui/Lcd.cpp ${HYDRATE_DSP})
    target_include_directories(HydrateSkin PRIVATE dsp src swtd-remote)
    target_compile_definitions(HydrateSkin PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1
        JucePlugin_Build_Standalone=0 JUCE_ALSA=0 JUCE_JACK=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XSHM=0
        JUCE_USE_XRENDER=0 JUCE_USE_XCURSOR=0)
    target_link_libraries(HydrateSkin PRIVATE HydrateData juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
