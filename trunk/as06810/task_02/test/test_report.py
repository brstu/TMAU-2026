"""Print a short summary of a Google Test JUnit XML report.

With ``--sanitize`` the absolute source paths written by Google Test are
reduced to file names.  On Windows Google Test may store non-ASCII paths in
a form that is unreadable in the XML viewer, so the report stays clean.
"""

from __future__ import annotations

import os
import sys
import xml.etree.ElementTree as ET


def main() -> int:
    args = [arg for arg in sys.argv[1:] if arg != "--sanitize"]
    sanitize = "--sanitize" in sys.argv[1:]
    if len(args) != 1:
        print("usage: test_report.py <gtest-report.xml> [--sanitize]", file=sys.stderr)
        return 2

    tree = ET.parse(args[0])
    root = tree.getroot()

    if sanitize:
        changed = False
        for case in root.findall(".//testcase"):
            location = case.get("file")
            if location:
                case.set("file", os.path.basename(location.replace("\\", "/")))
                changed = True
        if changed:
            tree.write(args[0], encoding="utf-8", xml_declaration=True)

    suites = root.findall(".//testsuite")
    tests = sum(int(suite.get("tests", "0")) for suite in suites)
    failures = sum(int(suite.get("failures", "0")) for suite in suites)
    errors = sum(int(suite.get("errors", "0")) for suite in suites)
    disabled = sum(int(suite.get("disabled", "0")) for suite in suites)

    print(
        f"Google Test report: {tests} tests, {failures} failures, "
        f"{errors} errors, {disabled} disabled"
    )
    return 1 if failures or errors else 0


if __name__ == "__main__":
    raise SystemExit(main())
