
#!/usr/bin/env bash

# ============================================================
# XML TO HTML CONVERTER
#
# This Bash script:
#   1. Receives an XML input file
#   2. Receives an HTML output file
#   3. Uses Python 3 for XML parsing
#   4. Detects repeating XML records
#   5. Converts nested XML into table columns
#   6. Generates an HTML table
#   7. Opens the generated HTML in the default browser
#
# Usage:
#
#   bash xml_to_html.sh input.xml output.html
#
# Example:
#
#   bash xml_to_html.sh \
#       "C:/Users/Umesh/Downloads/TestAutomated-Results.xml" \
#       "C:/Users/Umesh/Downloads/TestAutomated-Results.html"
#
# ============================================================

set -e


# ============================================================
# Check command-line arguments
# ============================================================

if [ "$#" -ne 2 ]; then

    echo ""
    echo "ERROR: Invalid number of arguments."
    echo ""

    echo "Usage:"
    echo "  bash xml_to_html.sh input.xml output.html"
    echo ""

    exit 1

fi


# ============================================================
# Get input and output paths
# ============================================================

INPUT_XML="$1"
OUTPUT_HTML="$2"


# ============================================================
# Check XML file
# ============================================================

if [ ! -f "$INPUT_XML" ]; then

    echo ""
    echo "ERROR: XML file not found:"
    echo "$INPUT_XML"
    echo ""

    exit 1

fi


# ============================================================
# Check Python installation
# ============================================================

if command -v python >/dev/null 2>&1; then

    PYTHON_CMD="python"

elif command -v python3 >/dev/null 2>&1; then

    PYTHON_CMD="python3"

else

    echo ""
    echo "ERROR: Python 3 was not found."
    echo ""
    echo "Please install Python 3 and add it to PATH."
    echo ""

    exit 1

fi


# ============================================================
# Display information
# ============================================================

echo ""
echo "============================================================"
echo "              XML TO HTML CONVERTER"
echo "============================================================"
echo ""

echo "Input XML:"
echo "$INPUT_XML"

echo ""

echo "Output HTML:"
echo "$OUTPUT_HTML"

echo ""

echo "Python:"
echo "$PYTHON_CMD"

echo ""

echo "------------------------------------------------------------"
echo "Starting XML conversion..."
echo "------------------------------------------------------------"
echo ""


# ============================================================
# Run Python XML conversion code
# ============================================================

"$PYTHON_CMD" - "$INPUT_XML" "$OUTPUT_HTML" <<'PYTHON'

import sys
import os
import html
import webbrowser
import xml.etree.ElementTree as ET

from collections import Counter


# ============================================================
# Read command-line arguments
# ============================================================

if len(sys.argv) != 3:

    print(
        "ERROR: Expected XML input path "
        "and HTML output path."
    )

    sys.exit(1)


INPUT_FILE = sys.argv[1]
OUTPUT_FILE = sys.argv[2]


# ============================================================
# XML namespace helper
# ============================================================

def clean_tag(tag):
    """
    Remove XML namespace information from a tag.

    Example:

        {http://example.com}Employee

    becomes:

        Employee
    """

    if "}" in tag:

        return tag.split(
            "}",
            1
        )[1]

    return tag


# ============================================================
# Get all XML elements
# ============================================================

def all_elements(root):

    return list(
        root.iter()
    )


# ============================================================
# Get cleaned text content
# ============================================================

def get_text(element):
    """
    Get all text content from an XML element.

    Whitespace is normalized.

    Example:

        <Name>
            John
        </Name>

    becomes:

        John
    """

    text = "".join(
        element.itertext()
    )

    return " ".join(
        text.split()
    )


# ============================================================
# Add value to dictionary
# ============================================================

def add_value(
    data,
    key,
    value
):
    """
    Add a value to a column.

    If the same column appears multiple times,
    values are combined using '; '.
    """

    if value is None:

        return


    value = str(
        value
    ).strip()


    if value == "":

        return


    if key not in data:

        data[key] = value

        return


    if data[key] == "":

        data[key] = value

        return


    # Avoid identical duplicate values

    existing_values = data[key].split(
        "; "
    )

    if value not in existing_values:

        data[key] += (
            "; "
            + value
        )


# ============================================================
# Flatten XML element
# ============================================================

