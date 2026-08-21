/*
 * main.c
 *
 * XML to HTML Converter
 *
 * Main application entry point.
 *
 * Compatible with:
 *     Visual Studio 2022 / MSVC
 *     VS Code
 *     C language
 *
 * Usage:
 *
 *     XmlToHtml.exe
 *
 * or:
 *
 *     XmlToHtml.exe input.xml output.html
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xml_to_html.h"
#include "html_writer.h"


/* ============================================================
 * Default file paths
 *
 * Change these paths if you want to run the program
 * without command-line arguments.
 * ============================================================ */

#define DEFAULT_INPUT_FILE \
    "C:\\Users\\Umesh\\Downloads\\TestAutomated-Results.xml"

#define DEFAULT_OUTPUT_FILE \
    "C:\\Users\\Umesh\\Downloads\\TestAutomated-Results.html"


/* ============================================================
 * Helper function
 * ============================================================ */

/*
 * Print table information to the console.
 */
static void print_table_information(
    const XmlTable *table
)
{
    size_t i;

    if (table == NULL)
    {
        return;
    }

    printf("\n");
    printf("============================================\n");
    printf("           XML PARSING RESULTS              \n");
    printf("============================================\n");

    printf(
        "Rows found    : %llu\n",
        (unsigned long long)table->row_count
    );

    printf(
        "Columns found : %llu\n",
        (unsigned long long)table->column_count
    );

    printf("\n");

    if (table->column_count > 0)
    {
        printf("Detected columns:\n");

        for (i = 0;
             i < table->column_count;
             i++)
        {
            printf(
                "  %llu. %s\n",
                (unsigned long long)(i + 1),
                table->column_names[i]
            );
        }
    }

    printf(
        "============================================\n"
    );

    printf("\n");
}


/* ============================================================
 * Main
 * ============================================================ */

int main(
    int argc,
    char *argv[]
)
{
    const char *input_file;
    const char *output_file;

    XmlTable table;

    int result;


    /*
     * Print application title.
     */
    printf(
        "============================================\n"
    );

    printf(
        "          UNIVERSAL XML TO HTML             \n"
    );

    printf(
        "              CONVERTER                     \n"
    );

    printf(
        "============================================\n"
    );

    printf("\n");


    /*
     * Determine input and output file paths.
     *
     * Case 1:
     *
     *     XmlToHtml.exe
     *
     * Uses default paths.
     *
     *
     * Case 2:
     *
     *     XmlToHtml.exe input.xml output.html
     *
     * Uses paths supplied by the user.
     */
    if (argc == 1)
    {
        input_file =
            DEFAULT_INPUT_FILE;

        output_file =
            DEFAULT_OUTPUT_FILE;

        printf(
            "No command-line arguments supplied.\n"
        );

        printf(
            "Using default file paths.\n"
        );
    }
    else if (argc == 3)
    {
        input_file =
            argv[1];

        output_file =
            argv[2];

        printf(
            "Using command-line file paths.\n"
        );
    }
    else
    {
        fprintf(
            stderr,
            "\nERROR: Invalid number of arguments.\n\n"
        );

        fprintf(
            stderr,
            "Usage:\n"
        );

        fprintf(
            stderr,
            "  XmlToHtml.exe\n"
        );

        fprintf(
            stderr,
            "  XmlToHtml.exe input.xml output.html\n"
        );

        return 1;
    }


    /*
     * Print selected paths.
     */
    printf("\n");

    printf(
        "Input XML : %s\n",
        input_file
    );

    printf(
        "Output HTML: %s\n",
        output_file
    );

    printf("\n");


    /*
     * Initialize table structure.
     *
     * This is important before passing it
     * to xml_to_table().
     */
    table.column_names = NULL;
    table.rows = NULL;
    table.column_count = 0;
    table.row_count = 0;


    /*
     * ---------------------------------------------------------
     * PHASE 1
     *
     * Parse XML and convert XML structure
     * into an internal dynamic table.
     * ---------------------------------------------------------
     */
    printf(
        "Phase 1: Parsing XML...\n"
    );

    result =
        xml_to_table(
            input_file,
            &table
        );


    /*
     * Check parsing result.
     */
    if (result != 0)
    {
        fprintf(
            stderr,
            "\nERROR: XML processing failed.\n"
        );

        switch (result)
        {
            case -1:
                fprintf(
                    stderr,
                    "Reason: Invalid arguments.\n"
                );
                break;

            case -2:
                fprintf(
                    stderr,
                    "Reason: Memory allocation failed.\n"
                );
                break;

            case -3:
                fprintf(
                    stderr,
                    "Reason: XML parsing failed.\n"
                );
                break;

            case -4:
                fprintf(
                    stderr,
                    "Reason: XML structure could "
                    "not be converted to a table.\n"
                );
                break;

            default:
                fprintf(
                    stderr,
                    "Reason: Unknown error.\n"
                );
                break;
        }

        /*
         * Clean up any memory that may have been allocated.
         */
        free_xml_table(
            &table
        );

        return 1;
    }


    /*
     * Print detected XML structure.
     */
    print_table_information(
        &table
    );


    /*
     * ---------------------------------------------------------
     * PHASE 2
     *
     * Generate HTML file.
     * ---------------------------------------------------------
     */
    printf(
        "Phase 2: Generating HTML...\n"
    );

    result =
        write_html_file(
            output_file,
            &table
        );


    /*
     * Check HTML generation result.
     */
    if (result != 0)
    {
        fprintf(
            stderr,
            "\nERROR: HTML generation failed.\n"
        );

        switch (result)
        {
            case -1:
                fprintf(
                    stderr,
                    "Reason: Invalid arguments.\n"
                );
                break;

            case -2:
                fprintf(
                    stderr,
                    "Reason: Could not create "
                    "the HTML file.\n"
                );
                break;

            case -3:
                fprintf(
                    stderr,
                    "Reason: Memory allocation failed.\n"
                );
                break;

            case -4:
                fprintf(
                    stderr,
                    "Reason: File writing error.\n"
                );
                break;

            default:
                fprintf(
                    stderr,
                    "Reason: Unknown error.\n"
                );
                break;
        }

        /*
         * Free table memory.
         */
        free_xml_table(
            &table
        );

        return 1;
    }


    /*
     * ---------------------------------------------------------
     * PHASE 3
     *
     * Open generated HTML in the default browser.
     * ---------------------------------------------------------
     */
    printf("\n");

    printf(
        "Phase 3: Opening generated HTML...\n"
    );


    result =
        open_html_in_browser(
            output_file
        );


    /*
     * Browser opening failure should not be treated
     * as a conversion failure because the HTML file
     * was already successfully created.
     */
    if (result != 0)
    {
        printf(
            "WARNING: Browser could not be opened "
            "automatically.\n"
        );

        printf(
            "You can open the file manually:\n"
        );

        printf(
            "%s\n",
            output_file
        );
    }


    /*
     * ---------------------------------------------------------
     * Clean up dynamic memory.
     * ---------------------------------------------------------
     */
    free_xml_table(
        &table
    );


    /*
     * Final message.
     */
    printf("\n");

    printf(
        "============================================\n"
    );

    printf(
        "       XML TO HTML CONVERSION COMPLETE      \n"
    );

    printf(
        "============================================\n"
    );

    printf(
        "\nHTML file:\n%s\n",
        output_file
    );

    printf("\n");

    return 0;
}