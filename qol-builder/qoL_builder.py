# SPDX-License-Identifier: AGPL-3.0-or-later
"""File-only Digitakt II QoL builder, adapted from the Sample Editing UI."""

import argparse
import os
from pathlib import Path
import queue
import subprocess
import sys
import threading
import tkinter as tk
from tkinter import filedialog, messagebox, ttk

from modular_plus import build_release, canonical, sample


EDITIONS = {
    "qol": "QoL only",
    "sample-editing": "Sample Editing only",
    "qol-sample-editing": "QoL + Sample Editing",
}
FIRMWARE_NAMES = {
    "qol": "Digitakt-II-QoL",
    "sample-editing": "Digitakt-II-Sample-Editing",
    "qol-sample-editing": "Digitakt-II-QoL-Sample-Editing",
}
EDITION_CHOICES = {
    (True, False): "qol",
    (False, True): "sample-editing",
    (True, True): "qol-sample-editing",
}
BG, PANEL, FIELD = "#171e28", "#222d3a", "#101721"
TEXT, MUTED, ACCENT = "#edf3fa", "#b2c0d1", "#8fd5ff"
EDGE, PICKED = "#43546b", "#29475e"


def apply_style(root):
    root.configure(background=BG)
    style = ttk.Style(root)
    style.theme_use("clam")
    style.configure(".", background=BG, foreground=TEXT, font=("Segoe UI", 10))
    style.configure("Brand.TLabel", foreground=ACCENT, font=("Segoe UI", 10, "bold"))
    style.configure("Title.TLabel", foreground=ACCENT, font=("Bahnschrift", 29, "bold"))
    style.configure("Form.TFrame", background=PANEL)
    style.configure("Form.TLabel", background=PANEL, font=("Segoe UI", 10, "bold"))
    style.configure("FormMuted.TLabel", background=PANEL, foreground=MUTED)
    style.configure("Muted.TLabel", foreground=MUTED)
    style.configure("Credits.TLabel", foreground=MUTED, font=("Segoe UI", 9))
    style.configure("Success.TLabel", foreground="#abebc3")
    style.configure("Error.TLabel", foreground="#ffb4a8")
    style.configure("TButton", padding=(13, 8), background=PANEL, bordercolor=EDGE,
                    lightcolor=EDGE, darkcolor=EDGE, focuscolor=ACCENT)
    style.map("TButton", background=[("disabled", PANEL), ("active", PICKED)],
              foreground=[("disabled", MUTED)])
    style.configure("Build.TButton", background=ACCENT, foreground=FIELD, font=("Segoe UI", 10, "bold"),
                    bordercolor=ACCENT, lightcolor=ACCENT, darkcolor=ACCENT, focuscolor=FIELD)
    style.map("Build.TButton", background=[("disabled", PANEL), ("pressed", "#70b7e2"), ("active", "#b7e5ff")],
              foreground=[("disabled", MUTED)], bordercolor=[("disabled", EDGE)])
    style.configure("TEntry", fieldbackground=FIELD, foreground=TEXT, insertcolor=TEXT,
                    bordercolor=EDGE, lightcolor=EDGE, darkcolor=EDGE, padding=(7, 6))
    style.map("TEntry", bordercolor=[("focus", ACCENT)], foreground=[("disabled", MUTED)])
    style.configure("Module.TCheckbutton", padding=(0, 5), background=PANEL,
                    indicatorbackground=FIELD, indicatorforeground=TEXT, focuscolor=ACCENT)
    style.map("Module.TCheckbutton", background=[("selected", PICKED), ("active", PICKED)],
              indicatorbackground=[("selected", ACCENT)], indicatorforeground=[("selected", FIELD)],
              foreground=[("disabled", MUTED)])
    style.configure("TProgressbar", background=ACCENT, troughcolor=FIELD, bordercolor=BG,
                    lightcolor=ACCENT, darkcolor=ACCENT)


