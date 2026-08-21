
/*
 * xml_to_html.c
 *
 * XML parsing and XML-to-table conversion using libxml2.
 *
 * Compile with:
 *     MSVC + libxml2
 *
 * This implementation:
 *   - Parses real XML using libxml2
 *   - Detects repeated XML elements as table records
 *   - Supports nested XML elements
 *   - Supports XML attributes
 *   - Supports CDATA
 *   - Supports multiline text
 *   - Uses dynamic memory
 *   - Flattens nested fields using dot notation
 *
 * Example:
 *
 * <Employees>
 *     <Employee id="101">
 *         <Name>John</Name>
 *         <Address>
 *             <City>Pune</City>
 *         </Address>
 *     </Employee>
 *
 *     <Employee id="102">
 *         <Name>Alice</Name>
 *         <Address>
 *             <City>Mumbai</City>
 *         </Address>
 *     </Employee>
 * </Employees>
 *
 * Columns:
 *
 *   @id
 *   Name
 *   Address.City
 *
 * If an element has multiple occurrences inside one record,
 * the values are combined with "; ".
 */

#include "xml_to_html.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include <libxml/parser.h>
#include <libxml/tree.h>


/* ============================================================
 * Internal helper functions
 * ============================================================ */

/*
 * Duplicate a C string using dynamically allocated memory.
 */
static char *duplicate_string(const char *source)
{
    size_t length;
    char *result;

    if (source == NULL)
    {
        return NULL;
    }

    length = strlen(source);

    result = (char *)malloc(length + 1);

    if (result == NULL)
    {
        return NULL;
    }

    memcpy(result, source, length + 1);

    return result;
}


/*
 * Allocate an empty string.
 */
static char *empty_string(void)
{
    char *result;

    result = (char *)malloc(1);

    if (result == NULL)
    {
        return NULL;
    }

    result[0] = '\0';

    return result;
}


/*
 * Check if an XML node is an element node.
 */
static int is_element_node(const xmlNodePtr node)
{
    if (node == NULL)
    {
        return 0;
    }

    return node->type == XML_ELEMENT_NODE;
}


/*
 * Compare two XML elements by local name and namespace.
 */
static int same_xml_element(xmlNodePtr first, xmlNodePtr second)
{
    const xmlChar *first_uri = NULL;
    const xmlChar *second_uri = NULL;

    if (first == NULL || second == NULL)
    {
        return 0;
    }

    if (first->type != XML_ELEMENT_NODE ||
        second->type != XML_ELEMENT_NODE)
    {
        return 0;
    }

    if (!xmlStrEqual(first->name, second->name))
    {
        return 0;
    }

    if (first->ns != NULL)
    {
        first_uri = first->ns->href;
    }

    if (second->ns != NULL)
    {
        second_uri = second->ns->href;
    }

    if (first_uri == NULL && second_uri == NULL)
    {
        return 1;
    }

    if (first_uri == NULL || second_uri == NULL)
    {
        return 0;
    }

    return xmlStrEqual(first_uri, second_uri);
}


/*
 * Trim leading and trailing whitespace.
 *
 * Returns a newly allocated string.
 */
static char *trim_copy(const char *input)
{
    const char *start;
    const char *end;
    size_t length;
    char *result;

    if (input == NULL)
    {
        return empty_string();
    }

    start = input;

    while (*start != '\0' &&
           isspace((unsigned char)*start))
    {
        start++;
    }

    end = input + strlen(input);

    while (end > start &&
           isspace((unsigned char)*(end - 1)))
    {
        end--;
    }

    length = (size_t)(end - start);

    result = (char *)malloc(length + 1);

    if (result == NULL)
    {
        return NULL;
    }

    memcpy(result, start, length);

    result[length] = '\0';

    return result;
}


/*
 * Get only the direct text content of an element.
 *
 * This differs from xmlNodeGetContent().
 *
 * xmlNodeGetContent() returns text from descendants too.
 *
 * This function only collects:
 *
 *     <Description>
 *         Hello
 *         <b>world</b>
 *     </Description>
 *
 * as the direct text:
 *
 *     Hello
 *
 * The nested <b> text is handled separately.
 */
