import sys
import os
import xml.etree.ElementTree as ET

def parse_gtest_xml(xml_path):
    # Normalize path separators for Windows compatibility
    normalized_path = os.path.normpath(xml_path)
    
    if not os.path.exists(normalized_path):
        raise FileNotFoundError(f"Input XML file not found at: {normalized_path}")
    
    tree = ET.parse(normalized_path)
    root = tree.getroot()
    
    # Extract test cases dynamically
    all_cases = root.findall('.//testcase')
    all_failures = root.findall('.//testcase/failure')
    all_disabled = root.findall('.//testcase[@status="notrun"]')
    
    total_tests = int(root.attrib.get('tests', len(all_cases)))
    failures = int(root.attrib.get('failures', len(all_failures)))
    disabled = int(root.attrib.get('disabled', len(all_disabled)))
    errors = int(root.attrib.get('errors', 0))
    total_time = root.attrib.get('time', '0')
    
    passed = max(0, total_tests - failures - errors - disabled)

    suites = []
    suite_elements = [root] if root.tag == 'testsuite' else root.findall('.//testsuite')
    
    for suite_elem in suite_elements:
        suite_name = suite_elem.attrib.get('name', 'Unnamed Suite')
        suite_time = suite_elem.attrib.get('time', '0')
        test_cases = []
        
        for case_elem in suite_elem.findall('testcase'):
            case_name = case_elem.attrib.get('name', '')
            class_name = case_elem.attrib.get('classname', '')
            case_time = case_elem.attrib.get('time', '0')
            
            failure_elem = case_elem.find('failure')
            status = "FAILED" if failure_elem is not None else "PASSED"
            failure_msg = failure_elem.text if failure_elem is not None else ""
            
            test_cases.append({
                'name': case_name,
                'classname': class_name,
                'time': case_time,
                'status': status,
                'failure': failure_msg
            })
            
        if test_cases:
            suites.append({
                'name': suite_name,
                'time': suite_time,
                'cases': test_cases
            })
        
    return {
        'total': total_tests,
        'passed': passed,
        'failures': failures,
        'disabled': disabled,
        'errors': errors,
        'time': total_time,
        'suites': suites
    }