def flatten_element(
    element,
    parent_path="",
    result=None
):
    """
    Convert nested XML elements into flat columns.

    Example:

        <Address>
            <City>Pune</City>
            <State>Maharashtra</State>
        </Address>

    becomes:

        Address.City
        Address.State
    """

    if result is None:

        result = {}


    tag_name = clean_tag(
        element.tag
    )


    # --------------------------------------------------------
    # Build current path
    # --------------------------------------------------------

    if parent_path:

        current_path = (
            parent_path
            + "."
            + tag_name
        )

    else:

        current_path = tag_name


    # --------------------------------------------------------
    # Process attributes
    #
    # Example:
    #
    # <Employee id="101">
    #
    # becomes:
    #
    # Employee.@id
    # --------------------------------------------------------

    for (
        attribute_name,
        attribute_value
    ) in element.attrib.items():

        attribute_key = (
            current_path
            + ".@"
            + clean_tag(
                attribute_name
            )
        )

        add_value(
            result,
            attribute_key,
            attribute_value
        )


    # --------------------------------------------------------
    # Get child elements
    # --------------------------------------------------------

    children = list(
        element
    )


    # --------------------------------------------------------
    # Leaf element
    # --------------------------------------------------------

    if not children:

        value = get_text(
            element
        )

        add_value(
            result,
            current_path,
            value
        )

        return result


    # --------------------------------------------------------
    # Direct text for mixed content
    # --------------------------------------------------------

    direct_text = (
        element.text or ""
    ).strip()


    if direct_text:

        text_key = (
            current_path
            + ".#text"
        )

        add_value(
            result,
            text_key,
            " ".join(
                direct_text.split()
            )
        )


    # --------------------------------------------------------
    # Process child elements recursively
    # --------------------------------------------------------

    for child in children:

        flatten_element(
            child,
            current_path,
            result
        )


    return result


# ============================================================
# Detect repeating record element
# ============================================================

def find_record_tag(root):
    """
    Try to detect the XML element that represents
    one table row.

    Example:

        <Employees>
            <Employee>...</Employee>
            <Employee>...</Employee>
        </Employees>

    The function detects Employee.
    """

    elements = all_elements(
        root
    )


    # --------------------------------------------------------
    # Count tags
    # --------------------------------------------------------

    tag_counts = Counter(
        clean_tag(
            element.tag
        )
        for element in elements
    )


    candidates = []


    # --------------------------------------------------------
    # Evaluate possible repeating records
    # --------------------------------------------------------

    for element in elements:

        tag = clean_tag(
            element.tag
        )

        count = tag_counts[
            tag
        ]


        # We need repeated elements

        if count < 2:

            continue


        child_count = len(
            list(element)
        )


        attribute_count = len(
            element.attrib
        )


        # Calculate heuristic score
        #
        # More repetitions are useful.
        # Structured elements are preferred.
        # Attributes provide additional information.

        score = (
            count * 1000
            + child_count * 10
            + attribute_count
        )


        candidates.append(
            (
                score,
                count,
                child_count,
                element
            )
        )


    # --------------------------------------------------------
    # No repeating element
    # --------------------------------------------------------

    if not candidates:

        return None


    # --------------------------------------------------------
    # Select best candidate
    # --------------------------------------------------------

    candidates.sort(
        key=lambda item: item[0],
        reverse=True
    )


    return candidates[0][3]


# ============================================================
# Parse XML
# ============================================================

print(
    "Reading XML file..."
)


try:

    tree = ET.parse(
        INPUT_FILE
    )

    root = tree.getroot()


except ET.ParseError as error:

    print("")
    print(
        "ERROR: XML parsing failed."
    )

    print(
        error
    )

    sys.exit(1)


except Exception as error:

    print("")
    print(
        "ERROR: Could not read XML file."
    )

    print(
        error
    )

    sys.exit(1)


# ============================================================
# Detect record structure
# ============================================================

record_template = find_record_tag(
    root
)


# ============================================================
# Determine table rows
# ============================================================

if record_template is not None:

    record_tag = (
        record_template.tag
    )


    print(
        "Detected repeating record:"
        f" <{clean_tag(record_tag)}>"
    )


    # --------------------------------------------------------
    # Get elements with exact namespace-aware tag match
    # --------------------------------------------------------

    rows = [

        element

        for element in all_elements(
            root
        )

        if element.tag == record_tag

    ]