static char *get_direct_text(xmlNodePtr node)
{
    xmlNodePtr child;
    size_t total_length;
    char *buffer;
    size_t current_length;

    total_length = 0;

    if (node == NULL)
    {
        return empty_string();
    }

    child = node->children;

    while (child != NULL)
    {
        if (child->type == XML_TEXT_NODE ||
            child->type == XML_CDATA_SECTION_NODE)
        {
            if (child->content != NULL)
            {
                total_length += strlen(
                    (const char *)child->content
                );
            }
        }

        child = child->next;
    }

    if (total_length == 0)
    {
        return empty_string();
    }

    buffer = (char *)malloc(total_length + 1);

    if (buffer == NULL)
    {
        return NULL;
    }

    buffer[0] = '\0';

    current_length = 0;

    child = node->children;

    while (child != NULL)
    {
        if (child->type == XML_TEXT_NODE ||
            child->type == XML_CDATA_SECTION_NODE)
        {
            if (child->content != NULL)
            {
                size_t part_length;

                part_length = strlen(
                    (const char *)child->content
                );

                memcpy(
                    buffer + current_length,
                    child->content,
                    part_length
                );

                current_length += part_length;
            }
        }

        child = child->next;
    }

    buffer[current_length] = '\0';

    {
        char *trimmed;

        trimmed = trim_copy(buffer);

        free(buffer);

        return trimmed;
    }
}


/*
 * Create a path for a nested element.
 *
 * Example:
 *
 * parent_path = "Address"
 * element_name = "City"
 *
 * result:
 *
 * Address.City
 */
char *build_element_path(const char *parent_path,
                         const char *element_name)
{
    size_t parent_length;
    size_t name_length;
    size_t total_length;
    char *result;

    if (element_name == NULL)
    {
        return NULL;
    }

    if (parent_path == NULL ||
        parent_path[0] == '\0')
    {
        return duplicate_string(element_name);
    }

    parent_length = strlen(parent_path);
    name_length = strlen(element_name);

    total_length =
        parent_length +
        1 +
        name_length +
        1;

    result = (char *)malloc(total_length);

    if (result == NULL)
    {
        return NULL;
    }

    sprintf(
        result,
        "%s.%s",
        parent_path,
        element_name
    );

    return result;
}


/*
 * Create an attribute column path.
 *
 * Example:
 *
 * Address + type
 *
 * becomes:
 *
 * Address.@type
 */
static char *build_attribute_path(const char *parent_path,
                                  const char *attribute_name)
{
    size_t parent_length;
    size_t attribute_length;
    size_t total_length;
    char *result;

    if (attribute_name == NULL)
    {
        return NULL;
    }

    if (parent_path == NULL ||
        parent_path[0] == '\0')
    {
        total_length =
            1 +
            strlen(attribute_name) +
            1;

        result = (char *)malloc(total_length);

        if (result == NULL)
        {
            return NULL;
        }

        sprintf(
            result,
            "@%s",
            attribute_name
        );

        return result;
    }

    parent_length = strlen(parent_path);
    attribute_length = strlen(attribute_name);

    total_length =
        parent_length +
        2 +
        attribute_length +
        1;

    result = (char *)malloc(total_length);

    if (result == NULL)
    {
        return NULL;
    }

    sprintf(
        result,
        "%s.@%s",
        parent_path,
        attribute_name
    );

    return result;
}


/*
 * Create a path for direct text.
 *
 * Example:
 *
 * Description.#text
 */
static char *build_text_path(const char *parent_path)
{
    if (parent_path == NULL ||
        parent_path[0] == '\0')
    {
        return duplicate_string("#text");
    }

    {
        size_t length;
        char *result;

        length =
            strlen(parent_path) +
            strlen(".#text") +
            1;

        result = (char *)malloc(length);

        if (result == NULL)
        {
            return NULL;
        }

        sprintf(
            result,
            "%s.#text",
            parent_path
        );

        return result;
    }
}


/*
 * Check if an XML element contains child elements.
 */
int has_element_children(void *node)
{
    xmlNodePtr current;

    current = (xmlNodePtr)node;

    if (current == NULL)
    {
        return 0;
    }

    current = current->children;

    while (current != NULL)
    {
        if (current->type == XML_ELEMENT_NODE)
        {
            return 1;
        }

        current = current->next;
    }

    return 0;
}


