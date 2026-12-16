cmake_minimum_required(VERSION 3.22)

# Runtime estatico: el usuario no necesita instalar nada extra de Microsoft
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(AstralPlugins VERSION 1.0.0)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

set(ASTRAL_COMMON
    Source/Common/Galaxy.h
    Source/Common/Dsp.h
    Source/Common/ClipTool.h
    Source/Common/DemoVoice.h)

set(ASTRAL_PLUGIN_SOURCES
    Source/BackVerb/BackVerb.cpp
    Source/StutterVox/StutterVox.cpp
    Source/ChoirDrop/ChoirDrop.cpp
    Source/VoMix/VoMix.cpp
    Source/Tolo/Tolo.cpp
    Source/Eclipse/Eclipse.cpp)

function(add_astral_plugin target product code isSynth)
    if(isSynth)
        set(cats Instrument Synth)
    else()
        set(cats Fx)
    endif()

    juce_add_plugin(${target}
        COMPANY_NAME "Astral Audio"
        PLUGIN_MANUFACTURER_CODE Astr
        PLUGIN_CODE ${code}
        FORMATS VST3
        PRODUCT_NAME "${product}"
        IS_SYNTH ${isSynth}
        NEEDS_MIDI_INPUT ${isSynth}
        NEEDS_MIDI_OUTPUT FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE
        VST3_CATEGORIES ${cats})

    target_sources(${target} PRIVATE ${ARGN} ${ASTRAL_COMMON})
    target_compile_definitions(${target} PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_USE_MP3AUDIOFORMAT=1
        JUCE_VST3_CAN_REPLACE_VST2=0)
    target_compile_options(${target} PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)
    target_link_libraries(${target}
        PRIVATE juce::juce_audio_utils
                juce::juce_dsp
        PUBLIC juce::juce_recommended_config_flags
               juce::juce_recommended_lto_flags
               juce::juce_recommended_warning_flags)
endfunction()

add_astral_plugin(BackVerb   "BACKVERB"   Bkvb FALSE Source/BackVerb/BackVerb.cpp   Source/BackVerb/BackVerb.h)
add_astral_plugin(StutterVox "STUTTERVOX" Stvx FALSE Source/StutterVox/StutterVox.cpp Source/StutterVox/StutterVox.h)
add_astral_plugin(ChoirDrop  "CHOIRDROP"  Chdp FALSE Source/ChoirDrop/ChoirDrop.cpp Source/ChoirDrop/ChoirDrop.h)
add_astral_plugin(VoMix      "VO-MIX"     Vmix FALSE Source/VoMix/VoMix.cpp Source/VoMix/VoMix.h Source/VoMix/Assistant.h Source/VoMix/Analyzer.h)
add_astral_plugin(Tolo       "TOLO"       Tolo TRUE  Source/Tolo/Tolo.cpp Source/Tolo/Tolo.h)
add_astral_plugin(Eclipse    "ECLIPSE"    Ecls FALSE Source/Eclipse/Eclipse.cpp Source/Eclipse/Eclipse.h)

# Programas auxiliares (no son plugins): generan las imagenes del instalador y ejecutan las pruebas automaticas
function(add_astral_tool target mainSource)
    juce_add_console_app(${target} PRODUCT_NAME "${target}")
    target_sources(${target} PRIVATE ${mainSource} ${ASTRAL_PLUGIN_SOURCES} ${ASTRAL_COMMON})
    target_compile_definitions(${target} PRIVATE
        ASTRAL_PREVIEW_BUILD=1
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_USE_MP3AUDIOFORMAT=1)
    target_compile_options(${target} PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)
    target_link_libraries(${target}
        PRIVATE juce::juce_audio_utils
                juce::juce_dsp
        PUBLIC juce::juce_recommended_config_flags
               juce::juce_recommended_warning_flags)
endfunction()

add_astral_tool(PreviewRenderer Source/Preview/Preview.cpp)
add_astral_tool(SelfTest Tests/SelfTest.cpp)
