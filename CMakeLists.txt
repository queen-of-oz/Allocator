cmake_minimum_required(VERSION 3.22)

project(MultibandFuzzSplitter VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET 11.0 CACHE STRING "Minimum macOS deployment target")
endif()

# JUCE is expected to be checked out at <home>/JUCE on every platform --
# %USERPROFILE% on Windows, $HOME on macOS/Linux.
if(WIN32)
    set(ALLOCATOR_HOME_DIR "$ENV{USERPROFILE}")
else()
    set(ALLOCATOR_HOME_DIR "$ENV{HOME}")
endif()

add_subdirectory("${ALLOCATOR_HOME_DIR}/JUCE" JUCE)

juce_add_binary_data(AllocatorAssets
    SOURCES
        Assets/logo.png
        Assets/gator_logo.png
)

# AU is Apple-only; Windows (and Linux) builds ship VST3 + Standalone only.
set(ALLOCATOR_PLUGIN_ARGS
    COMPANY_NAME "Ozma"
    PLUGIN_MANUFACTURER_CODE Hmst
    PLUGIN_CODE Mbfz
    PRODUCT_NAME "Allocator"
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Assets/icon.png"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD TRUE
    VST3_CATEGORIES Fx Distortion
)

# Still an audio effect (not a full instrument -- IS_SYNTH stays FALSE, it
# still has a real audio input for guitar/etc.), but now also accepts MIDI to
# drive the built-in practice clean-guitar synth (see DSP/CleanGuitarSynth.h),
# so the AU type is "Music Effect" rather than a plain "Effect" -- Apple's
# category for an effect unit that also accepts MIDI input.
if(APPLE)
    set(ALLOCATOR_FORMATS AU VST3 Standalone)
    list(APPEND ALLOCATOR_PLUGIN_ARGS AU_MAIN_TYPE kAudioUnitType_MusicEffect)
else()
    set(ALLOCATOR_FORMATS VST3 Standalone)
endif()

juce_add_plugin(MultibandFuzzSplitter
    ${ALLOCATOR_PLUGIN_ARGS}
    FORMATS ${ALLOCATOR_FORMATS}
)

target_sources(MultibandFuzzSplitter
    PRIVATE
        Source/PluginProcessor.cpp
        Source/Parameters/ParameterLayout.cpp
        Source/DSP/CrossoverTree.cpp
        Source/DSP/BandChain.cpp
        Source/DSP/LizardKingEffect.cpp
        Source/DSP/CleanGuitarSynth.cpp
        Source/DSP/SampledGuitarSynth.cpp
        Source/DSP/OrganSynth.cpp
        Source/DSP/AcousticGuitarSynth.cpp
        Source/DSP/Distortion/DistortionFactory.cpp
        Source/DSP/Distortion/TubeScreamerModel.cpp
        Source/DSP/Distortion/FuzzFaceModel.cpp
        Source/DSP/Distortion/BossFZ1Model.cpp
        Source/DSP/Distortion/BigMuffModel.cpp
        Source/DSP/Distortion/RatModel.cpp
        Source/DSP/Distortion/BossDS1Model.cpp
        Source/DSP/Distortion/NobelsODR1Model.cpp
        Source/DSP/FxLoop/StockEffects.cpp
        Source/DSP/FxLoop/PluginHostSlot.cpp
        Source/Presets/PresetManager.cpp
        Source/Presets/FactoryPresets.cpp
        Source/GUI/MacroControlsComponent.cpp
        Source/GUI/OscilloscopeComponent.cpp
        Source/GUI/OutputMeterComponent.cpp
        Source/GUI/InputMeterComponent.cpp
        Source/GUI/CrossoverEditorComponent.cpp
        Source/GUI/BandStripComponent.cpp
        Source/GUI/PresetBarComponent.cpp
        Source/GUI/VintagePedalLookAndFeel.cpp
        Source/GUI/FenderKnobLookAndFeel.cpp
        Source/GUI/LogoComponent.cpp
        Source/GUI/GatorLogoComponent.cpp
        Source/GUI/ToolbarComponent.cpp
        Source/GUI/BypassLedComponent.cpp
        Source/GUI/NoiseGateToggleComponent.cpp
        Source/GUI/FlatSwitchComponent.cpp
        Source/PluginEditor.cpp
)

set(ALLOCATOR_COMPILE_DEFINITIONS
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_PLUGINHOST_VST3=1
)

if(APPLE)
    list(APPEND ALLOCATOR_COMPILE_DEFINITIONS JUCE_PLUGINHOST_AU=1)
endif()

target_compile_definitions(MultibandFuzzSplitter
    PUBLIC
        ${ALLOCATOR_COMPILE_DEFINITIONS}
)

target_include_directories(MultibandFuzzSplitter
    PRIVATE
        libs/chowdsp_wdf/include
)

target_link_libraries(MultibandFuzzSplitter
    PRIVATE
        AllocatorAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# SampledGuitarSynth talks to AudioToolbox directly (Apple's built-in GM
# synth AudioUnit) -- Apple-only, matching that file's own JUCE_MAC guard.
if(APPLE)
    target_link_libraries(MultibandFuzzSplitter PRIVATE "-framework AudioToolbox")
endif()