/*
 * Check if an XML element contains meaningful text.
 */
int has_text_content(void *node)
{
    xmlNodePtr current;
    char *text;
    int result;

    current = (xmlNodePtr)node;

    if (current == NULL)
    {
        return 0;
    }

    text = get_direct_text(current);

    if (text == NULL)
    {
        return 0;
    }

    result = text[0] != '\0';

    free(text);

    return result;
}


/*
 * Count leaf elements recursively.
 *
 * Example:
 *
 * <Employee>
 *     <Name>John</Name>
 *     <Address>
 *         <City>Pune</City>
 *         <State>MH</State>
 *     </Address>
 * </Employee>
 *
 * Leaf count = 3
 *
 * Name
 * Address.City
 * Address.State
 */
size_t count_leaf_elements(void *node)
{
    xmlNodePtr current;
    size_t count;

    current = (xmlNodePtr)node;

    if (current == NULL)
    {
        return 0;
    }

    count = 0;

    if (!has_element_children(current))
    {
        return 1;
    }

    current = current->children;

    while (current != NULL)
    {
        if (current->type == XML_ELEMENT_NODE)
        {
            count += count_leaf_elements(
                current
            );
        }

        current = current->next;
    }

    return count;
}


/* ============================================================
 * Dynamic table column management
 * ============================================================ */


/*
 * Check whether a table already contains a column.
 */
static int find_column(const XmlTable *table,
                       const char *column_name)
{
    size_t i;

    if (table == NULL ||
        column_name == NULL)
    {
        return -1;
    }

    for (i = 0;
         i < table->column_count;
         i++)
    {
        if (strcmp(
                table->column_names[i],
                column_name
            ) == 0)
        {
            return (int)i;
        }
    }

    return -1;
}


/*
 * Add a new column if it does not already exist.
 */
static int add_column(XmlTable *table,
                      const char *column_name)
{
    char **new_columns;
    char *new_name;

    if (table == NULL ||
        column_name == NULL ||
        column_name[0] == '\0')
    {
        return -1;
    }

    if (find_column(
            table,
            column_name
        ) >= 0)
    {
        return 0;
    }

    new_columns =
        (char **)realloc(
            table->column_names,
            sizeof(char *) *
            (table->column_count + 1)
        );

    if (new_columns == NULL)
    {
        return -1;
    }

    table->column_names = new_columns;

    new_name = duplicate_string(
        column_name
    );

    if (new_name == NULL)
    {
        return -1;
    }

    table->column_names[
        table->column_count
    ] = new_name;

    table->column_count++;

    return 0;
}


/*
 * Recursively collect attributes and leaf fields.
 */
static int collect_fields_recursive(
    xmlNodePtr node,
    const char *parent_path,
    XmlTable *table
)
{
    xmlAttrPtr attribute;
    xmlNodePtr child;
    char *current_path;

    if (node == NULL ||
        table == NULL)
    {
        return -1;
    }

    /*
     * Create current element path.
     *
     * The record itself is considered the root
     * of the table, therefore its name is not included.
     */
    if (parent_path == NULL)
    {
        current_path =
            duplicate_string("");

        if (current_path == NULL)
        {
            return -1;
        }
    }
    else
    {
        current_path =
            duplicate_string(parent_path);

        if (current_path == NULL)
        {
            return -1;
        }
    }


    /*
     * Collect XML attributes.
     */
    attribute = node->properties;

    while (attribute != NULL)
    {
        char *attribute_path;

        attribute_path =
            build_attribute_path(
                current_path,
                (const char *)attribute->name
            );

        if (attribute_path == NULL)
        {
            free(current_path);
            return -1;
        }

        if (add_column(
                table,
                attribute_path
            ) != 0)
        {
            free(attribute_path);
            free(current_path);
            return -1;
        }

        free(attribute_path);

        attribute = attribute->next;
    }


    /*
     * Process direct text.
     *
     * This is useful for mixed-content XML.
     */
    if (has_element_children(node))
    {
        char *direct_text;

        direct_text =
            get_direct_text(node);

        if (direct_text == NULL)
        {
            free(current_path);
            return -1;
        }

        if (direct_text[0] != '\0')
        {
            char *text_path;

            text_path =
                build_text_path(
                    current_path
                );

            if (text_path == NULL)
            {
                free(direct_text);
                free(current_path);
                return -1;
            }

            if (add_column(
                    table,
                    text_path
                ) != 0)
            {
                free(text_path);
                free(direct_text);
                free(current_path);
                return -1;
            }

            free(text_path);
        }

        free(direct_text);
    }


    /*
     * Process child elements.
     */
    child = node->children;

    while (child != NULL)
    {
        if (child->type == XML_ELEMENT_NODE)
        {
            char *child_path;

            child_path =
                build_element_path(
                    current_path,
                    (const char *)child->name
                );

            if (child_path == NULL)
            {
                free(current_path);
                return -1;
            }

            if (has_element_children(child))
            {
                if (collect_fields_recursive(
                        child,
                        child_path,
                        table
                    ) != 0)
                {
                    free(child_path);
                    free(current_path);
                    return -1;
                }
            }
            else
            {
                /*
                 * Leaf element.
                 */
                if (add_column(
                        table,
                        child_path
                    ) != 0)
                {
                    free(child_path);
                    free(current_path);
                    return -1;
                }
            }

            free(child_path);
        }

        child = child->next;
    }

    free(current_path);

    return 0;
}


