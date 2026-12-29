add_executable(ParallaxTests ProcessorTests.cpp)
parallax_link_processor(ParallaxTests)
add_test(NAME processor COMMAND ParallaxTests)
add_executable(ParallaxParameterTests ParameterTests.cpp)
parallax_link_processor(ParallaxParameterTests)
add_test(NAME parameters COMMAND ParallaxParameterTests)
add_executable(ParallaxDspTests DspTests.cpp)
parallax_link_processor(ParallaxDspTests)
add_test(NAME stereo COMMAND ParallaxDspTests)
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
