# Interfaccia VST2 open source di Xaymar distribuita con DPF.
set(api_dir "${CMAKE_CURRENT_BINARY_DIR}/xaymar")
set(api_url "https://raw.githubusercontent.com/DISTRHO/DPF/b2db699be0a10fb06690313ac5e097bfb4fe5d66/distrho/src/xaymar-vst2")
file(MAKE_DIRECTORY "${api_dir}")
file(DOWNLOAD "${api_url}/vst.h" "${api_dir}/vst.h"
    EXPECTED_HASH SHA256=dae7b8056ffc9cdd487d376e22a5e20861a854aae36d0b64bfea9eb0fb1c903e
    TLS_VERIFY ON)
file(DOWNLOAD "${api_url}/LICENSE" "${api_dir}/LICENSE-Xaymar.txt"
    EXPECTED_HASH SHA256=d7e0e8225d97d6c46a5048daef5f471cbda3ce3e8cc44d2da8ef6a833aed4bc5
    TLS_VERIFY ON)

add_executable(ParallaxVmProfiles WriteVoicemeeterProfiles.cpp Voicemeeter.h)
parallax_link_processor(ParallaxVmProfiles)
add_library(Parallax_VST2 MODULE Vst2Plugin.cpp Voicemeeter.h)
add_dependencies(Parallax_VST2 ParallaxVmProfiles)
set_target_properties(Parallax_VST2 PROPERTIES PREFIX "" OUTPUT_NAME "Parallax")
target_include_directories(Parallax_VST2 PRIVATE "${api_dir}")
parallax_link_processor(Parallax_VST2)
add_custom_command(TARGET Parallax_VST2 POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${stage}/VST2/Voicemeeter"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "$<TARGET_FILE:Parallax_VST2>" "${api_dir}/LICENSE-Xaymar.txt" "${stage}/VST2/"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "${PROJECT_SOURCE_DIR}/docs/voicemeeter.md" "${stage}/VST2/Voicemeeter/README.md"
    COMMAND "${CMAKE_COMMAND}" -E chdir "${stage}/VST2/Voicemeeter" "$<TARGET_FILE:ParallaxVmProfiles>"
    VERBATIM)