/*
 * Collect the columns from one detected record node.
 */
int collect_column_names(void *record_node,
                         XmlTable *table)
{
    xmlNodePtr node;

    if (record_node == NULL ||
        table == NULL)
    {
        return -1;
    }

    node = (xmlNodePtr)record_node;

    /*
     * If the record itself is a leaf,
     * use its element name as the column.
     */
    if (!has_element_children(node))
    {
        if (add_column(
                table,
                (const char *)node->name
            ) != 0)
        {
            return -1;
        }

        return 0;
    }

    return collect_fields_recursive(
        node,
        "",
        table
    );
}


/* ============================================================
 * Value extraction
 * ============================================================ */


/*
 * Append text to an existing cell.
 *
 * If a value already exists:
 *
 *     value1
 *
 * and another value arrives:
 *
 *     value2
 *
 * result:
 *
 *     value1; value2
 */
static int append_cell_value(
    TableCell *cell,
    const char *value
)
{
    char *trimmed;
    char *new_value;
    size_t old_length;
    size_t new_length;

    if (cell == NULL ||
        value == NULL)
    {
        return -1;
    }

    trimmed = trim_copy(value);

    if (trimmed == NULL)
    {
        return -1;
    }

    if (trimmed[0] == '\0')
    {
        free(trimmed);
        return 0;
    }

    if (cell->value == NULL)
    {
        cell->value = trimmed;
        return 0;
    }

    if (cell->value[0] == '\0')
    {
        free(cell->value);
        cell->value = trimmed;
        return 0;
    }

    old_length = strlen(
        cell->value
    );

    new_length = strlen(
        trimmed
    );

    new_value =
        (char *)realloc(
            cell->value,
            old_length +
            2 +
            new_length +
            1
        );

    if (new_value == NULL)
    {
        free(trimmed);
        return -1;
    }

    cell->value = new_value;

    strcat(
        cell->value,
        "; "
    );

    strcat(
        cell->value,
        trimmed
    );

    free(trimmed);

    return 0;
}


/*
 * Store a field value into the correct table column.
 */
static int store_value(XmlTable *table,
                       TableRow *row,
                       const char *path,
                       const char *value)
{
    int column_index;

    if (table == NULL ||
        row == NULL ||
        path == NULL ||
        value == NULL)
    {
        return -1;
    }

    column_index =
        find_column(
            table,
            path
        );

    if (column_index < 0)
    {
        return 0;
    }

    return append_cell_value(
        &row->cells[column_index],
        value
    );
}


/*
 * Recursively extract attributes and values from a record.
 */
