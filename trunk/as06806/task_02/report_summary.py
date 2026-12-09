import json
import sys
import xml.etree.ElementTree as ET
from pathlib import Path


def resolve_safe_report_dir(raw_arg: str) -> Path:
    base_dir = Path.cwd().resolve()
    script_root = Path(__file__).resolve().parent
    candidate = (base_dir / raw_arg).resolve()
    if not (candidate.is_relative_to(base_dir) or candidate.is_relative_to(script_root)):
        raise ValueError("Report directory escapes allowed workspace.")
    return candidate


def resolve_safe_file(report_dir: Path, filename: str) -> Path:
    base = report_dir.resolve()
    target = (base / filename).resolve()
    if not target.is_relative_to(base):
        raise ValueError("Target path escapes report directory.")
    return target


def parse_gtest_xml(xml_path: Path):
    if not xml_path.is_file():
        return None
    tree = ET.parse(xml_path)
    root = tree.getroot()
    total = int(root.attrib.get("tests", 0))
    failures = int(root.attrib.get("failures", 0))
    errors = int(root.attrib.get("errors", 0))
    disabled = int(root.attrib.get("disabled", 0))
    passed = total - failures - errors - disabled
    return {
        "total": total,
        "passed": passed,
        "failures": failures + errors,
        "disabled": disabled,
    }


def parse_coverage_json(json_path: Path, report_dir: Path):
    resolved_dir = report_dir.resolve()
    resolved_json = json_path.resolve()
    if not resolved_json.is_relative_to(resolved_dir):
        raise ValueError("Coverage JSON path escapes report directory.")
    if not resolved_json.is_file():
        return None
    with resolved_json.open("r", encoding="utf-8") as fh:
        return json.load(fh)


def format_test_lines(xml_stats) -> list:
    if not xml_stats:
        return ["* **Всего модульных тестов:** (XML-отчёт не найден)"]
    return [
        f"* **Всего модульных тестов:** {xml_stats['total']}",
        f"* **Успешно пройденных тестов:** {xml_stats['passed']} / {xml_stats['total']}",
    ]


def format_coverage_lines(cov, xml_stats) -> list:
    if not cov:
        return ["Отчёт покрытия `coverage_summary.json` не сформирован (требуется MinGW g++ и gcovr)."]

    rows = [
        "| Модуль / Класс | Покрытие строк (Line Coverage) | Покрытие функций (Func Coverage) | Статус |",
        "| :--- | :---: | :---: | :---: |",
    ]
    for file_entry in sorted(cov.get("files", []), key=lambda item: item.get("filename", "")):
        filename = Path(file_entry.get("filename", "")).name
        line_pct = float(file_entry.get("line_percent") or 0.0)
        func_pct = float(file_entry.get("function_percent") or 0.0)
        status = "OK" if line_pct >= 80.0 else "Low"
        rows.append(f"| `{filename}` | {line_pct:.1f} % | {func_pct:.1f} % | {status} |")

    total_line = float(cov.get("line_percent") or 0.0)
    total_func = float(cov.get("function_percent") or 0.0)
    has_failures = bool(xml_stats and xml_stats["failures"] != 0)
    overall = "Failed" if has_failures else "Success"
    rows.append(
        f"| **Итоговый результат** | **{total_line:.1f} %** | **{total_func:.1f} %** | **{overall}** |"
    )
    return rows


def write_summary_file(summary_path: Path, report_dir: Path, content: str) -> Path:
    resolved_summary = summary_path.resolve()
    if not resolved_summary.is_relative_to(report_dir.resolve()):
        raise ValueError("Summary path escapes report directory.")
    with resolved_summary.open("w", encoding="utf-8") as out_file:
        out_file.write(content)
    return resolved_summary


def main():
    raw_dir = sys.argv[1] if len(sys.argv) > 1 else "report"
    report_dir = resolve_safe_report_dir(raw_dir)
    xml_path = resolve_safe_file(report_dir, "test_results.xml")
    json_path = resolve_safe_file(report_dir, "coverage_summary.json")
    summary_path = resolve_safe_file(report_dir, "summary.md")

    xml_stats = parse_gtest_xml(xml_path)
    cov = parse_coverage_json(json_path, report_dir)

    lines = [
        "### Тестовое покрытие и результаты",
        "",
        "* **Способ запуска:** Локальный скрипт (`run_tests.bat`)",
    ]
    lines.extend(format_test_lines(xml_stats))
    lines.append("")
    lines.extend(format_coverage_lines(cov, xml_stats))

    saved_path = write_summary_file(summary_path, report_dir, "\n".join(lines) + "\n")
    print(f"\nСводка для readme.md сохранена в {saved_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
