cmake_minimum_required(VERSION 3.10)

project(DSP_Audio_Project C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Keep the console subsystem flag for Windows builds
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} /SUBSYSTEM:CONSOLE")

# Include header files directory
include_directories(${CMAKE_SOURCE_DIR}/inc)

# Define all source files
set(SOURCES
    "${CMAKE_SOURCE_DIR}/src/main_test.c"
    "${CMAKE_SOURCE_DIR}/src/pipeline.c"
    "${CMAKE_SOURCE_DIR}/src/biquad.c"
    "${CMAKE_SOURCE_DIR}/src/low_pass.c"
    "${CMAKE_SOURCE_DIR}/src/band_pass.c"
    "${CMAKE_SOURCE_DIR}/src/high_pass.c"
    "${CMAKE_SOURCE_DIR}/src/equalizer.c"
    "${CMAKE_SOURCE_DIR}/src/gain.c"
    "${CMAKE_SOURCE_DIR}/src/delay.c"
    "${CMAKE_SOURCE_DIR}/src/limiter.c"
)

# Create the executable
add_executable(dsp_test ${SOURCES})

# Apply standard warning flags based on the compiler
if(MSVC)
    target_compile_options(dsp_test PRIVATE /W4)
else()
    target_compile_options(dsp_test PRIVATE -Wall -Wextra -pedantic)
endif()

# Apply debug flags if in Debug mode
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    if(MSVC)
        target_compile_options(dsp_test PRIVATE /Zi)
    else()
        target_compile_options(dsp_test PRIVATE -g)
    endif()
endif()