def generate_html(data, output_path):
    pass_rate = round((data['passed'] / data['total'] * 100), 1) if data['total'] > 0 else 0
    
    html_content = f"""<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Automated Test Execution Report</title>
    <style>
        :root {{
            --bg-primary: #0f172a;
            --bg-card: #1e293b;
            --text-main: #f8fafc;
            --text-muted: #94a3b8;
            --pass-color: #10b981;
            --fail-color: #ef4444;
            --border-color: #334155;
        }}
        body {{
            font-family: 'Segoe UI', -apple-system, BlinkMacSystemFont, Roboto, sans-serif;
            background-color: var(--bg-primary);
            color: var(--text-main);
            margin: 0;
            padding: 30px;
        }}
        .container {{ max-width: 1200px; margin: 0 auto; }}
        .header {{
            display: flex;
            justify-content: space-between;
            align-items: center;
            border-bottom: 2px solid var(--border-color);
            padding-bottom: 20px;
            margin-bottom: 30px;
        }}
        h1 {{ margin: 0; font-size: 1.8rem; letter-spacing: -0.5px; }}
        .metrics-grid {{
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(200px, 1fr));
            gap: 20px;
            margin-bottom: 30px;
        }}
        .card {{
            background: var(--bg-card);
            padding: 20px;
            border-radius: 10px;
            border: 1px solid var(--border-color);
            box-shadow: 0 4px 6px -1px rgba(0, 0, 0, 0.3);
        }}
        .card .title {{ font-size: 0.85rem; color: var(--text-muted); text-transform: uppercase; font-weight: 600; }}
        .card .value {{ font-size: 2rem; font-weight: 700; margin-top: 8px; }}
        .value.pass {{ color: var(--pass-color); }}
        .value.fail {{ color: var(--fail-color); }}
        
        .progress-bar {{
            height: 10px;
            background: var(--border-color);
            border-radius: 5px;
            overflow: hidden;
            margin-bottom: 30px;
        }}
        .progress-fill {{
            height: 100%;
            width: {pass_rate}%;
            background: var(--pass-color);
        }}
        
        .filter-container {{
            margin-bottom: 20px;
            display: flex;
            gap: 10px;
        }}
        .btn {{
            background: var(--bg-card);
            border: 1px solid var(--border-color);
            color: var(--text-main);
            padding: 8px 16px;
            border-radius: 6px;
            cursor: pointer;
            font-weight: 500;
        }}
        .btn:hover {{ background: #334155; }}
        
        .suite-card {{
            background: var(--bg-card);
            border: 1px solid var(--border-color);
            border-radius: 8px;
            margin-bottom: 20px;
            overflow: hidden;
        }}
        .suite-header {{
            background: #111827;
            padding: 15px 20px;
            font-weight: 600;
            display: flex;
            justify-content: space-between;
        }}
        .test-table {{
            width: 100%;
            border-collapse: collapse;
        }}
        .test-table th, .test-table td {{
            padding: 12px 20px;
            text-align: left;
            border-bottom: 1px solid var(--border-color);
        }}
        .badge {{
            padding: 4px 8px;
            border-radius: 4px;
            font-size: 0.75rem;
            font-weight: 700;
        }}
        .badge.PASSED {{ background: rgba(16, 185, 129, 0.2); color: var(--pass-color); }}
        .badge.FAILED {{ background: rgba(239, 68, 68, 0.2); color: var(--fail-color); }}
        
        .failure-trace {{
            background: #0f172a;
            color: #f87171;
            padding: 12px;
            font-family: monospace;
            font-size: 0.85rem;
            border-radius: 4px;
            margin-top: 8px;
            white-space: pre-wrap;
        }}
    </style>
</head>
<body>
    <div class="container">
        <div class="header">
            <div>
                <h1>Test Execution Dashboard</h1>
                <span style="color: var(--text-muted); font-size: 0.9rem;">Automated Industry Test Report</span>
            </div>
            <div style="text-align: right; color: var(--text-muted); font-size: 0.9rem;">
                Duration: <strong>{data['time']}s</strong>
            </div>
        </div>

        <div class="metrics-grid">
            <div class="card">
                <div class="title">Total Tests</div>
                <div class="value">{data['total']}</div>
            </div>
            <div class="card">
                <div class="title">Passed</div>
                <div class="value pass">{data['passed']}</div>
            </div>
            <div class="card">
                <div class="title">Failed</div>
                <div class="value fail">{data['failures']}</div>
            </div>
            <div class="card">
                <div class="title">Success Rate</div>
                <div class="value">{pass_rate}%</div>
            </div>
        </div>

        <div class="progress-bar">
            <div class="progress-fill"></div>
        </div>

        <div class="filter-container">
            <button class="btn" onclick="filterTests('all')">Show All</button>
            <button class="btn" onclick="filterTests('FAILED')">Show Failed</button>
            <button class="btn" onclick="filterTests('PASSED')">Show Passed</button>
        </div>
"""

    for suite in data['suites']:
        html_content += f"""
        <div class="suite-card">
            <div class="suite-header">
                <span>Suite: {suite['name']}</span>
                <span style="color: var(--text-muted); font-size: 0.85rem;">Time: {suite['time']}s</span>
            </div>
            <table class="test-table">
                <thead>
                    <tr>
                        <th>Status</th>
                        <th>Test Name</th>
                        <th>Class</th>
                        <th>Execution Time</th>
                    </tr>
                </thead>
                <tbody>"""
        
        for case in suite['cases']:
            html_content += f"""
                    <tr class="test-row {case['status']}">
                        <td><span class="badge {case['status']}">{case['status']}</span></td>
                        <td>
                            <strong>{case['name']}</strong>
                            {"<div class='failure-trace'>" + case['failure'] + "</div>" if case['failure'] else ""}
                        </td>
                        <td style="color: var(--text-muted);">{case['classname']}</td>
                        <td>{case['time']}s</td>
                    </tr>"""
                    
        html_content += """
                </tbody>
            </table>
        </div>"""

    html_content += """
    </div>
    <script>
        function filterTests(status) {
            const rows = document.querySelectorAll('.test-row');
            rows.forEach(row => {
                if (status === 'all' || row.classList.contains(status)) {
                    row.style.display = '';
                } else {
                    row.style.display = 'none';
                }
            });
        }
    </script>
</body>
</html>"""

    normalized_out = os.path.normpath(output_path)
    os.makedirs(os.path.dirname(os.path.abspath(normalized_out)), exist_ok=True)
    
    with open(normalized_out, 'w', encoding='utf-8') as f:
        f.write(html_content)

if __name__ == "__main__":
    if len(sys.argv) < 3:
        print("Usage: python convert_report.py <input_xml> <output_html>")
        sys.exit(1)
        
    xml_file = sys.argv[1]
    html_file = sys.argv[2]
    
    report_data = parse_gtest_xml(xml_file)
    generate_html(report_data, html_file)
    print(f"Successfully generated HTML report at: {html_file}")