
import os
import sys
import subprocess


# ============================================================
# Configuration
# ============================================================

XML_FILE = r"C:\Users\Umesh\Downloads\TestAutomated-Results.xml"

HTML_FILE = r"C:\Users\Umesh\Downloads\TestAutomated-Results.html"


# ============================================================
# Project directory
# ============================================================

PROJECT_DIR = os.path.dirname(
    os.path.abspath(__file__)
)


# ============================================================
# Bash script path
# ============================================================

BASH_SCRIPT = os.path.join(
    PROJECT_DIR,
    "xml_to_html.sh"
)


# ============================================================
# Find Git Bash
# ============================================================

def find_git_bash():

    possible_paths = [

        # Standard 64-bit Git installation
        r"C:\Program Files\Git\bin\bash.exe",

        # Git Bash usr directory
        r"C:\Program Files\Git\usr\bin\bash.exe",

        # 32-bit Git installation
        r"C:\Program Files (x86)\Git\bin\bash.exe",

        r"C:\Program Files (x86)\Git\usr\bin\bash.exe",

        # Git installed only for current user
        os.path.expandvars(
            r"%LOCALAPPDATA%\Programs\Git\bin\bash.exe"
        ),

        os.path.expandvars(
            r"%LOCALAPPDATA%\Programs\Git\usr\bin\bash.exe"
        ),
    ]


    for path in possible_paths:

        if os.path.isfile(path):

            return path


    return None


# ============================================================
# Main
# ============================================================

def main():

    print("=" * 60)

    print(
        "       XML TO HTML AUTOMATIC CONVERTER"
    )

    print("=" * 60)

    print()


    # --------------------------------------------------------
    # Check XML file
    # --------------------------------------------------------

    if not os.path.isfile(XML_FILE):

        print(
            "ERROR: XML file not found."
        )

        print()

        print(
            "Expected file:"
        )

        print(
            XML_FILE
        )

        sys.exit(1)


    # --------------------------------------------------------
    # Check Bash script
    # --------------------------------------------------------

    if not os.path.isfile(BASH_SCRIPT):

        print(
            "ERROR: Bash script not found."
        )

        print()

        print(
            "Expected file:"
        )

        print(
            BASH_SCRIPT
        )

        sys.exit(1)


    # --------------------------------------------------------
    # Find Git Bash
    # --------------------------------------------------------

    git_bash = find_git_bash()


    if git_bash is None:

        print(
            "ERROR: Git Bash was not found."
        )

        print()

        print(
            "Please install Git for Windows."
        )

        print(
            "Git Bash is normally installed at:"
        )

        print(
            r"C:\Program Files\Git\bin\bash.exe"
        )

        sys.exit(1)


    # --------------------------------------------------------
    # Display paths
    # --------------------------------------------------------

    print(
        "XML file:"
    )

    print(
        XML_FILE
    )

    print()


    print(
        "HTML output:"
    )

    print(
        HTML_FILE
    )

    print()


    print(
        "Bash script:"
    )

    print(
        BASH_SCRIPT
    )

    print()


    print(
        "Git Bash:"
    )

    print(
        git_bash
    )

    print()


    print(
        "-" * 60
    )

    print(
        "Starting Bash conversion..."
    )

    print(
        "-" * 60
    )

    print()


    # --------------------------------------------------------
    # Convert Windows paths to Git Bash paths
    #
    # Example:
    #
    # C:\Users\Umesh\Downloads\Test.xml
    #
    # becomes:
    #
    # C:/Users/Umesh/Downloads/Test.xml
    # --------------------------------------------------------

    xml_for_bash = XML_FILE.replace(
        "\\",
        "/"
    )


    html_for_bash = HTML_FILE.replace(
        "\\",
        "/"
    )


    bash_script_for_bash = BASH_SCRIPT.replace(
        "\\",
        "/"
    )


    # --------------------------------------------------------
    # Build command
    #
    # Equivalent to:
    #
    # "C:\Program Files\Git\bin\bash.exe"
    # xml_to_html.sh
    # input.xml
    # output.html
    # --------------------------------------------------------

    command = [

        git_bash,

        bash_script_for_bash,

        xml_for_bash,

        html_for_bash

    ]


    # --------------------------------------------------------
    # Execute Bash script
    # --------------------------------------------------------

    try:

        result = subprocess.run(
            command,
            check=False
        )


    except Exception as error:

        print()

        print(
            "ERROR: Could not execute Git Bash."
        )

        print()

        print(
            error
        )

        sys.exit(1)


    # --------------------------------------------------------
    # Check conversion result
    # --------------------------------------------------------

    if result.returncode != 0:

        print()

        print(
            "=" * 60
        )

        print(
            "             CONVERSION FAILED"
        )

        print(
            "=" * 60
        )

        print()

        print(
            "Bash returned exit code:"
        )

        print(
            result.returncode
        )

        sys.exit(
            result.returncode
        )


    # --------------------------------------------------------
    # Verify HTML file
    # --------------------------------------------------------

    if os.path.isfile(HTML_FILE):

        print()

        print(
            "=" * 60
        )

        print(
            "          CONVERSION SUCCESSFUL"
        )

        print(
            "=" * 60
        )

        print()

        print(
            "HTML file created:"
        )

        print(
            HTML_FILE
        )

        print()

    else:

        print()

        print(
            "WARNING: Bash completed, "
            "but HTML file was not found."
        )


# ============================================================
# Run program
# ============================================================

if __name__ == "__main__":

    main()

