add_executable(ParallaxTests ProcessorTests.cpp)
parallax_link_processor(ParallaxTests)
add_test(NAME processor COMMAND ParallaxTests)
add_executable(ParallaxParameterTests ParameterTests.cpp)
parallax_link_processor(ParallaxParameterTests)
add_test(NAME parameters COMMAND ParallaxParameterTests)
add_executable(ParallaxEditorTests EditorTests.cpp)
parallax_link_processor(ParallaxEditorTests)
add_test(NAME editor_presets COMMAND ParallaxEditorTests "${stage}/Preview")
add_executable(ParallaxDspTests DspTests.cpp)
parallax_link_processor(ParallaxDspTests)
add_test(NAME stereo COMMAND ParallaxDspTests)
add_executable(ParallaxAdaptiveTests AdaptiveTests.cpp)
target_include_directories(ParallaxAdaptiveTests PRIVATE "${PROJECT_SOURCE_DIR}")
target_compile_features(ParallaxAdaptiveTests PRIVATE cxx_std_17)
add_test(NAME adaptive COMMAND ParallaxAdaptiveTests)
foreach(variant IN ITEMS Fourier Scalar)
    add_executable(Parallax${variant}Tests FourierTests.cpp)
    target_include_directories(Parallax${variant}Tests PRIVATE "${PROJECT_SOURCE_DIR}")
    target_compile_features(Parallax${variant}Tests PRIVATE cxx_std_17)
    add_test(NAME fft_${variant} COMMAND Parallax${variant}Tests)
endforeach()
target_compile_definitions(ParallaxScalarTests PRIVATE PARALLAX_FORCE_SCALAR=1)

add_executable(ParallaxRealtimeTests RealtimeTests.cpp)
parallax_link_processor(ParallaxRealtimeTests)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_compile_definitions(ParallaxRealtimeTests PRIVATE PARALLAX_WRAP_RT=1)
    foreach(symbol IN ITEMS malloc calloc realloc aligned_alloc posix_memalign free
                            pthread_mutex_lock pthread_mutex_trylock pthread_rwlock_rdlock pthread_rwlock_wrlock)
        target_link_options(ParallaxRealtimeTests PRIVATE "LINKER:--wrap=${symbol}")
    endforeach()
endif()
add_test(NAME realtime COMMAND ParallaxRealtimeTests)

add_executable(ParallaxQualityTests QualityTests.cpp)
parallax_link_processor(ParallaxQualityTests)
add_test(NAME quality COMMAND ParallaxQualityTests)

add_executable(ParallaxMicTests MicTests.cpp)
parallax_link_processor(ParallaxMicTests)
add_test(NAME microphone COMMAND ParallaxMicTests)
if(TARGET ParallaxMic)
    add_test(NAME microphone_ui COMMAND ParallaxMic --self-test)
    set_tests_properties(microphone_ui PROPERTIES TIMEOUT 20)
    add_test(NAME microphone_remove_filters COMMAND ParallaxRemoveMic --self-test)
    add_test(NAME microphone_remove_inventory COMMAND ParallaxRemoveMic --scan-only)
endif()

# Lo stress prolungato ha un timeout dedicato nel workflow Release.
add_executable(ParallaxSoak Soak.cpp)
parallax_link_processor(ParallaxSoak)

add_executable(ParallaxProfile Profile.cpp)
parallax_link_processor(ParallaxProfile)
if(WIN32)
    add_custom_command(TARGET ParallaxProfile POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${stage}/Profile"
        COMMAND "${CMAKE_COMMAND}" -E copy "$<TARGET_FILE:ParallaxProfile>" "${stage}/Profile/"
        VERBATIM)
endif()
add_executable(ParallaxRender Render.cpp)
target_include_directories(ParallaxRender PRIVATE "${PROJECT_SOURCE_DIR}")
target_compile_features(ParallaxRender PRIVATE cxx_std_17)
add_test(NAME packages COMMAND "${CMAKE_COMMAND}"
    "-DSTAGE=${stage}" "-DMAC=${APPLE}" "-DSUFFIX=${CMAKE_EXECUTABLE_SUFFIX}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckPackages.cmake")

if(TARGET Parallax_VST2)
    find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
    add_test(NAME vst2_host COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/Vst2Host.py" "${stage}/VST2/Parallax.dll")
endif()