static int extract_fields_recursive(
    xmlNodePtr node,
    const char *parent_path,
    XmlTable *table,
    TableRow *row
)
{
    xmlAttrPtr attribute;
    xmlNodePtr child;
    char *current_path;

    if (node == NULL ||
        table == NULL ||
        row == NULL)
    {
        return -1;
    }

    if (parent_path == NULL)
    {
        current_path =
            duplicate_string("");

        if (current_path == NULL)
        {
            return -1;
        }
    }
    else
    {
        current_path =
            duplicate_string(parent_path);

        if (current_path == NULL)
        {
            return -1;
        }
    }


    /*
     * Extract attributes.
     */
    attribute = node->properties;

    while (attribute != NULL)
    {
        xmlChar *attribute_value;
        char *attribute_path;

        attribute_value =
            xmlGetProp(
                node,
                attribute->name
            );

        attribute_path =
            build_attribute_path(
                current_path,
                (const char *)attribute->name
            );

        if (attribute_path == NULL)
        {
            if (attribute_value != NULL)
            {
                xmlFree(attribute_value);
            }

            free(current_path);
            return -1;
        }

        if (attribute_value != NULL)
        {
            if (store_value(
                    table,
                    row,
                    attribute_path,
                    (const char *)attribute_value
                ) != 0)
            {
                xmlFree(attribute_value);
                free(attribute_path);
                free(current_path);
                return -1;
            }

            xmlFree(attribute_value);
        }

        free(attribute_path);

        attribute = attribute->next;
    }


    /*
     * Extract direct text from elements
     * that also contain child elements.
     */
    if (has_element_children(node))
    {
        char *direct_text;

        direct_text =
            get_direct_text(node);

        if (direct_text == NULL)
        {
            free(current_path);
            return -1;
        }

        if (direct_text[0] != '\0')
        {
            char *text_path;

            text_path =
                build_text_path(
                    current_path
                );

            if (text_path == NULL)
            {
                free(direct_text);
                free(current_path);
                return -1;
            }

            if (store_value(
                    table,
                    row,
                    text_path,
                    direct_text
                ) != 0)
            {
                free(text_path);
                free(direct_text);
                free(current_path);
                return -1;
            }

            free(text_path);
        }

        free(direct_text);
    }


    /*
     * Process child elements.
     */
    child = node->children;

    while (child != NULL)
    {
        if (child->type == XML_ELEMENT_NODE)
        {
            char *child_path;

            child_path =
                build_element_path(
                    current_path,
                    (const char *)child->name
                );

            if (child_path == NULL)
            {
                free(current_path);
                return -1;
            }


            if (has_element_children(child))
            {
                /*
                 * Nested structure.
                 */
                if (extract_fields_recursive(
                        child,
                        child_path,
                        table,
                        row
                    ) != 0)
                {
                    free(child_path);
                    free(current_path);
                    return -1;
                }
            }
            else
            {
                /*
                 * Leaf element.
                 */
                xmlChar *content;

                content =
                    xmlNodeGetContent(
                        child
                    );

                if (content != NULL)
                {
                    if (store_value(
                            table,
                            row,
                            child_path,
                            (const char *)content
                        ) != 0)
                    {
                        xmlFree(content);
                        free(child_path);
                        free(current_path);
                        return -1;
                    }

                    xmlFree(content);
                }
            }

            free(child_path);
        }

        child = child->next;
    }

    free(current_path);

    return 0;
}


/*
 * Extract one record into one table row.
 */
int extract_record_row(void *record_node,
                       XmlTable *table,
                       size_t row_index)
{
    xmlNodePtr node;
    TableRow *row;
    size_t i;

    if (record_node == NULL ||
        table == NULL ||
        row_index >= table->row_count)
    {
        return -1;
    }

    node = (xmlNodePtr)record_node;

    row = &table->rows[row_index];

    row->cells =
        (TableCell *)calloc(
            table->column_count,
            sizeof(TableCell)
        );

    if (row->cells == NULL &&
        table->column_count > 0)
    {
        return -1;
    }

    for (i = 0;
         i < table->column_count;
         i++)
    {
        row->cells[i].value =
            empty_string();

        if (row->cells[i].value == NULL)
        {
            return -1;
        }
    }


    /*
     * Special case:
     * The record itself is a leaf.
     */
    if (!has_element_children(node))
    {
        xmlChar *content;

        content =
            xmlNodeGetContent(
                node
            );

        if (content != NULL)
        {
            int result;

            result =
                store_value(
                    table,
                    row,
                    (const char *)node->name,
                    (const char *)content
                );

            xmlFree(content);

            if (result != 0)
            {
                return -1;
            }
        }

        return 0;
    }


    return extract_fields_recursive(
        node,
        "",
        table,
        row
    );
}


