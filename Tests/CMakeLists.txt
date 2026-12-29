add_executable(ParallaxTests ProcessorTests.cpp)
# Esegui lo stesso processore e lo stesso codice JUCE usati dai wrapper.
target_link_libraries(ParallaxTests PRIVATE Parallax)
target_include_directories(ParallaxTests PRIVATE "$<TARGET_PROPERTY:Parallax,INCLUDE_DIRECTORIES>")
target_compile_definitions(ParallaxTests PRIVATE "$<TARGET_PROPERTY:Parallax,COMPILE_DEFINITIONS>")
add_test(NAME processor COMMAND ParallaxTests)
add_test(NAME packages COMMAND "${CMAKE_COMMAND}"
    "-DSTAGE=${stage}" "-DMAC=${APPLE}" "-DSUFFIX=${CMAKE_EXECUTABLE_SUFFIX}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/CheckPackages.cmake")
