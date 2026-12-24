"""Native Tk coverage table using measurements from the current test run."""
import json
import tkinter as tk

def open_report(parent, folder):
    coverage = json.loads((folder / "coverage.json").read_text(encoding="utf-8"))
    tests = json.loads((folder / "test_summary.json").read_text(encoding="utf-8"))
    window = tk.Toplevel(parent)
    window.title("TMAU-2026 - Test results")
    window.configure(bg="white")
    window.geometry("1140x540")
    window.minsize(1000, 520)
    canvas = tk.Canvas(window, bg="white", highlightthickness=0)
    canvas.pack(fill="both", expand=True)

    def paint(event=None):
        canvas.delete("all")
        w = max(canvas.winfo_width(), 1000)
        dark = "#15245f"
        body = "#31475e"

        def text(x, y, value, bold=False, size=10, color=body, anchor="w"):
            return canvas.create_text(x, y, text=value, anchor=anchor, fill=color,
                                      font=("Segoe UI", size, "bold" if bold else "normal"))

        def metric(x, y, row, pair, width):
            hits, total = row[pair:pair+2]
            fraction = hits / total if total else None
            text(x, y, f"{hits} / {total}" if total else "—", size=10)
            left = x + width * 0.34
            right = x + width * 0.72
            canvas.create_rectangle(left, y-5, right, y+5, fill="#e2e8ee", outline="")
            if fraction is not None:
                color = "#188444" if fraction >= 0.9 else "#a16c00"
                canvas.create_rectangle(left, y-5, left+(right-left)*fraction, y+5,
                                        fill=color, outline="")
                text(x+width-10, y, f"{100*fraction:.1f}%", bold=True, color=color, anchor="e")
            else:
                text(x+width-10, y, "—", anchor="e")

        text(w/2, 41, "GCC Code Coverage Report", True, 23, dark, "center")
        canvas.create_line(20, 72, w-20, 72, fill="#d2dce7", width=2)
        text(36, 104, "TMAU-2026 / Laboratory 02 / Variant 20", True, color=dark)
        text(36, 132, f"Tests: {tests['passed']} / {tests['total']} passed, "
             f"{tests['failed']} failed, {tests['skipped']} skipped", True)
        text(36, 158, f"Test run: {tests['timestamp']}", color="#5c7189")
        text(36, 184, f"Google Test: {tests['unit']}   ·   Integration: {tests['integration']}"
             "   ·   GCC gcov measurements", color="#5c7189")
        for y, label, offset in [(104, "Lines", 0), (131, "Branches", 4), (158, "Functions", 2)]:
            text(w-370, y, label)
            metric(w-285, y, coverage["total"], offset, 255)
        left, right = 20, w-20
        columns = [36, w*0.32, w*0.55, w*0.78]
        width = w*0.21
        canvas.create_rectangle(left, 214, right, 252, fill="#f1f4f8", outline="")
        for x, label in zip(columns, ["File", "Lines", "Branches", "Functions"]):
            text(x, 233, label, True, color=dark)
        rows = [(name, value) for name, value in coverage.items() if name != "total"]
        rows.append(("Total", coverage["total"]))
        for index, (name, value) in enumerate(rows):
            top = 252 + index*38
            final = name == "Total"
            color = "#dbeaf6" if final else ("#eaf5fc" if index % 2 else "white")
            canvas.create_rectangle(left, top, right, top+38, fill=color, outline="")
            text(36, top+19, name if final else "src/"+name, final, color=dark)
            for x, offset in zip(columns[1:], [0, 4, 2]):
                metric(x, top+19, value, offset, width)
        text(36, 505, "Scope: C++ simulation, console interface and stability analysis.",
             color="#5c7189")

    canvas.bind("<Configure>", paint)
    # Keep the report independent from the model navigation buttons.
    window.after_idle(paint)
    window.after(400, window.lift)
    window.lift()
    return window
