/*
 * html_writer.c
 *
 * HTML generation for the XML-to-HTML converter.
 *
 * Compatible with:
 *     Visual Studio 2022 / MSVC
 *     VS Code
 *     C language
 */

#include "html_writer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* ============================================================
 * HTML document header
 * ============================================================ */

int write_html_header(void *file,
                     const char *title)
{
    FILE *fp;
    char *escaped_title;

    if (file == NULL)
    {
        return -1;
    }

    fp = (FILE *)file;

    if (title == NULL)
    {
        title = "XML to HTML Converter";
    }

    /*
     * Escape the title before writing it into HTML.
     */
    escaped_title = html_escape(title);

    if (escaped_title == NULL)
    {
        return -2;
    }

    if (fprintf(
            fp,
            "<!DOCTYPE html>\n"
            "<html lang=\"en\">\n"
            "<head>\n"
            "    <meta charset=\"UTF-8\">\n"
            "    <meta name=\"viewport\" "
            "content=\"width=device-width, initial-scale=1.0\">\n"
            "    <title>%s</title>\n"
            "\n"
            "    <style>\n"
            "        * {\n"
            "            box-sizing: border-box;\n"
            "        }\n"
            "\n"
            "        body {\n"
            "            margin: 0;\n"
            "            padding: 30px;\n"
            "            font-family: Arial, Helvetica, sans-serif;\n"
            "            background: #f4f6f8;\n"
            "            color: #222;\n"
            "        }\n"
            "\n"
            "        .container {\n"
            "            width: 100%%;\n"
            "            max-width: 1600px;\n"
            "            margin: 0 auto;\n"
            "        }\n"
            "\n"
            "        .header {\n"
            "            background: #ffffff;\n"
            "            padding: 25px;\n"
            "            margin-bottom: 20px;\n"
            "            border-radius: 10px;\n"
            "            box-shadow: 0 2px 8px "
            "rgba(0, 0, 0, 0.08);\n"
            "        }\n"
            "\n"
            "        .header h1 {\n"
            "            margin: 0 0 10px 0;\n"
            "            font-size: 28px;\n"
            "        }\n"
            "\n"
            "        .header p {\n"
            "            margin: 5px 0;\n"
            "            color: #666;\n"
            "        }\n"
            "\n"
            "        .table-container {\n"
            "            width: 100%%;\n"
            "            overflow-x: auto;\n"
            "            background: #ffffff;\n"
            "            border-radius: 10px;\n"
            "            box-shadow: 0 2px 8px "
            "rgba(0, 0, 0, 0.08);\n"
            "        }\n"
            "\n"
            "        table {\n"
            "            width: 100%%;\n"
            "            border-collapse: collapse;\n"
            "            min-width: 600px;\n"
            "        }\n"
            "\n"
            "        thead {\n"
            "            background: #1f4e78;\n"
            "            color: white;\n"
            "        }\n"
            "\n"
            "        th {\n"
            "            padding: 14px 12px;\n"
            "            text-align: left;\n"
            "            font-weight: 600;\n"
            "            border-right: 1px solid "
            "rgba(255, 255, 255, 0.2);\n"
            "            white-space: nowrap;\n"
            "        }\n"
            "\n"
            "        td {\n"
            "            padding: 12px;\n"
            "            border-bottom: 1px solid #ddd;\n"
            "            border-right: 1px solid #eee;\n"
            "            vertical-align: top;\n"
            "            word-break: break-word;\n"
            "        }\n"
            "\n"
            "        tbody tr:nth-child(even) {\n"
            "            background: #f8f9fa;\n"
            "        }\n"
            "\n"
            "        tbody tr:hover {\n"
            "            background: #eaf2f8;\n"
            "        }\n"
            "\n"
            "        .empty {\n"
            "            text-align: center;\n"
            "            padding: 40px;\n"
            "            color: #777;\n"
            "        }\n"
            "\n"
            "        .footer {\n"
            "            margin-top: 20px;\n"
            "            text-align: center;\n"
            "            color: #777;\n"
            "            font-size: 13px;\n"
            "        }\n"
            "\n"
            "        @media (max-width: 768px) {\n"
            "            body {\n"
            "                padding: 10px;\n"
            "            }\n"
            "\n"
            "            .header h1 {\n"
            "                font-size: 22px;\n"
            "            }\n"
            "\n"
            "            th,\n"
            "            td {\n"
            "                padding: 8px;\n"
            "            }\n"
            "        }\n"
            "    </style>\n"
            "</head>\n"
            "<body>\n"
            "    <div class=\"container\">\n"
            "        <div class=\"header\">\n"
            "            <h1>%s</h1>\n"
            "            <p>Generated automatically from XML data.</p>\n"
            "        </div>\n",
            escaped_title
        ) < 0)
    {
        free(escaped_title);
        return -1;
    }

    free(escaped_title);

    return 0;
}


/* ============================================================
 * HTML table header
 * ============================================================ */

int write_html_table_header(void *file,
                            const XmlTable *table)
{
    FILE *fp;
    size_t column_index;

    if (file == NULL ||
        table == NULL)
    {
        return -1;
    }

    fp = (FILE *)file;

    if (fprintf(
            fp,
            "        <div class=\"table-container\">\n"
            "            <table>\n"
            "                <thead>\n"
            "                    <tr>\n"
        ) < 0)
    {
        return -1;
    }

    /*
     * Write one <th> for every discovered XML column.
     */
    for (column_index = 0;
         column_index < table->column_count;
         column_index++)
    {
        char *escaped_column;

        escaped_column =
            html_escape(
                table->column_names[column_index]
            );

        if (escaped_column == NULL)
        {
            return -2;
        }

        if (fprintf(
                fp,
                "                        "
                "<th>%s</th>\n",
                escaped_column
            ) < 0)
        {
            free(escaped_column);
            return -1;
        }

        free(escaped_column);
    }

    if (fprintf(
            fp,
            "                    </tr>\n"
            "                </thead>\n"
            "                <tbody>\n"
        ) < 0)
    {
        return -1;
    }

    return 0;
}


