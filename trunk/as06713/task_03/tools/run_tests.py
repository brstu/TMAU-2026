"""Report each Google Test case in order and collect its XML result."""
import subprocess
import sys
import tempfile
import time
import xml.etree.ElementTree as ET
from pathlib import Path


def discover(binary):
    output = subprocess.check_output(
        [binary, "--gtest_list_tests", "--gtest_color=no"], text=True, encoding="utf-8"
    )
    suite = ""
    names = []
    for line in output.splitlines():
        name = line.partition("#")[0].strip()
        if not name:
            continue
        if not line[0].isspace():
            suite = name if name.endswith(".") else ""
        elif suite and not any(part.startswith("DISABLED_")
                               for part in (suite + name).replace(".", "/").split("/")):
            names.append(suite + name)
    if not names:
        raise RuntimeError("Google Test did not report any runnable tests.")
    return names


def run_case(binary, name, result_path):
    result_path.unlink(missing_ok=True)
    start = time.perf_counter()
    run = subprocess.run(
        [binary, f"--gtest_filter={name}", f"--gtest_output=xml:{result_path.name}",
         "--gtest_color=no"],
        cwd=result_path.parent, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
        encoding="utf-8", errors="replace", check=False,
    )
    duration = time.perf_counter() - start
    if result_path.is_file():
        root = ET.parse(result_path).getroot()
        if root.get("tests") == "1":
            status = "Failed" if run.returncode else "Passed"
            if root.find(".//skipped") is not None and not run.returncode:
                status = "Skipped"
            return status, duration, run.stdout, list(root)
    suite_name, _, case_name = name.partition(".")
    suite = ET.Element("testsuite", name=suite_name, tests="1", failures="1", errors="0")
    case = ET.SubElement(suite, "testcase", name=case_name, classname=suite_name)
    ET.SubElement(case, "failure", message="Google Test did not produce a result.")
    return "Failed", duration, run.stdout, [suite]


def main(binary, report):
    names = discover(binary)
    total = len(names)
    width = max(map(len, names)) + 6
    index_width = len(str(total))
    totals = dict(Passed=0, Failed=0, Skipped=0)
    xml = ET.Element("testsuites", name="AllTests", tests=str(total), errors="0")
    log_path = report.with_suffix(".log")
    with (tempfile.TemporaryDirectory(dir=report.parent) as temp,
          log_path.open("w", encoding="utf-8") as log):
        case_xml = Path(temp) / "case.xml"
        for index, name in enumerate(names, 1):
            print(f"      Start {index:>{index_width}}: {name}", flush=True)
            status, duration, output, suites = run_case(binary, name, case_xml)
            totals[status] += 1
            xml.extend(suites)
            log.write(output)
            print(f"{index:>{index_width}}/{total} Test #{index:>{index_width}}: "
                  f"{name:.<{width}} {status:>7}  {duration:.2f} sec", flush=True)
            if status == "Failed":
                print(output, end="" if output.endswith("\n") else "\n", flush=True)
    xml.set("failures", str(totals["Failed"]))
    xml.set("skipped", str(totals["Skipped"]))
    ET.ElementTree(xml).write(report, encoding="utf-8", xml_declaration=True)
    print(f"\n{totals['Passed']}/{total} PASSED"
          f"  |  {totals['Failed']} failed  |  {totals['Skipped']} skipped\n", flush=True)
    return int(totals["Passed"] != total)


if __name__ == "__main__":
    sys.exit(main(str(Path(sys.argv[1]).resolve()), Path(sys.argv[2]).resolve()))
