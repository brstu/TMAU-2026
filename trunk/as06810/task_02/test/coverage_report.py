"""Build a Markdown coverage table from a coverage report.

Supported inputs:
  * a directory with an OpenCppCoverage HTML report (``coverage``);
  * a Cobertura XML file produced by gcovr or OpenCppCoverage.

OpenCppCoverage cannot export Cobertura XML when the project path contains
non-ASCII characters (it truncates the package name at the first Cyrillic
letter), therefore its HTML report is used by default on Windows/MSVC.
"""

from __future__ import annotations

import glob
import os
import re
import sys
import xml.etree.ElementTree as ET
from collections import defaultdict

PIE_RE = re.compile(r"new RGraph\.Pie\('(pi_[^']+)', \[(\d+), (\d+)\]\)")
CANVAS_RE = re.compile(r'<canvas id="(pi_[^"]+)"')
LINK_RE = re.compile(r'<a href="[^"]+">([^<]+)</a>')


def project_root() -> str:
    return os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def is_source(path: str) -> bool:
    lowered = path.lower().replace("/", "\\")
    if "\\third_party\\" in lowered or "\\build_tests\\" in lowered:
        return False
    return lowered.startswith("src\\") or "\\src\\" in lowered


def display_path(path: str, root: str) -> str:
    """Return a path relative to the project root, in forward slashes."""
    if not os.path.isabs(path):
        normalized = path.replace("\\", "/")
        if normalized.startswith("src/"):
            return normalized
    try:
        relative = os.path.relpath(path, root)
        if not relative.startswith(".."):
            return relative.replace(os.sep, "/")
    except ValueError:
        pass

    for marker in ("\\src\\", "/src/"):
        if marker in path:
            return ("src/" + path.split(marker, 1)[1]).replace("\\", "/")
    return os.path.basename(path)


def parse_html_report(report_dir: str):
    files: dict[str, tuple[int, int]] = {}
    module_files = sorted(glob.glob(os.path.join(report_dir, "Modules", "*.html")))
    if not module_files:
        raise ValueError(f"no OpenCppCoverage module reports in {report_dir}")

    for module in module_files:
        with open(module, "r", encoding="utf-8", errors="replace") as handle:
            text = handle.read()

        pie = {
            match.group(1): (int(match.group(2)), int(match.group(3)))
            for match in PIE_RE.finditer(text)
        }

        for block in re.split(r"<tr>", text)[1:]:
            canvas = CANVAS_RE.search(block)
            link = LINK_RE.search(block)
            if not canvas or not link:
                continue
            filename = link.group(1).strip()
            if not is_source(filename):
                continue
            counts = pie.get(canvas.group(1))
            if not counts:
                continue
            covered, uncovered = counts
            total = covered + uncovered
            if total > 0:
                files[filename] = (covered, total)

    return files


def parse_xml_report(xml_path: str):
    files: dict[str, tuple[int, int]] = {}
    root = ET.parse(xml_path).getroot()

    for class_node in root.findall(".//class"):
        filename = class_node.get("filename", "")
        if not filename or not is_source(filename):
            continue

        total = 0
        covered = 0
        for line in class_node.findall("./lines/line"):
            total += 1
            try:
                if int(line.get("hits", "0")) > 0:
                    covered += 1
            except ValueError:
                pass
        if total:
            files[filename] = (covered, total)

    if not files:
        raise ValueError(
            "the XML report has no per-file data; if it was produced by "
            "OpenCppCoverage, pass its HTML directory instead"
        )
    return files


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: coverage_report.py <coverage-dir-or-cobertura.xml>", file=sys.stderr)
        return 2

    target = os.path.abspath(sys.argv[1])
    if not os.path.exists(target):
        print(f"coverage report not found: {target}", file=sys.stderr)
        return 1

    try:
        if os.path.isdir(target):
            raw = parse_html_report(target)
            tool = "OpenCppCoverage HTML"
        else:
            raw = parse_xml_report(target)
            tool = "Cobertura XML"
    except (ValueError, ET.ParseError, OSError) as error:
        print(f"coverage report error: {error}", file=sys.stderr)
        return 1

    root = project_root()
    merged: dict[str, list[int]] = defaultdict(lambda: [0, 0])
    for filename, (covered, total) in raw.items():
        item = merged[display_path(filename, root)]
        item[0] += covered
        item[1] += total

    rows = []
    for filename, (covered, total) in merged.items():
        rate = 100.0 * covered / total if total else 0.0
        rows.append((filename, covered, total, rate))
    rows.sort(key=lambda row: row[0].lower())

    total_covered = sum(row[1] for row in rows)
    total_lines = sum(row[2] for row in rows)
    total_rate = 100.0 * total_covered / total_lines if total_lines else 0.0

    print(f"### Coverage summary ({tool})\n")
    print("| File | Covered | Total | Line coverage |")
    print("| :--- | ---: | ---: | ---: |")
    for filename, covered, total, rate in rows:
        print(f"| `{filename}` | {covered} | {total} | {rate:.1f} % |")
    print(f"| **Total** | **{total_covered}** | **{total_lines}** | **{total_rate:.1f} %** |")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