else:

    print(
        "No repeating record detected."
    )

    print(
        "Using root element as a single record."
    )


    rows = [
        root
    ]


# ============================================================
# Convert XML records into table rows
# ============================================================

table_rows = []

all_columns = []


for row_element in rows:

    row_data = {}


    # --------------------------------------------------------
    # Process attributes of record
    # --------------------------------------------------------

    for (
        attribute_name,
        attribute_value
    ) in row_element.attrib.items():

        key = (
            "@"
            + clean_tag(
                attribute_name
            )
        )

        add_value(
            row_data,
            key,
            attribute_value
        )


    # --------------------------------------------------------
    # Get child elements
    # --------------------------------------------------------

    children = list(
        row_element
    )


    # --------------------------------------------------------
    # Process child elements
    # --------------------------------------------------------

    if children:

        for child in children:

            flatten_element(
                child,
                "",
                row_data
            )


    else:

        # ----------------------------------------------------
        # Record itself is a leaf
        # ----------------------------------------------------

        value = get_text(
            row_element
        )

        add_value(
            row_data,
            clean_tag(
                row_element.tag
            ),
            value
        )


    # --------------------------------------------------------
    # Store row
    # --------------------------------------------------------

    table_rows.append(
        row_data
    )


    # --------------------------------------------------------
    # Add discovered columns
    # --------------------------------------------------------

    for column in row_data.keys():

        if column not in all_columns:

            all_columns.append(
                column
            )


# ============================================================
# Display XML information
# ============================================================

print(
    "Rows found    : "
    f"{len(table_rows)}"
)

print(
    "Columns found : "
    f"{len(all_columns)}"
)

print("")


print(
    "Columns:"
)

for index, column in enumerate(
    all_columns,
    start=1
):

    print(
        f"  {index}. {column}"
    )


print("")


# ============================================================
# Create output directory
# ============================================================

try:

    output_directory = os.path.dirname(
        os.path.abspath(
            OUTPUT_FILE
        )
    )


    if output_directory:

        os.makedirs(
            output_directory,
            exist_ok=True
        )


except Exception as error:

    print(
        "ERROR: Could not create "
        "output directory."
    )

    print(
        error
    )

    sys.exit(1)


# ============================================================
# Generate HTML
# ============================================================

print(
    "Generating HTML..."
)