/* ============================================================
 * XML record detection
 * ============================================================ */


/*
 * Count how many siblings have the same XML element name.
 */
static size_t count_same_siblings(
    xmlNodePtr node
)
{
    xmlNodePtr sibling;
    size_t count;

    if (node == NULL ||
        node->parent == NULL)
    {
        return 1;
    }

    count = 0;

    sibling = node->parent->children;

    while (sibling != NULL)
    {
        if (same_xml_element(
                node,
                sibling
            ))
        {
            count++;
        }

        sibling = sibling->next;
    }

    return count;
}


/*
 * Calculate XML depth.
 */
static size_t get_node_depth(
    xmlNodePtr node
)
{
    size_t depth;

    depth = 0;

    while (node != NULL)
    {
        if (node->parent == NULL)
        {
            break;
        }

        node = node->parent;

        if (node->type == XML_ELEMENT_NODE)
        {
            depth++;
        }
    }

    return depth;
}


/*
 * Internal structure used while searching
 * for the most likely repeating record node.
 */
typedef struct
{
    xmlNodePtr node;
    size_t repeat_count;
    size_t leaf_count;
    size_t depth;
} RecordCandidate;


/*
 * Decide if candidate A should replace candidate B.
 *
 * Heuristic:
 *
 * 1. More repeated siblings is better.
 * 2. More fields is better.
 * 3. Deeper nesting is preferred on a tie.
 *
 * This is necessarily heuristic because XML itself
 * does not define a "table row".
 */
static int candidate_is_better(
    const RecordCandidate *candidate_a,
    const RecordCandidate *candidate_b
)
{
    if (candidate_b->node == NULL)
    {
        return 1;
    }

    if (candidate_a->repeat_count >
        candidate_b->repeat_count)
    {
        return 1;
    }

    if (candidate_a->repeat_count <
        candidate_b->repeat_count)
    {
        return 0;
    }

    if (candidate_a->leaf_count >
        candidate_b->leaf_count)
    {
        return 1;
    }

    if (candidate_a->leaf_count <
        candidate_b->leaf_count)
    {
        return 0;
    }

    if (candidate_a->depth >
        candidate_b->depth)
    {
        return 1;
    }

    return 0;
}


/*
 * Recursively search for the most likely repeating record.
 */
static void find_record_candidate(
    xmlNodePtr node,
    RecordCandidate *best
)
{
    xmlNodePtr child;

    if (node == NULL ||
        best == NULL)
    {
        return;
    }


    if (node->type == XML_ELEMENT_NODE)
    {
        size_t repeat_count;

        repeat_count =
            count_same_siblings(
                node
            );

        if (repeat_count >= 2)
        {
            RecordCandidate candidate;

            candidate.node =
                node;

            candidate.repeat_count =
                repeat_count;

            candidate.leaf_count =
                count_leaf_elements(
                    node
                );

            candidate.depth =
                get_node_depth(
                    node
                );

            if (candidate_is_better(
                    &candidate,
                    best
                ))
            {
                *best = candidate;
            }
        }
    }


    child = node->children;

    while (child != NULL)
    {
        if (child->type == XML_ELEMENT_NODE)
        {
            find_record_candidate(
                child,
                best
            );
        }

        child = child->next;
    }
}


/*
 * Fallback detection when there is no repeated element.
 *
 * Example:
 *
 * <Employee>
 *     <Name>John</Name>
 *     <Age>25</Age>
 * </Employee>
 *
 * The XML itself represents one record.
 */
static xmlNodePtr find_single_record(
    xmlNodePtr root
)
{
    xmlNodePtr child;
    xmlNodePtr first_element;

    if (root == NULL)
    {
        return NULL;
    }

    if (!has_element_children(root))
    {
        return root;
    }

    first_element = NULL;

    child = root->children;

    while (child != NULL)
    {
        if (child->type == XML_ELEMENT_NODE)
        {
            if (first_element == NULL)
            {
                first_element = child;
            }
        }

        child = child->next;
    }


    /*
     * If the root has exactly one child element,
     * and that child contains structured data,
     * treat the child as the record.
     */
    if (first_element != NULL)
    {
        int more_than_one;

        more_than_one = 0;

        child = first_element->next;

        while (child != NULL)
        {
            if (child->type == XML_ELEMENT_NODE)
            {
                more_than_one = 1;
                break;
            }

            child = child->next;
        }

        if (!more_than_one &&
            has_element_children(
                first_element
            ))
        {
            return first_element;
        }
    }

    /*
     * Otherwise use the root itself.
     */
    return root;
}