class Application:
    def __init__(self, root):
        self.root = root
        root.title("Digitakt II Modular+ · QoL")
        apply_style(root)
        self.stock = tk.StringVar()
        downloads = Path.home() / "Downloads"
        self.output = tk.StringVar(value=str(downloads) if downloads.is_dir() else "")
        self.qol = tk.BooleanVar(value=False)
        self.sample_editing = tk.BooleanVar(value=False)
        self.events = queue.Queue()
        self.busy = False
        self.last_output = None
        self.controls = []
        box = ttk.Frame(root, padding=(28, 23))
        box.pack(fill="both", expand=True)
        ttk.Label(box, text="D+  /  DIGITAKT II MODULAR+", style="Brand.TLabel").pack(anchor="w")
        ttk.Label(box, text="Digitakt II QoL", style="Title.TLabel").pack(anchor="w", pady=(3, 0))
        ttk.Label(box, text="OS 1.17   ·   18 on-device options   ·   v1.0.0", style="Muted.TLabel").pack(
            anchor="w", pady=(0, 17))
        form = ttk.Frame(box, style="Form.TFrame", padding=(17, 13))
        form.pack(fill="x")
        for label, variable, choose in (("Stock OS 1.17", self.stock, self.choose_stock),
                                       ("Output folder", self.output, self.choose_output)):
            ttk.Label(form, text=label, style="Form.TLabel").pack(anchor="w")
            row = ttk.Frame(form, style="Form.TFrame")
            row.pack(fill="x", pady=(3, 9))
            entry = ttk.Entry(row, textvariable=variable)
            entry.pack(side="left", fill="x", expand=True)
            browse = ttk.Button(row, text="Browse…", width=11, command=choose)
            browse.pack(side="left", padx=(8, 0))
            self.controls.extend((entry, browse))
        choices = ttk.Frame(form, style="Form.TFrame")
        choices.pack(fill="x", pady=(4, 0))
        choices.columnconfigure((0, 1), weight=1, uniform="edition")
        for column, (label, description, state) in enumerate((
            ("QoL", "18 options for colors, safe paste, page activity and more.", self.qol),
            ("Sample Editing", "Universal Zoom, SmartSlice, SampleLAB and CFADE.", self.sample_editing),
        )):
            option = ttk.Frame(choices, style="Form.TFrame")
            option.grid(row=0, column=column, sticky="nsew", padx=(0, 8))
            checkbox = ttk.Checkbutton(option, text=label, variable=state, style="Module.TCheckbutton")
            checkbox.pack(anchor="w")
            ttk.Label(option, text=description, wraplength=250, style="FormMuted.TLabel").pack(anchor="w")
            self.controls.append(checkbox)
        actions = ttk.Frame(box)
        actions.pack(fill="x", pady=(16, 11))
        self.build_button = ttk.Button(actions, text="Build", width=13, command=self.start, style="Build.TButton")
        self.build_button.pack(side="left")
        self.open_button = ttk.Button(actions, text="Open Output Folder", command=self.open_output, state="disabled")
        self.open_button.pack(side="left", padx=(10, 0))
        self.progress = ttk.Progressbar(actions, mode="indeterminate", length=120)
        self.status = tk.StringVar(value="Choose the official Digitakt II OS 1.17 .syx file.")
        self.status_label = ttk.Label(box, textvariable=self.status, justify="left", wraplength=625,
                                      style="Muted.TLabel")
        self.status_label.pack(anchor="w", pady=(0, 10))
        ttk.Label(box, text="Modified work derived from DigiKit\ndigikit by Em D - https://github.com/ElekLabs/digikit",
                  justify="left", style="Credits.TLabel").pack(anchor="w", side="bottom")
        root.update_idletasks()
        min_width = max(700, root.winfo_reqwidth())
        min_height = root.winfo_reqheight() + self.status_label.winfo_reqheight()
        root.minsize(min_width, min_height)
        root.geometry(f"{min_width}x{min_height}")
        self.stock.trace_add("write", self.refresh_build)
        self.output.trace_add("write", self.refresh_build)
        self.qol.trace_add("write", self.refresh_build)
        self.sample_editing.trace_add("write", self.refresh_build)
        self.refresh_build()
        root.protocol("WM_DELETE_WINDOW", self.close)
        root.after(100, self.poll)

    def selected_edition(self):
        return EDITION_CHOICES.get((self.qol.get(), self.sample_editing.get()))

    def choose_stock(self):
        name = filedialog.askopenfilename(parent=self.root, title="Choose official Digitakt II OS 1.17",
                                          filetypes=[("Firmware", "*.syx")])
        if name:
            self.stock.set(name)

    def choose_output(self):
        name = filedialog.askdirectory(parent=self.root, title="Choose output folder",
                                       initialdir=self.output.get() or None, mustexist=True)
        if name:
            self.output.set(name)

    def refresh_build(self, *_):
        edition = self.selected_edition()
        ready = not self.busy and edition and self.stock.get().strip() and self.output.get().strip()
        self.build_button.configure(state="normal" if ready else "disabled")
        prompt = "Select QoL, Sample Editing, or both."
        if not self.busy and not edition:
            self.status_label.configure(style="Muted.TLabel")
            self.status.set(prompt)
        elif self.status.get() == prompt:
            self.status.set("Choose the stock file and output folder.")

    def start(self):
        if self.busy:
            return
        stock = self.stock.get().strip()
        destination = self.output.get().strip()
        edition = self.selected_edition()
        if not stock or not destination or edition is None:
            return
        folder = Path(destination).expanduser()
        if not folder.is_dir():
            messagebox.showerror("Output folder", "Choose an existing output folder.", parent=self.root)
            return
        stem = FIRMWARE_NAMES[edition]
        output = folder / f"{stem}.syx"
        number = 2
        while os.path.lexists(output) or os.path.lexists(output.with_suffix(".json")):
            output = folder / f"{stem}-{number}.syx"
            number += 1
        self.busy = True
        self.refresh_build()
        self.open_button.state(["disabled"])
        for control in self.controls:
            control.state(["disabled"])
        self.progress.pack(side="left", padx=(14, 0))
        self.progress.start(16)
        self.status_label.configure(style="Muted.TLabel")
        self.status.set("Building and verifying the firmware…")

        def worker():
            try:
                receipt = build_release(stock, output, edition)
                self.events.put((output, f"Verified and saved · {output.name}\nSHA-256 {receipt['output_sha256']}"))
            except Exception as error:
                self.events.put((None, str(error)))

        threading.Thread(target=worker, daemon=True).start()

    def poll(self):
        try:
            output, message = self.events.get_nowait()
        except queue.Empty:
            pass
        else:
            self.busy = False
            self.refresh_build()
            for control in self.controls:
                control.state(["!disabled"])
            self.progress.stop()
            self.progress.pack_forget()
            if output is not None:
                self.last_output = output
            if self.last_output is not None:
                self.open_button.state(["!disabled"])
            self.status_label.configure(style="Success.TLabel" if output is not None else "Error.TLabel")
            self.status.set(message if output is not None else "Build stopped. " + message)
        self.root.after(100, self.poll)

    def open_output(self):
        if self.last_output is not None:
            try:
                if sys.platform == "darwin":
                    subprocess.run(["/usr/bin/open", str(self.last_output.parent)], check=True)
                else:
                    os.startfile(self.last_output.parent)
            except (OSError, subprocess.CalledProcessError) as error:
                messagebox.showerror("Open Output Folder", str(error), parent=self.root)

    def close(self):
        if self.busy:
            messagebox.showinfo("Build in progress", "Please wait for the builder to finish the file.")
        else:
            self.root.destroy()


