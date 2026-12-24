"""Native Tk coverage table using measurements from the current test run."""
import json
import tkinter as tk

class CoverageReport:
    def __init__(self, parent, folder):
        self.coverage = json.loads((folder / "coverage.json").read_text(encoding="utf-8"))
        self.tests = json.loads((folder / "test_summary.json").read_text(encoding="utf-8"))
        self.window = tk.Toplevel(parent)
        self.window.title("TMAU-2026 - Test results")
        self.window.configure(bg="white")
        self.height = 252 + len(self.coverage) * 38 + 60
        self.window.geometry(f"1140x{self.height}")
        self.window.minsize(1000, self.height)
        self.canvas = tk.Canvas(self.window, bg="white", highlightthickness=0)
        self.canvas.pack(fill="both", expand=True)
        self.canvas.bind("<Configure>", self.paint)
        self.window.after_idle(self.paint)
        self.window.after(400, self.window.lift)
        self.window.lift()

    def text(self, x, y, value, bold=False, size=10, color="#31475e", anchor="w"):
        self.canvas.create_text(x, y, text=value, anchor=anchor, fill=color,
                                font=("Segoe UI", size, "bold" if bold else "normal"))

    def metric(self, x, y, row, pair, width):
        hits, total = row[pair:pair+2]
        fraction = hits / total if total else None
        self.text(x, y, f"{hits} / {total}" if total else "—")
        left = x + width * 0.34
        right = x + width * 0.72
        self.canvas.create_rectangle(left, y-5, right, y+5, fill="#e2e8ee", outline="")
        if fraction is None:
            self.text(x+width-10, y, "—", anchor="e")
            return
        color = "#188444" if fraction >= 0.9 else "#a16c00"
        self.canvas.create_rectangle(left, y-5, left+(right-left)*fraction, y+5,
                                     fill=color, outline="")
        self.text(x+width-10, y, f"{100*fraction:.1f}%", bold=True, color=color, anchor="e")

    def header(self, width):
        dark = "#15245f"
        self.text(width/2, 41, "GCC Code Coverage Report", True, 23, dark, "center")
        self.canvas.create_line(20, 72, width-20, 72, fill="#d2dce7", width=2)
        self.text(36, 104, "TMAU-2026 / Laboratory 02 / Variant 20", True, color=dark)
        self.text(36, 132, f"Tests: {self.tests['passed']} / {self.tests['total']} passed, "
                  f"{self.tests['failed']} failed, {self.tests['skipped']} skipped", True)
        self.text(36, 158, f"Test run: {self.tests['timestamp']}", color="#5c7189")
        self.text(36, 184, f"Google Test: {self.tests['unit']}   ·   Integration: "
                  f"{self.tests['integration']}   ·   GCC gcov measurements", color="#5c7189")
        for y, label, offset in [(104, "Lines", 0), (131, "Branches", 4), (158, "Functions", 2)]:
            self.text(width-370, y, label)
            self.metric(width-285, y, self.coverage["total"], offset, 255)

    def table(self, width):
        columns = [36, width*0.32, width*0.55, width*0.78]
        self.canvas.create_rectangle(20, 214, width-20, 252, fill="#f1f4f8", outline="")
        for x, label in zip(columns, ["File", "Lines", "Branches", "Functions"]):
            self.text(x, 233, label, True, color="#15245f")
        rows = [(name, value) for name, value in self.coverage.items() if name != "total"]
        rows.append(("Total", self.coverage["total"]))
        for index, (name, value) in enumerate(rows):
            self.table_row(width, columns, index, name, value)

    def table_row(self, width, columns, index, name, value):
        top = 252 + index*38
        final = name == "Total"
        color = "#eaf5fc" if index % 2 else "white"
        if final:
            color = "#dbeaf6"
        self.canvas.create_rectangle(20, top, width-20, top+38, fill=color, outline="")
        self.text(36, top+19, name if final else "src/"+name, final, color="#15245f")
        for x, offset in zip(columns[1:], [0, 4, 2]):
            self.metric(x, top+19, value, offset, width*0.21)

    def paint(self, event=None):
        self.canvas.delete("all")
        width = max(self.canvas.winfo_width(), 1000)
        self.header(width)
        self.table(width)
        self.text(36, self.height-35, "Scope: C++ simulation, console interface and stability analysis.",
                  color="#5c7189")

def open_report(parent, folder):
    report = CoverageReport(parent, folder)
    report.window.coverage_report = report
    return report.window