/*
 * Count record nodes belonging to the selected record type.
 */
static size_t count_record_nodes(
    xmlNodePtr record_node
)
{
    xmlNodePtr sibling;
    size_t count;

    if (record_node == NULL)
    {
        return 0;
    }

    /*
     * If record is root, only one record.
     */
    if (record_node->parent == NULL ||
        record_node->parent->type != XML_ELEMENT_NODE)
    {
        return 1;
    }

    count = 0;

    sibling = record_node->parent->children;

    while (sibling != NULL)
    {
        if (same_xml_element(
                record_node,
                sibling
            ))
        {
            count++;
        }

        sibling = sibling->next;
    }

    return count;
}


/*
 * Get the nth record node of the selected record type.
 */
static xmlNodePtr get_record_node(
    xmlNodePtr selected_record,
    size_t index
)
{
    xmlNodePtr sibling;
    size_t current_index;

    if (selected_record == NULL)
    {
        return NULL;
    }

    if (selected_record->parent == NULL ||
        selected_record->parent->type != XML_ELEMENT_NODE)
    {
        if (index == 0)
        {
            return selected_record;
        }

        return NULL;
    }

    current_index = 0;

    sibling =
        selected_record->parent->children;

    while (sibling != NULL)
    {
        if (same_xml_element(
                selected_record,
                sibling
            ))
        {
            if (current_index == index)
            {
                return sibling;
            }

            current_index++;
        }

        sibling = sibling->next;
    }

    return NULL;
}


/* ============================================================
 * Main XML-to-table function
 * ============================================================ */

int xml_to_table(const char *xml_file_path,
                 XmlTable *table)
{
    xmlDocPtr document;
    xmlNodePtr root;
    xmlNodePtr record_node;
    RecordCandidate best_candidate;
    size_t record_count;
    size_t i;

    if (xml_file_path == NULL ||
        table == NULL)
    {
        return -1;
    }


    /*
     * Initialize output structure.
     */
    table->column_names = NULL;
    table->rows = NULL;
    table->column_count = 0;
    table->row_count = 0;


    /*
     * Parse XML file.
     *
     * XML_PARSE_NONET:
     * Prevents external network access.
     *
     * XML_PARSE_NOBLANKS:
     * Removes insignificant blank text nodes.
     */
    document =
        xmlReadFile(
            xml_file_path,
            NULL,
            XML_PARSE_NONET |
            XML_PARSE_NOBLANKS
        );

    if (document == NULL)
    {
        fprintf(
            stderr,
            "ERROR: Failed to parse XML file:\n%s\n",
            xml_file_path
        );

        return -3;
    }


    root =
        xmlDocGetRootElement(
            document
        );

    if (root == NULL)
    {
        fprintf(
            stderr,
            "ERROR: XML document is empty.\n"
        );

        xmlFreeDoc(document);

        return -4;
    }


    /*
     * Find repeating record.
     */
    best_candidate.node = NULL;
    best_candidate.repeat_count = 0;
    best_candidate.leaf_count = 0;
    best_candidate.depth = 0;

    find_record_candidate(
        root,
        &best_candidate
    );


    if (best_candidate.node != NULL)
    {
        record_node =
            best_candidate.node;

        printf(
            "Detected repeating record: <%s>\n",
            (const char *)record_node->name
        );

        printf(
            "Repeated records detected: %llu\n",
            (unsigned long long)
                best_candidate.repeat_count
        );
    }
    else
    {
        /*
         * No repeating tag was found.
         * Treat XML as a single record.
         */
        record_node =
            find_single_record(
                root
            );

        if (record_node == NULL)
        {
            xmlFreeDoc(document);

            return -4;
        }

        printf(
            "No repeated record found.\n"
        );

        printf(
            "Using <%s> as a single record.\n",
            (const char *)record_node->name
        );
    }


    /*
     * Determine number of records.
     */
    record_count =
        count_record_nodes(
            record_node
        );

    if (record_count == 0)
    {
        xmlFreeDoc(document);

        return -4;
    }

    table->row_count =
        record_count;


    /*
     * Determine table columns from first record.
     */
    if (collect_column_names(
            record_node,
            table
        ) != 0)
    {
        xmlFreeDoc(document);

        free_xml_table(table);

        return -2;
    }


    if (table->column_count == 0)
    {
        xmlFreeDoc(document);

        free_xml_table(table);

        return -4;
    }


    /*
     * Allocate rows.
     */
    table->rows =
        (TableRow *)calloc(
            table->row_count,
            sizeof(TableRow)
        );

    if (table->rows == NULL)
    {
        xmlFreeDoc(document);

        free_xml_table(table);

        return -2;
    }


    /*
     * Extract all records.
     */
    for (i = 0;
         i < table->row_count;
         i++)
    {
        xmlNodePtr current_record;

        current_record =
            get_record_node(
                record_node,
                i
            );

        if (current_record == NULL)
        {
            xmlFreeDoc(document);

            free_xml_table(table);

            return -4;
        }

        if (extract_record_row(
                current_record,
                table,
                i
            ) != 0)
        {
            xmlFreeDoc(document);

            free_xml_table(table);

            return -2;
        }
    }


    /*
     * XML document no longer needed.
     */
    xmlFreeDoc(document);

    return 0;
}