def main():
    if sys.platform == "darwin" and sys.argv[1:] == ["--macos-smoke"]:
        root = tk.Tk()
        try:
            app = Application(root)
            root.update()
            if app.selected_edition() is not None:
                raise RuntimeError("The builder options should start unchecked.")
            sample.checked_resources()
        finally:
            root.destroy()
        return 0
    if len(sys.argv) == 1:
        root = tk.Tk()
        Application(root)
        root.mainloop()
        return 0
    parser = argparse.ArgumentParser(description="Build Digitakt II QoL from exact stock OS 1.17.")
    parser.add_argument("--build", metavar="STOCK.syx", type=Path, required=True)
    parser.add_argument("--output", metavar="NEW.syx", type=Path, required=True)
    parser.add_argument("--edition", choices=EDITIONS, default="qol")
    parser.add_argument("--report", metavar="NEW.json", type=Path)
    args = parser.parse_args()
    try:
        result = build_release(args.build, args.output, args.edition, args.report)
        code = 0
    except (sample.BuildError, OSError, ValueError) as error:
        result = {"status": "rejected", "error": str(error)}
        code = 1
    if sys.stdout is not None:
        sys.stdout.write(canonical(result).decode("utf-8"))
    return code


if __name__ == "__main__":
    raise SystemExit(main())
