import json
import sys
import xml.etree.ElementTree as ET
from pathlib import Path


def read_gtest_xml(xml_file: Path):
    if not xml_file.is_file():
        return None
    root = ET.parse(xml_file).getroot()
    total = int(root.attrib.get("tests", 0))
    failures = int(root.attrib.get("failures", 0)) + int(root.attrib.get("errors", 0))
    disabled = int(root.attrib.get("disabled", 0))
    return total, total - failures - disabled, failures


def main():
    report_dir = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("report")
    xml_info = read_gtest_xml(report_dir / "test_results.xml")
    cov_path = report_dir / "coverage_summary.json"
    cov = json.loads(cov_path.read_text(encoding="utf-8")) if cov_path.is_file() else None

    out = ["## Тестовое покрытие и результаты", ""]
    out.append("* **Способ запуска:** Локальный скрипт (`run_tests.bat`)")
    if xml_info:
        total, passed, failed = xml_info
        out.append(f"* **Всего модульных тестов:** {total}")
        out.append(f"* **Успешно пройденных тестов:** {passed} / {total}")
    else:
        failed = 0
        out.append("* **Всего модульных тестов:** (XML не найден)")
    out.append("")

    if cov:
        out.append("| Модуль / Класс | Покрытие строк (Line Coverage) | Покрытие функций (Func Coverage) | Статус |")
        out.append("| :--- | :---: | :---: | :---: |")
        for item in sorted(cov.get("files", []), key=lambda x: x.get("filename", "")):
            fname = Path(item.get("filename", "")).name
            lp = float(item.get("line_percent") or 0.0)
            fp = float(item.get("function_percent") or 0.0)
            st = "OK" if lp >= 80.0 else "Low"
            out.append(f"| `{fname}` | {lp:.1f} % | {fp:.1f} % | {st} |")
        tot_l = float(cov.get("line_percent") or 0.0)
        tot_f = float(cov.get("function_percent") or 0.0)
        overall = "Success" if failed == 0 else "Failed"
        out.append(f"| **Итоговый результат** | **{tot_l:.1f} %** | **{tot_f:.1f} %** | **{overall}** |")
    else:
        out.append("Для генерации таблицы покрытия `gcovr` требуется сборка MinGW-w64 (`g++` + `mingw32-make`).")

    target = report_dir / "summary.md"
    target.write_text("\n".join(out) + "\n", encoding="utf-8")
    print(f"\nТаблица покрытия записана в {target}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
