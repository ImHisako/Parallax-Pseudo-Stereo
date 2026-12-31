cmake_minimum_required(VERSION 3.22)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

project(Parallax VERSION 1.4.0 LANGUAGES C CXX)

include(CTest)
include(FetchContent)
# JUCE 8.0.18-security
FetchContent_Declare(JUCE
    URL https://codeload.github.com/juce-framework/JUCE/tar.gz/e929d107f59a7d14d826236bbe66fcc4ee46fdc8
    URL_HASH SHA256=80de37d536220c7aefa9fc511d4a506dcf2bafc621ee7c0d7410ddd3ac7998db)
FetchContent_MakeAvailable(JUCE)

# La copia resta nella build, senza modificare le cartelle dei plugin dell'utente.
set(stage "${CMAKE_BINARY_DIR}/stage/$<CONFIG>")
file(GENERATE OUTPUT "${stage}/VERSION.txt" CONTENT "${PROJECT_VERSION}\n")
juce_add_plugin(Parallax
    COMPANY_NAME "ImHisako"
    BUNDLE_ID com.imhisako.parallax
    PLUGIN_MANUFACTURER_CODE Hsak
    PLUGIN_CODE Prlx
    PRODUCT_NAME "Parallax"
    FORMATS VST3 AU Standalone
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "Parallax usa il microfono per il monitoraggio in tempo reale."
    COPY_PLUGIN_AFTER_BUILD TRUE
    VST3_COPY_DIR "${stage}/VST3"
    AU_COPY_DIR "${stage}/AU")

juce_add_binary_data(ParallaxArtwork
    NAMESPACE ParallaxArtwork
    HEADER_NAME ParallaxArtwork.h
    SOURCES docs/brand/Parallax-icon.png)

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Presets/Factory.xml")
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/Presets/Factory.xml" PARALLAX_PRESETS)
configure_file(Presets/Factory.h.in ParallaxFactory.h @ONLY)
target_include_directories(Parallax PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_sources(Parallax PRIVATE
    Presets/Bank.cpp
    Presets/Bank.h
    GUI/EditSession.h
    GUI/Language.h
    GUI/LanguageSelector.h
    GUI/PresetBox.h
    GUI/DrawPad.h
    GUI/ScenePanel.h
    GUI/CalibrationPanel.h
    GUI/Theme.h
    Source/Parameters.cpp
    Source/Parameters.h
    DSP/ParameterSmoothing.h
    DSP/Analysis.h
    DSP/Fourier.h
    DSP/Simd.h
    DSP/Controls.h
    DSP/WidthAssistant.h
    DSP/ParametricStereo.h
    DSP/SpeakerBed.h
    Presets/SyncedScenes.h
    Source/Performance.cpp
    Source/Performance.h
    DSP/StereoWeights.h
    DSP/Correlation.h
    DSP/Motion.h
    DSP/SideHighPass.h
    DSP/Spatial.h
    DSP/VoiceScene.h
    DSP/VoiceBatch.h
    DSP/VoiceCalibration.h
    DSP/Rotation.h
    DSP/MultiVoice.h
    DSP/PseudoStereo.h
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/MeterFeed.h
    GUI/Meters.cpp
    GUI/Meters.h
    GUI/PluginEditor.cpp
    GUI/PluginEditor.h)
target_include_directories(Parallax PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(Parallax PUBLIC cxx_std_17)
if(MSVC)
    target_compile_options(Parallax PRIVATE /utf-8)
endif()
target_compile_definitions(Parallax PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Parallax PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_osc ParallaxArtwork
    PUBLIC juce::juce_recommended_config_flags)

# JUCE copia i plugin, mentre Standalone è un'applicazione.
if(APPLE)
    set(app "$<TARGET_BUNDLE_DIR:Parallax_Standalone>")
    set(copy_app copy_directory "${app}" "${stage}/Standalone/Parallax.app")
else()
    set(copy_app copy "$<TARGET_FILE:Parallax_Standalone>" "${stage}/Standalone/")
endif()
add_custom_command(TARGET Parallax_Standalone POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${stage}/Standalone"
    COMMAND "${CMAKE_COMMAND}" -E ${copy_app}
    VERBATIM)

# I client esterni ai wrapper JUCE usano lo stesso processore già compilato.
function(parallax_link_processor target)
    target_link_libraries(${target} PRIVATE Parallax)
    target_include_directories(${target} PRIVATE "$<TARGET_PROPERTY:Parallax,INCLUDE_DIRECTORIES>")
    target_compile_definitions(${target} PRIVATE "$<TARGET_PROPERTY:Parallax,COMPILE_DEFINITIONS>")
endfunction()

if(WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 8)
    add_subdirectory(Source/VST2)
    add_executable(ParallaxRemoveMic WIN32 Source/RemoveMic.cpp)
    target_compile_features(ParallaxRemoveMic PRIVATE cxx_std_17)
    target_compile_definitions(ParallaxRemoveMic PRIVATE _WIN32_WINNT=0x0A00)
    target_link_libraries(ParallaxRemoveMic PRIVATE setupapi newdev shell32)
    if(MSVC)
        set_property(TARGET ParallaxRemoveMic PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    endif()
    add_custom_command(TARGET ParallaxRemoveMic POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${stage}/Mic"
        COMMAND "${CMAKE_COMMAND}" -E copy "$<TARGET_FILE:ParallaxRemoveMic>" "${stage}/Mic/"
        VERBATIM)
    add_executable(ParallaxMic WIN32 Source/MicApp.cpp Source/MicStream.h Source/MicRouting.h)
    add_dependencies(ParallaxMic ParallaxRemoveMic)
    parallax_link_processor(ParallaxMic)
    add_custom_command(TARGET ParallaxMic POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${stage}/Mic"
        COMMAND "${CMAKE_COMMAND}" -E copy "$<TARGET_FILE:ParallaxMic>" "${stage}/Mic/"
        COMMAND "${CMAKE_COMMAND}" -E copy "${CMAKE_CURRENT_SOURCE_DIR}/docs/microfono.md" "${stage}/Mic/"
        VERBATIM)
endif()

if(BUILD_TESTING)
    add_subdirectory(Tests)
endif()
