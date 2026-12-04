import json
import sys
import xml.etree.ElementTree as ET
from pathlib import Path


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


def parse_coverage_json(json_path: Path):
    if not json_path.is_file():
        return None
    with json_path.open("r", encoding="utf-8") as fh:
        return json.load(fh)


def main():
    report_dir = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("report")
    xml_stats = parse_gtest_xml(report_dir / "test_results.xml")
    cov = parse_coverage_json(report_dir / "coverage_summary.json")

    lines = ["### Тестовое покрытие и результаты", ""]
    lines.append("* **Способ запуска:** Локальный скрипт (`run_tests.bat`)")

    if xml_stats:
        lines.append(f"* **Всего модульных тестов:** {xml_stats['total']}")
        lines.append(
            f"* **Успешно пройденных тестов:** {xml_stats['passed']} / {xml_stats['total']}"
        )
    else:
        lines.append("* **Всего модульных тестов:** (XML-отчёт не найден)")

    lines.append("")

    if cov:
        lines.append(
            "| Модуль / Класс | Покрытие строк (Line Coverage) | Покрытие функций (Func Coverage) | Статус |"
        )
        lines.append("| :--- | :---: | :---: | :---: |")

        for file_entry in sorted(cov.get("files", []), key=lambda item: item.get("filename", "")):
            filename = Path(file_entry.get("filename", "")).name
            line_pct = float(file_entry.get("line_percent", 0.0))
            func_pct = float(file_entry.get("function_percent", 0.0))
            status = "OK" if line_pct >= 80.0 else "Low"
            lines.append(f"| `{filename}` | {line_pct:.1f} % | {func_pct:.1f} % | {status} |")

        total_line = float(cov.get("line_percent", 0.0))
        total_func = float(cov.get("function_percent", 0.0))
        overall = "Success" if (not xml_stats or xml_stats["failures"] == 0) else "Failed"
        lines.append(
            f"| **Итоговый результат** | **{total_line:.1f} %** | **{total_func:.1f} %** | **{overall}** |"
        )
    else:
        lines.append("Отчёт покрытия `coverage_summary.json` не сформирован (требуется MinGW g++ и gcovr).")

    summary_path = report_dir / "summary.md"
    summary_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"\nСводка для readme.md сохранена в {summary_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