try:

    with open(
        OUTPUT_FILE,
        "w",
        encoding="utf-8"
    ) as file:


        # ----------------------------------------------------
        # HTML document
        # ----------------------------------------------------

        file.write(
            "<!DOCTYPE html>\n"
        )

        file.write(
            '<html lang="en">\n'
        )

        file.write(
            "<head>\n"
        )


        # ----------------------------------------------------
        # Metadata
        # ----------------------------------------------------

        file.write(
            '<meta charset="UTF-8">\n'
        )

        file.write(
            '<meta name="viewport" '
            'content="width=device-width, '
            'initial-scale=1.0">\n'
        )


        file.write(
            "<title>"
            "Automated XML Results"
            "</title>\n"
        )


        # ----------------------------------------------------
        # CSS
        # ----------------------------------------------------

        file.write(
            """
<style>

* {
    box-sizing: border-box;
}

body {
    margin: 0;
    padding: 30px;

    font-family:
        Arial,
        Helvetica,
        sans-serif;

    background: #f4f6f8;
    color: #222;
}

.container {
    width: 100%;
    max-width: 1600px;
    margin: 0 auto;
}

.header {
    background: white;

    padding: 25px;

    margin-bottom: 20px;

    border-radius: 10px;

    box-shadow:
        0 2px 8px
        rgba(0, 0, 0, 0.08);
}

.header h1 {
    margin:
        0 0 10px 0;
}

.header p {
    margin: 5px 0;

    color: #666;
}

.table-container {
    width: 100%;

    overflow-x: auto;

    background: white;

    border-radius: 10px;

    box-shadow:
        0 2px 8px
        rgba(0, 0, 0, 0.08);
}

table {
    width: 100%;

    border-collapse:
        collapse;

    min-width: 600px;
}

thead {
    background: #1f4e78;

    color: white;
}

th {
    padding: 14px 12px;

    text-align: left;

    font-weight: 600;

    white-space: nowrap;

    border-right:
        1px solid
        rgba(255, 255, 255, 0.2);
}

td {
    padding: 12px;

    border-bottom:
        1px solid #ddd;

    border-right:
        1px solid #eee;

    vertical-align: top;

    word-break:
        break-word;
}

tbody tr:nth-child(even) {
    background: #f8f9fa;
}

tbody tr:hover {
    background: #eaf2f8;
}

.empty {
    text-align: center;

    padding: 40px;

    color: #777;
}

.footer {
    margin-top: 20px;

    text-align: center;

    color: #777;

    font-size: 13px;
}

@media (max-width: 768px) {

    body {
        padding: 10px;
    }

    .header h1 {
        font-size: 22px;
    }

    th,
    td {
        padding: 8px;
    }

}

</style>
"""
        )


        file.write(
            "</head>\n"
        )


        file.write(
            "<body>\n"
        )


        file.write(
            '<div class="container">\n'
        )


        # ----------------------------------------------------
        # Header
        # ----------------------------------------------------

        file.write(
            '<div class="header">\n'
        )

        file.write(
            "<h1>"
            "Automated XML Results"
            "</h1>\n"
        )


        file.write(
            "<p>"
            f"Rows: {len(table_rows)}"
            "</p>\n"
        )


        file.write(
            "<p>"
            f"Columns: {len(all_columns)}"
            "</p>\n"
        )


        file.write(
            "</div>\n"
        )


        # ----------------------------------------------------
        # Table container
        # ----------------------------------------------------

        file.write(
            '<div class="table-container">\n'
        )


        file.write(
            "<table>\n"
        )


        # ----------------------------------------------------
        # Table header
        # ----------------------------------------------------

        file.write(
            "<thead>\n"
        )


        file.write(
            "<tr>\n"
        )


        for column in all_columns:

            file.write(
                "<th>"
                + html.escape(
                    column
                )
                + "</th>\n"
            )


        file.write(
            "</tr>\n"
        )


        file.write(
            "</thead>\n"
        )


        # ----------------------------------------------------
        # Table body
        # ----------------------------------------------------

        file.write(
            "<tbody>\n"
        )


        if not table_rows:

            file.write(
                '<tr>\n'
                '<td class="empty" '
                'colspan="1">'
                'No records found.'
                '</td>\n'
                '</tr>\n'
            )


        else:

            for row in table_rows:

                file.write(
                    "<tr>\n"
                )


                for column in all_columns:

                    value = row.get(
                        column,
                        ""
                    )


                    file.write(
                        "<td>"
                        + html.escape(
                            str(value)
                        )
                        + "</td>\n"
                    )


                file.write(
                    "</tr>\n"
                )


        file.write(
            "</tbody>\n"
        )


        file.write(
            "</table>\n"
        )


        file.write(
            "</div>\n"
        )


        # ----------------------------------------------------
        # Footer
        # ----------------------------------------------------

        file.write(
            '<div class="footer">\n'
        )


        file.write(
            "Generated automatically "
            "from XML data."
        )


        file.write(
            "</div>\n"
        )


        file.write(
            "</div>\n"
        )


        file.write(
            "</body>\n"
        )


        file.write(
            "</html>\n"
        )


    print(
        "HTML generated successfully."
    )


except Exception as error:

    print("")
    print(
        "ERROR: Failed to generate HTML."
    )

    print(
        error
    )

    sys.exit(1)


# ============================================================
# Open HTML in default browser
# ============================================================

print("")


try:

    absolute_output = os.path.abspath(
        OUTPUT_FILE
    )


    print(
        "Opening HTML file in browser..."
    )


    webbrowser.open(
        "file://"
        + absolute_output
    )


except Exception as error:

    print(
        "WARNING: Could not "
        "open browser automatically."
    )

    print(
        error
    )


# ============================================================
# Final result
# ============================================================

print("")

print(
    "============================================================"
)

print(
    "           XML TO HTML CONVERSION COMPLETE"
)

print(
    "============================================================"
)

print("")

print(
    "HTML file:"
)

print(
    OUTPUT_FILE
)

print("")

PYTHON


# ============================================================
# End of Bash script
# ============================================================

echo "Bash script execution completed."