/* ============================================================
 * HTML table rows
 * ============================================================ */

int write_html_table_rows(void *file,
                          const XmlTable *table)
{
    FILE *fp;
    size_t row_index;
    size_t column_index;

    if (file == NULL ||
        table == NULL)
    {
        return -1;
    }

    fp = (FILE *)file;

    /*
     * Handle empty XML data.
     */
    if (table->row_count == 0)
    {
        if (fprintf(
                fp,
                "                    <tr>\n"
                "                        <td "
                "class=\"empty\" colspan=\"%llu\">\n"
                "                            "
                "No records found.\n"
                "                        </td>\n"
                "                    </tr>\n",
                (unsigned long long)
                    (table->column_count > 0
                         ? table->column_count
                         : 1)
            ) < 0)
        {
            return -1;
        }

        return 0;
    }


    /*
     * Write every XML record as one HTML row.
     */
    for (row_index = 0;
         row_index < table->row_count;
         row_index++)
    {
        if (fprintf(
                fp,
                "                    <tr>\n"
            ) < 0)
        {
            return -1;
        }


        for (column_index = 0;
             column_index < table->column_count;
             column_index++)
        {
            const char *value;
            char *escaped_value;

            value =
                table->rows[row_index]
                     .cells[column_index]
                     .value;

            if (value == NULL)
            {
                value = "";
            }

            /*
             * Escape XML data before inserting into HTML.
             *
             * Example:
             *
             * XML:
             *     <Name>Tom &amp; Jerry</Name>
             *
             * HTML output:
             *     Tom &amp; Jerry
             *
             * This prevents XML data from breaking
             * the generated HTML.
             */
            escaped_value =
                html_escape(value);

            if (escaped_value == NULL)
            {
                return -2;
            }


            if (fprintf(
                    fp,
                    "                        "
                    "<td>%s</td>\n",
                    escaped_value
                ) < 0)
            {
                free(escaped_value);
                return -1;
            }

            free(escaped_value);
        }


        if (fprintf(
                fp,
                "                    </tr>\n"
            ) < 0)
        {
            return -1;
        }
    }

    return 0;
}


/* ============================================================
 * HTML document footer
 * ============================================================ */

int write_html_footer(void *file)
{
    FILE *fp;

    if (file == NULL)
    {
        return -1;
    }

    fp = (FILE *)file;

    if (fprintf(
            fp,
            "                </tbody>\n"
            "            </table>\n"
            "        </div>\n"
            "\n"
            "        <div class=\"footer\">\n"
            "            XML to HTML Converter\n"
            "        </div>\n"
            "    </div>\n"
            "</body>\n"
            "</html>\n"
        ) < 0)
    {
        return -1;
    }

    return 0;
}


/* ============================================================
 * Complete HTML file writer
 * ============================================================ */

int write_html_file(const char *output_file_path,
                    const XmlTable *table)
{
    FILE *fp;
    int result;

    if (output_file_path == NULL ||
        table == NULL)
    {
        return -1;
    }

    printf(
        "Creating HTML file:\n%s\n",
        output_file_path
    );


    /*
     * Open output file.
     *
     * "w" creates a new file or overwrites
     * an existing file.
     */
    fp = fopen(
        output_file_path,
        "w"
    );

    if (fp == NULL)
    {
        perror(
            "ERROR: Cannot create HTML file"
        );

        return -2;
    }


    /*
     * Write HTML header.
     */
    result =
        write_html_header(
            fp,
            "Automated XML Results"
        );

    if (result != 0)
    {
        fclose(fp);
        return result;
    }


    /*
     * Write table header.
     */
    result =
        write_html_table_header(
            fp,
            table
        );

    if (result != 0)
    {
        fclose(fp);
        return result;
    }


    /*
     * Write table rows.
     */
    result =
        write_html_table_rows(
            fp,
            table
        );

    if (result != 0)
    {
        fclose(fp);
        return result;
    }


    /*
     * Write HTML footer.
     */
    result =
        write_html_footer(
            fp
        );

    if (result != 0)
    {
        fclose(fp);
        return result;
    }


    /*
     * Close the file.
     */
    if (fclose(fp) != 0)
    {
        return -4;
    }

    printf(
        "HTML file created successfully.\n"
    );

    return 0;
}


/* ============================================================
 * Open HTML file in default browser
 * ============================================================ */

int open_html_in_browser(
    const char *html_file_path
)
{
    size_t command_length;
    char *command;
    int result;

    if (html_file_path == NULL ||
        html_file_path[0] == '\0')
    {
        return -1;
    }


    /*
     * Windows command:
     *
     * start "" "C:\path\file.html"
     *
     * The empty quoted string is required because
     * Windows treats the first quoted argument as
     * the window title.
     */
    command_length =
        strlen("start \"\" \"\"") +
        strlen(html_file_path) +
        1;

    command =
        (char *)malloc(
            command_length
        );

    if (command == NULL)
    {
        return -1;
    }


    sprintf(
        command,
        "start \"\" \"%s\"",
        html_file_path
    );


    printf(
        "Opening HTML file in browser...\n"
    );


    result =
        system(command);


    free(command);


    if (result != 0)
    {
        fprintf(
            stderr,
            "WARNING: Could not automatically "
            "open the browser.\n"
        );

        return -1;
    }

    return 0;
}