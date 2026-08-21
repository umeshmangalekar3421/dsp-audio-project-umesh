#ifndef XML_TO_HTML_H
#define XML_TO_HTML_H

#include <stddef.h>

/*
 * Represents one HTML table cell.
 * The value is stored as a dynamically allocated string.
 */
typedef struct
{
    char *value;
} TableCell;

/*
 * Represents one row in the HTML table.
 */
typedef struct
{
    TableCell *cells;
} TableRow;

/*
 * Represents the complete dynamically generated table.
 */
typedef struct
{
    char **column_names;
    TableRow *rows;

    size_t column_count;
    size_t row_count;
} XmlTable;


/*
 * Parse an XML file and convert its repeating record structure
 * into an internal table representation.
 *
 * Parameters:
 *     xml_file_path - path to the input XML file
 *     table         - pointer to the table structure to populate
 *
 * Returns:
 *     0  - success
 *    -1  - invalid arguments
 *    -2  - memory allocation failure
 *    -3  - XML parsing failure
 *    -4  - XML structure could not be converted to a table
 */
int xml_to_table(const char *xml_file_path, XmlTable *table);


/*
 * Free all dynamically allocated memory belonging to XmlTable.
 */
void free_xml_table(XmlTable *table);


/*
 * Escape XML/HTML special characters.
 *
 * Example:
 *     "Tom & Jerry"
 *
 * becomes:
 *     "Tom &amp; Jerry"
 *
 * The returned string must be freed by the caller.
 */
char *html_escape(const char *input);


/*
 * Get the full hierarchical path of an XML element.
 *
 * Example:
 *
 *     <Employee>
 *         <Address>
 *             <City>Pune</City>
 *         </Address>
 *     </Employee>
 *
 * The column name may become:
 *
 *     Address.City
 */
char *build_element_path(const char *parent_path,
                         const char *element_name);


/*
 * Check whether an XML node contains useful text content.
 */
int has_text_content(void *node);


/*
 * Check whether an XML element contains child elements.
 */
int has_element_children(void *node);


/*
 * Count the number of leaf elements below an XML node.
 *
 * A leaf element is an element that does not contain
 * other child elements.
 */
size_t count_leaf_elements(void *node);


/*
 * Collect the column names from the detected XML record node.
 */
int collect_column_names(void *record_node,
                         XmlTable *table);


/*
 * Extract one XML record into one table row.
 */
int extract_record_row(void *record_node,
                       XmlTable *table,
                       size_t row_index);

#endif /* XML_TO_HTML_H */