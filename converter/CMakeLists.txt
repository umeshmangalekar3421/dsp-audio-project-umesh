cmake_minimum_required(VERSION 3.15)
project(CUnitXmlToHtmlConverter C)

# -------------------------------------------------------------------
# CMake Checkboxes (GUI Options)
# -------------------------------------------------------------------
option(GENERATE_ALLURE_REPORT "Enable generation of Allure HTML Report" ON)
option(GENERATE_JUNIT2_REPORT "Enable generation of junit2report HTML Report" ON)
option(GENERATE_CUSTOM_PYTHON_REPORT "Enable generation of Custom Python HTML Report" OFF)

# -------------------------------------------------------------------
# Directory & File Paths Configuration
# -------------------------------------------------------------------
set(CUNIT_XML_INPUT "${CMAKE_CURRENT_SOURCE_DIR}/TestAutomated-Results.xml")
set(OUTPUT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/output")
set(JUNIT_XML_OUTPUT "${OUTPUT_DIR}/Converted-JUnit-Results.xml")

set(CUNIT_TRANSLATOR_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/cunit_to_junit.py")
set(CUSTOM_HTML_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/convert_report.py")

file(MAKE_DIRECTORY "${OUTPUT_DIR}")

find_package(Python3 COMPONENTS Interpreter REQUIRED)

# -------------------------------------------------------------------
# Bulletproof path detection for Windows Store Python (LocalCache Scripts)
# -------------------------------------------------------------------
execute_process(
    COMMAND "${Python3_EXECUTABLE}" -c "import site, os, shutil; p1=shutil.which('junit2report'); p2=os.path.join(site.getusersitepackages().replace('site-packages', 'Scripts'), 'junit2report.exe'); exe = p1 if p1 and os.path.exists(p1) else (p2 if os.path.exists(p2) else ''); print(exe.replace(chr(92), '/'), end='')"
    OUTPUT_VARIABLE JUNIT2REPORT_EXE
)

# -------------------------------------------------------------------
# CHECKBOX 1: ALLURE REPORT
# -------------------------------------------------------------------
if(GENERATE_ALLURE_REPORT)
    find_program(ALLURE_EXECUTABLE allure)

    if(ALLURE_EXECUTABLE)
        set(ALLURE_INPUT_DIR "${CMAKE_BINARY_DIR}/allure-results")
        set(ALLURE_OUTPUT_DIR "${OUTPUT_DIR}/allure-report")

        file(TO_NATIVE_PATH "${ALLURE_EXECUTABLE}" ALLURE_EXE_NATIVE)
        file(TO_NATIVE_PATH "${ALLURE_OUTPUT_DIR}" ALLURE_OUT_NATIVE)
        
        # Batch file to launch server
        set(LAUNCH_ALLURE_BAT "${CMAKE_BINARY_DIR}/launch_allure.bat")
        file(WRITE "${LAUNCH_ALLURE_BAT}" "@echo off\ntitle Allure Web Server\n\"${ALLURE_EXE_NATIVE}\" open \"${ALLURE_OUT_NATIVE}\"\n")

        # Create C launcher specifically for Allure
        set(ALLURE_RUNNER "${CMAKE_BINARY_DIR}/runner_allure.c")
        file(TO_NATIVE_PATH "${LAUNCH_ALLURE_BAT}" BAT_NATIVE)
        string(REPLACE "\\" "\\\\" BAT_NATIVE_ESC "${BAT_NATIVE}")
        file(WRITE "${ALLURE_RUNNER}" "#include <stdlib.h>\nint main() {\n system(\"start \\\"\\\" \\\"${BAT_NATIVE_ESC}\\\"\");\n return 0;\n}\n")

        add_executable(GenerateAllureReport "${ALLURE_RUNNER}")

        add_custom_command(TARGET GenerateAllureReport POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E remove_directory "${ALLURE_INPUT_DIR}"
            COMMAND ${CMAKE_COMMAND} -E make_directory "${ALLURE_INPUT_DIR}"
            COMMAND "${Python3_EXECUTABLE}" "${CUNIT_TRANSLATOR_SCRIPT}" "${CUNIT_XML_INPUT}" "${JUNIT_XML_OUTPUT}"
            COMMAND ${CMAKE_COMMAND} -E copy "${JUNIT_XML_OUTPUT}" "${ALLURE_INPUT_DIR}/test-results.xml"
            COMMAND "${ALLURE_EXECUTABLE}" generate "${ALLURE_INPUT_DIR}" --clean -o "${ALLURE_OUTPUT_DIR}"
            COMMENT "Translating CUnit XML and generating Allure report..."
            VERBATIM
        )
    endif()
endif()

# -------------------------------------------------------------------
# CHECKBOX 2: JUNIT2REPORT 
# -------------------------------------------------------------------
if(GENERATE_JUNIT2_REPORT)
    set(JUNIT2_OUTPUT_FILE "${OUTPUT_DIR}/TestAutomated-Junit2Report.html")

    if(JUNIT2REPORT_EXE AND EXISTS "${JUNIT2REPORT_EXE}")
        # Create C launcher specifically for junit2report
        set(JUNIT2_RUNNER "${CMAKE_BINARY_DIR}/runner_junit2.c")
        file(TO_NATIVE_PATH "${JUNIT2_OUTPUT_FILE}" HTML_NATIVE)
        string(REPLACE "\\" "\\\\" HTML_NATIVE_ESC "${HTML_NATIVE}")
        file(WRITE "${JUNIT2_RUNNER}" "#include <stdlib.h>\nint main() {\n system(\"start \\\"\\\" \\\"${HTML_NATIVE_ESC}\\\"\");\n return 0;\n}\n")

        add_executable(GenerateJunit2Report "${JUNIT2_RUNNER}")

        add_custom_command(TARGET GenerateJunit2Report POST_BUILD
            COMMAND "${Python3_EXECUTABLE}" "${CUNIT_TRANSLATOR_SCRIPT}" "${CUNIT_XML_INPUT}" "${JUNIT_XML_OUTPUT}"
            
            # FIX: Force Python to use UTF-8 output encoding so the checkmark symbol doesn't crash the build
            COMMAND ${CMAKE_COMMAND} -E env PYTHONIOENCODING=utf-8 "${JUNIT2REPORT_EXE}" "${JUNIT_XML_OUTPUT}" -o "${JUNIT2_OUTPUT_FILE}" --template dark --title "CUnit Automated Test Execution"
            
            COMMENT "Translating CUnit XML and generating junit2report..."
            VERBATIM
        )
    else()
        message(WARNING "[HTML Converter] junit2report.exe not found! Ensure it is installed via 'pip install junit2report'.")
    endif()
endif()

# -------------------------------------------------------------------
# CHECKBOX 3: CUSTOM PYTHON SCRIPT
# -------------------------------------------------------------------
if(GENERATE_CUSTOM_PYTHON_REPORT)
    set(PYTHON_OUTPUT_FILE "${OUTPUT_DIR}/TestAutomated-PythonReport.html")

    # Create C launcher specifically for Custom Script
    set(CUSTOM_RUNNER "${CMAKE_BINARY_DIR}/runner_custom.c")
    file(TO_NATIVE_PATH "${PYTHON_OUTPUT_FILE}" PY_HTML_NATIVE)
    string(REPLACE "\\" "\\\\" PY_HTML_NATIVE_ESC "${PY_HTML_NATIVE}")
    file(WRITE "${CUSTOM_RUNNER}" "#include <stdlib.h>\nint main() {\n system(\"start \\\"\\\" \\\"${PY_HTML_NATIVE_ESC}\\\"\");\n return 0;\n}\n")

    add_executable(GenerateCustomPythonReport "${CUSTOM_RUNNER}")

    add_custom_command(TARGET GenerateCustomPythonReport POST_BUILD
        COMMAND "${Python3_EXECUTABLE}" "${CUNIT_TRANSLATOR_SCRIPT}" "${CUNIT_XML_INPUT}" "${JUNIT_XML_OUTPUT}"
        
        # FIX: Added UTF-8 encoding safeguard here as well
        COMMAND ${CMAKE_COMMAND} -E env PYTHONIOENCODING=utf-8 "${Python3_EXECUTABLE}" "${CUSTOM_HTML_SCRIPT}" "${JUNIT_XML_OUTPUT}" "${PYTHON_OUTPUT_FILE}"
        
        COMMENT "Translating CUnit XML and generating Custom Python report..."
        VERBATIM
    )
endif()