import sys
import os
import xml.etree.ElementTree as ET

def convert_cunit_to_junit(cunit_xml, junit_xml):
    cunit_path = os.path.normpath(cunit_xml)
    if not os.path.exists(cunit_path):
        raise FileNotFoundError(f"Input CUnit XML file not found at: {cunit_path}")
    
    tree = ET.parse(cunit_path)
    root = tree.getroot()

    # Create root JUnit element
    junit_root = ET.Element("testsuites")
    total_tests = 0
    total_failures = 0

    # Extract all CUnit test records
    successes = root.findall('.//CUNIT_RUN_TEST_SUCCESS')
    failures = root.findall('.//CUNIT_RUN_TEST_FAILURE')

    # Group everything into a standard JUnit suite for the dashboard
    suite = ET.SubElement(junit_root, "testsuite", name="CUnit Automated Tests")

    # Map successful tests
    for s in successes:
        name_node = s.find('.//TEST_NAME')
        name = name_node.text if name_node is not None else "Unknown_Test"
        ET.SubElement(suite, "testcase", classname="CUnit_Suite", name=name)
        total_tests += 1

    # Map failed tests with their stack trace/conditions
    for f in failures:
        name_node = f.find('.//TEST_NAME')
        name = name_node.text if name_node is not None else "Unknown_Test"
        tc = ET.SubElement(suite, "testcase", classname="CUnit_Suite", name=name)

        fail_node = ET.SubElement(tc, "failure", message="Test Failed")
        cond = f.find('.//CONDITION')
        line = f.find('.//LINE_NUMBER')
        file_name = f.find('.//FILE_NAME')

        msg = ""
        if cond is not None: msg += f"Condition: {cond.text}\n"
        if file_name is not None: msg += f"File: {file_name.text}\n"
        if line is not None: msg += f"Line: {line.text}\n"
        fail_node.text = msg

        total_tests += 1
        total_failures += 1

    # Set JUnit summary attributes
    suite.set("tests", str(total_tests))
    suite.set("failures", str(total_failures))
    suite.set("errors", "0")

    junit_root.set("tests", str(total_tests))
    junit_root.set("failures", str(total_failures))
    junit_root.set("errors", "0")

    # Save to the new JUnit XML format
    junit_out = os.path.normpath(junit_xml)
    os.makedirs(os.path.dirname(os.path.abspath(junit_out)), exist_ok=True)
    ET.ElementTree(junit_root).write(junit_out, encoding="utf-8", xml_declaration=True)

if __name__ == "__main__":
    if len(sys.argv) < 3:
        print("Usage: python cunit_to_junit.py <input_cunit_xml> <output_junit_xml>")
        sys.exit(1)
    convert_cunit_to_junit(sys.argv[1], sys.argv[2])