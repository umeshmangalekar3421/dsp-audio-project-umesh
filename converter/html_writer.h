
#ifndef HTML_WRITER_H
#define HTML_WRITER_H

#include "xml_to_html.h"

/*
 * Write an XmlTable to an HTML file.
 *
 * Parameters:
 *     output_file_path - path of the HTML file to create
 *     table            - table data generated from XML
 *
 * Returns:
 *      0  - success
 *     -1  - invalid arguments
 *     -2  - cannot open output file
 *     -3  - memory allocation failure
 *     -4  - file writing error
 */
int write_html_file(const char *output_file_path,
                    const XmlTable *table);


/*
 * Write the HTML document header.
 *
 * Includes:
 *     - DOCTYPE
 *     - HTML element
 *     - META charset
 *     - CSS styles
 *     - Page title
 *
 * Returns:
 *      0  - success
 *     -1  - error
 */
int write_html_header(void *file,
                     const char *title);


/*
 * Write the HTML table header.
 *
 * Example:
 *
 * <thead>
 *     <tr>
 *         <th>Name</th>
 *         <th>Age</th>
 *     </tr>
 * </thead>
 *
 * Returns:
 *      0  - success
 *     -1  - error
 *     -2  - memory allocation failure
 */
int write_html_table_header(void *file,
                            const XmlTable *table);


/*
 * Write all table rows.
 *
 * Each XML record becomes one HTML table row.
 *
 * Returns:
 *      0  - success
 *     -1  - error
 *     -2  - memory allocation failure
 */
int write_html_table_rows(void *file,
                          const XmlTable *table);


/*
 * Write the closing HTML tags.
 *
 * Returns:
 *      0  - success
 *     -1  - error
 */
int write_html_footer(void *file);


/*
 * Open the generated HTML file using the
 * default Windows browser.
 *
 * Windows implementation:
 *
 *     start "" "file.html"
 *
 * Returns:
 *      0  - browser launch command executed
 *     -1  - invalid file path
 */
int open_html_in_browser(const char *html_file_path);

#endif /* HTML_WRITER_H */

