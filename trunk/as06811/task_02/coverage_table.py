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


def read_gtest_xml(xml_file: Path):
    if not xml_file.is_file():
        return None
    root = ET.parse(xml_file).getroot()
    total = int(root.attrib.get("tests", 0))
    failures = int(root.attrib.get("failures", 0)) + int(root.attrib.get("errors", 0))
    disabled = int(root.attrib.get("disabled", 0))
    return total, total - failures - disabled, failures


def read_coverage_json(cov_path: Path, report_dir: Path):
    resolved_dir = report_dir.resolve()
    resolved_cov = cov_path.resolve()
    if not resolved_cov.is_relative_to(resolved_dir):
        raise ValueError("Coverage JSON path escapes report directory.")
    if not resolved_cov.is_file():
        return None
    with resolved_cov.open("r", encoding="utf-8") as fh:
        return json.load(fh)


def format_test_section(xml_info) -> tuple:
    if not xml_info:
        return ["* **Всего модульных тестов:** (XML не найден)"], 0
    total, passed, failed = xml_info
    return [
        f"* **Всего модульных тестов:** {total}",
        f"* **Успешно пройденных тестов:** {passed} / {total}",
    ], failed


def format_coverage_section(cov, failed: int) -> list:
    if not cov:
        return ["Для генерации таблицы покрытия `gcovr` требуется сборка MinGW-w64 (`g++` + `mingw32-make`)."]

    rows = [
        "| Модуль / Класс | Покрытие строк (Line Coverage) | Покрытие функций (Func Coverage) | Статус |",
        "| :--- | :---: | :---: | :---: |",
    ]
    for item in sorted(cov.get("files", []), key=lambda x: x.get("filename", "")):
        fname = Path(item.get("filename", "")).name
        lp = float(item.get("line_percent") or 0.0)
        fp = float(item.get("function_percent") or 0.0)
        st = "OK" if lp >= 80.0 else "Low"
        rows.append(f"| `{fname}` | {lp:.1f} % | {fp:.1f} % | {st} |")

    tot_l = float(cov.get("line_percent") or 0.0)
    tot_f = float(cov.get("function_percent") or 0.0)
    overall = "Success" if failed == 0 else "Failed"
    rows.append(f"| **Итоговый результат** | **{tot_l:.1f} %** | **{tot_f:.1f} %** | **{overall}** |")
    return rows


def write_summary_file(target_path: Path, report_dir: Path, content: str) -> Path:
    resolved_target = target_path.resolve()
    if not resolved_target.is_relative_to(report_dir.resolve()):
        raise ValueError("Summary path escapes report directory.")
    with resolved_target.open("w", encoding="utf-8") as fh:
        fh.write(content)
    return resolved_target


def main():
    raw_dir = sys.argv[1] if len(sys.argv) > 1 else "report"
    report_dir = resolve_safe_report_dir(raw_dir)
    xml_path = resolve_safe_file(report_dir, "test_results.xml")
    cov_path = resolve_safe_file(report_dir, "coverage_summary.json")
    target = resolve_safe_file(report_dir, "summary.md")

    xml_info = read_gtest_xml(xml_path)
    cov = read_coverage_json(cov_path, report_dir)
    test_lines, failed = format_test_section(xml_info)

    out = [
        "## Тестовое покрытие и результаты",
        "",
        "* **Способ запуска:** Локальный скрипт (`run_tests.bat`)",
    ]
    out.extend(test_lines)
    out.append("")
    out.extend(format_coverage_section(cov, failed))

    saved_path = write_summary_file(target, report_dir, "\n".join(out) + "\n")
    print(f"\nТаблица покрытия записана в {saved_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())