/* ============================================================
 * HTML escaping
 * ============================================================ */

/*
 * Convert special characters into safe HTML entities.
 *
 * Example:
 *
 *     Tom & Jerry
 *
 * becomes:
 *
 *     Tom &amp; Jerry
 */
char *html_escape(const char *input)
{
    size_t required_length;
    size_t i;
    size_t position;
    char *result;

    if (input == NULL)
    {
        return empty_string();
    }


    /*
     * Calculate required output size.
     */
    required_length = 0;

    for (i = 0;
         input[i] != '\0';
         i++)
    {
        switch (input[i])
        {
            case '&':
                required_length += 5;
                break;

            case '<':
                required_length += 4;
                break;

            case '>':
                required_length += 4;
                break;

            case '"':
                required_length += 6;
                break;

            case '\'':
                required_length += 5;
                break;

            default:
                required_length += 1;
                break;
        }
    }


    result =
        (char *)malloc(
            required_length + 1
        );

    if (result == NULL)
    {
        return NULL;
    }


    /*
     * Build escaped string.
     */
    position = 0;

    for (i = 0;
         input[i] != '\0';
         i++)
    {
        switch (input[i])
        {
            case '&':
                memcpy(
                    result + position,
                    "&amp;",
                    5
                );

                position += 5;
                break;


            case '<':
                memcpy(
                    result + position,
                    "&lt;",
                    4
                );

                position += 4;
                break;


            case '>':
                memcpy(
                    result + position,
                    "&gt;",
                    4
                );

                position += 4;
                break;


            case '"':
                memcpy(
                    result + position,
                    "&quot;",
                    6
                );

                position += 6;
                break;


            case '\'':
                memcpy(
                    result + position,
                    "&#39;",
                    5
                );

                position += 5;
                break;


            default:
                result[position] =
                    input[i];

                position++;

                break;
        }
    }

    result[position] = '\0';

    return result;
}


/* ============================================================
 * Memory cleanup
 * ============================================================ */

void free_xml_table(XmlTable *table)
{
    size_t i;
    size_t j;

    if (table == NULL)
    {
        return;
    }


    /*
     * Free column names.
     */
    for (i = 0;
         i < table->column_count;
         i++)
    {
        free(
            table->column_names[i]
        );
    }

    free(
        table->column_names
    );


    /*
     * Free row cells.
     */
    for (i = 0;
         i < table->row_count;
         i++)
    {
        if (table->rows[i].cells != NULL)
        {
            for (j = 0;
                 j < table->column_count;
                 j++)
            {
                free(
                    table->rows[i]
                         .cells[j]
                         .value
                );
            }

            free(
                table->rows[i].cells
            );
        }
    }


    /*
     * Free rows.
     */
    free(
        table->rows
    );


    /*
     * Reset structure.
     */
    table->column_names = NULL;
    table->rows = NULL;
    table->column_count = 0;
    table->row_count = 0;
}

