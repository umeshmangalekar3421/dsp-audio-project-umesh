cmake_minimum_required(VERSION 3.15)

project(DSP_Audio_Project C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# ============================================================
# CMAKE OPTIONS (Checkbox in Visual Studio / CMake GUI)
# ============================================================
option(ENABLE_WINMERGE_TIMELINE "Enable Git Timeline & WinMerge Tool after execution" OFF)

# Console subsystem flag for Windows/MSVC builds
if(MSVC)
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} /SUBSYSTEM:CONSOLE")
endif()

# Include header directory
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/inc)

# Source files list including checksum module
set(SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/main_test.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/config_loader.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/checksum.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/pipeline.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/biquad.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/low_pass.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/band_pass.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/high_pass.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/equalizer.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/gain.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/delay.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/limiter.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/preset.c
)

# Build Target Executable
add_executable(dsp_test ${SOURCES})

# ============================================================
# CONFIG BINARY PATH INJECTION, GENERATION & AUTO-COPY
# ============================================================

# Pass absolute path definition to C code
target_compile_definitions(dsp_test PRIVATE 
    CONFIG_FILE_PATH="${CMAKE_CURRENT_SOURCE_DIR}/config.bin"
)

# Generate helper wrapper header in the build directory to print loaded config parameters
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/print_config_wrapper.h"
"#ifndef PRINT_CONFIG_WRAPPER_H\n"
"#define PRINT_CONFIG_WRAPPER_H\n"
"#include <stdio.h>\n"
"#include <math.h>\n"
"#include \"audio_config.h\"\n"
"int (load_config)(audio_config_t *config);\n"
"static inline int print_and_load_config(audio_config_t *cfg) {\n"
"    int res = (load_config)(cfg);\n"
"    if (res == 0) {\n"
"        printf(\"Loaded configuration:\\n- enable_eq: %d\\n- enable_delay: %d\\n- enable_limiter: %d\\n- global_gain_linear: %.4f\\n- low_gain_linear: %.4f\\n- mid_gain_linear: %.4f\\n- high_gain_linear: %.4f\\n- delay_seconds: %.3f\\n- limiter_threshold: %.1f\\n\\n\",\n"
"               cfg->enable_eq, cfg->enable_delay, cfg->enable_limiter,\n"
"               powf(10.0f, cfg->global_gain_db / 20.0f),\n"
"               powf(10.0f, cfg->low_gain_db / 20.0f),\n"
"               powf(10.0f, cfg->mid_gain_db / 20.0f),\n"
"               powf(10.0f, cfg->high_gain_db / 20.0f),\n"
"               cfg->delay_seconds, cfg->limiter_threshold);\n"
"    }\n"
"    return res;\n"
"}\n"
"#define load_config print_and_load_config\n"
"#endif\n"
)

# Apply force-include of the config printer wrapper only to main_test.c to intercept the load_config call
if(MSVC)
    set_source_files_properties(
        ${CMAKE_CURRENT_SOURCE_DIR}/src/main_test.c
        PROPERTIES
        COMPILE_FLAGS "/FI\"${CMAKE_CURRENT_BINARY_DIR}/print_config_wrapper.h\""
    )
else()
    set_source_files_properties(
        ${CMAKE_CURRENT_SOURCE_DIR}/src/main_test.c
        PROPERTIES
        COMPILE_FLAGS "-include \"${CMAKE_CURRENT_BINARY_DIR}/print_config_wrapper.h\""
    )
endif()

# Build the configuration generator helper executable
add_executable(config_generator
    ${CMAKE_CURRENT_SOURCE_DIR}/src/config_generator.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/checksum.c
)
target_include_directories(config_generator PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/inc)
# Map the main entrypoint to generate_config and provide all required filter coefficient values
target_compile_definitions(config_generator PRIVATE 
    generate_config=main
    LP_S1_B0=0.00312629f
    LP_S1_B1=0.00625258f
    LP_S1_B2=0.00312629f
    LP_S1_A1=-1.79158896f
    LP_S1_A2=0.80409412f
    LP_S2_B0=0.00331660f
    LP_S2_B1=0.00663319f
    LP_S2_B2=0.00331660f
    LP_S2_A1=-1.90064888f
    LP_S2_A2=0.91391527f
    BP_S1_B0=0.12491506f
    BP_S1_B1=0.00000000f
    BP_S1_B2=-0.12491506f
    BP_S1_A1=-1.66451047f
    BP_S1_A2=0.75016988f
    BP_S2_B0=0.05582542f
    BP_S2_B1=0.00000000f
    BP_S2_B2=-0.05582542f
    BP_S2_A1=-1.79592677f
    BP_S2_A2=0.88834915f
    HP_S1_B0=0.51627979f
    HP_S1_B1=-1.03255959f
    HP_S1_B2=0.51627979f
    HP_S1_A1=-0.85540037f
    HP_S1_A2=0.20971880f
    HP_S2_B0=0.67177700f
    HP_S2_B1=-1.34355400f
    HP_S2_B2=0.67177700f
    HP_S2_A1=-1.11303657f
    HP_S2_A2=0.57407142f
)

# Custom command to execute the generator and output a valid config.bin in the source folder
add_custom_command(
    OUTPUT "${CMAKE_CURRENT_SOURCE_DIR}/config.bin"
    COMMAND config_generator
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    DEPENDS config_generator
    COMMENT "Generating encrypted config.bin..."
)

# Custom target that depends on the generated config.bin file
add_custom_target(generate_config_file
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/config.bin"
)

# Ensure config.bin is generated before building dsp_test
add_dependencies(dsp_test generate_config_file)

# Pass macro definition when the WinMerge Timeline option is checked
if(ENABLE_WINMERGE_TIMELINE)
    target_compile_definitions(dsp_test PRIVATE ENABLE_WINMERGE_TIMELINE)
endif()

# Copy config.bin to output binary directory automatically post-build
add_custom_command(TARGET dsp_test POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${CMAKE_CURRENT_SOURCE_DIR}/config.bin"
    $<TARGET_FILE_DIR:dsp_test>
    COMMENT "Copying config.bin to target build directory..."
)

# Apply standard warning flags
if(MSVC)
    target_compile_options(dsp_test PRIVATE /W4)
else()
    target_compile_options(dsp_test PRIVATE -Wall -Wextra -pedantic)
endif()

# Apply Debug compilation flags
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    if(MSVC)
        target_compile_options(dsp_test PRIVATE /Zi)
    else()
        target_compile_options(dsp_test PRIVATE -g)
    endif()
endif()

# ============================================================
# INTEGRATE XML TO HTML CONVERTER SUBDIRECTORY
# ============================================================
add_subdirectory(converter)

# Copy git_timeline_gui.py to the root source directory for dsp_test runtime
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/git_timeline_gui.py")
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/src/git_timeline_gui.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/git_timeline_gui.py"
        COPYONLY
    )
endif()