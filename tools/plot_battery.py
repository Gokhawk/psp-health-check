#!/usr/bin/env python3
# PSP Health Check battery.csv to PNG plot converter

import csv
import math
import sys
from pathlib import Path
import matplotlib.pyplot as plt

MIN_SECONDS = 600 # the PSP reports whole mAh: shorter measurements say little
MAX_GAP = 60 # a line comes every 10 seconds: after a longer gap the load in between is unknown

def read_battery_runs(csv_path):
    with open(csv_path, encoding="utf-8-sig", errors="replace", newline="") as f:
        lines = [line for line in f if line.strip() and not line.lstrip().startswith("#")]
    if len(lines) < 2:
        sys.exit("CSV file doesn't have any data.")
    runs={}
    for row in csv.DictReader(lines):
        try:
            run_id = int(row["run"])
            entry = {
                "seconds": float(row["seconds"]),
                "load": row["load"].strip().lower(),
                "percent": int(float(row["percent"])),
                "mV": int(float(row["millivolts"])),
                "temp": int(float(row["celsius"])),
                "remaining": int(float(row["remaining_mah"])),
                "full": int(float(row["full_mah"])),
                "plugged": int(float(row["plugged_in"])),
                "charging": int(float(row["charging"])),
                "fps": float(row["pictures_per_second"]),

            }
        except(KeyError, TypeError, ValueError, AttributeError, OverflowError):
            continue
        if not (math.isfinite(entry["seconds"]) and math.isfinite(entry["fps"])):
            continue
        runs.setdefault(run_id, []).append(entry)
    return runs

def calculate_battery_life(rows, mode):
    total_seconds = 0.0
    total_mah = 0
    first = None
    last = None
    full_values = []

    for r in rows:
        on_battery = r["plugged"] == 0 and r["charging"] == 0
        if r["load"] == mode and on_battery:
            if r["full"] > 0:
                full_values.append(r["full"])
            if r["remaining"] <= 0:
                continue # skip if the remaining capacity cannot be read.
            if last and not 0 <= r["seconds"] - last["seconds"] <= MAX_GAP:
                if last["seconds"] > first["seconds"]:
                    total_seconds += last["seconds"] - first["seconds"]
                    total_mah += first["remaining"] - last["remaining"]
                first = None
            if first is None:
                first = r
            last = r
        else:
            if first and last and last["seconds"] > first["seconds"]:
                total_seconds += last["seconds"] - first["seconds"]
                total_mah += first["remaining"] - last["remaining"]
            first = last = None
    if first and last and last["seconds"] > first["seconds"]:
        total_seconds += last["seconds"] - first["seconds"]
        total_mah += first["remaining"] - last["remaining"]
    if total_seconds < MIN_SECONDS or total_mah <= 0:
        return None

    mah_per_hour = total_mah / (total_seconds /3600.0)
    full_values.sort()
    full_mah = full_values[len(full_values) // 2] if full_values else 0
    hours = full_mah / mah_per_hour if full_mah > 0 else 0.0

    return total_seconds, total_mah, mah_per_hour, full_mah, hours

def shade(ax, rows, cond, color, label):
    start = None
    previous = None
    labeled = None

    for r in rows:
        t = r["seconds"] / 60.0
        if cond(r):
            if start is None:
                start = t
            previous = t
        elif start is not None:
            if previous > start:
                ax.axvspan(start, previous, color=color, alpha=0.1, label=None if labeled else label)
                labeled = True
            start = previous = None
    if start is not None and previous > start:
        ax.axvspan(start, previous, color=color, alpha=0.1, label=None if labeled else label)

def format_hours_minutes(hours):
    if hours <= 0:
        return "unknown"
    minutes = round(hours * 60)
    return f"~{minutes // 60} h {minutes % 60:02d} min"

def plot_run(run_id, rows, out_path, show=False):
    duration_minutes = (rows[-1]["seconds"] - rows[0]["seconds"]) / 60.0
    game_estimate = calculate_battery_life(rows, "game")
    light_estimate = calculate_battery_life(rows, "light")

    print(f"Run {run_id} ({len(rows)} lines, {duration_minutes:.1f} min):")
    for name, est in (("game", game_estimate), ("light", light_estimate)):
        if not est:
            continue
        seconds, dmah, rate, full_mah, hours = est
        full = f"full battery ({full_mah} mAh): {format_hours_minutes(hours)}" if hours > 0 else "full capacity unknown"
        print(f"  {name}: {seconds / 60:.1f} min, -{dmah} mAh, ~{rate:.1f} mAh/hr, {full}")
    # Filter negative battery values, X axis seconds/60 (min)
    voltage_points = [(r["seconds"] / 60.0, r["mV"] / 1000.0) for r in rows if r["mV"] > 0]
    percentage_points = [(r["seconds"] / 60.0, r["percent"]) for r in rows if 0 <= r["percent"] <= 100]
    mAh_points = [(r["seconds"] / 60.0, r["remaining"]) for r in rows if r["remaining"] > 0]
    temperature_points = [(r["seconds"] / 60.0, r["temp"]) for r in rows if 0 <= r["temp"] <= 120]
    fps_points = [(r["seconds"] / 60.0, r["fps"]) for r in rows if r["load"] == "game" and r["fps"] > 0]

    fig, (ax1, ax2, ax3) = plt.subplots(
        3, 1, figsize=(10, 7.5), sharex=True, gridspec_kw={"height_ratios": [2.2, 1.8, 1.4]}
    )
    for ax in (ax1, ax2, ax3):
        shade(ax, rows, lambda r: r["load"] == "game", "tab:orange", "Game Load")
        shade(ax, rows, lambda r: r["plugged"] or r["charging"], "tab:green", "Charge")
        ax.grid(True, linestyle="--", alpha=0.35)

    # 1) Voltage and percent
    if voltage_points:
        x, y = zip(*voltage_points)
        ax1.plot(x, y, color="tab:blue", label="Voltage (V)")
        ax1.set_ylabel("Voltage (V)", color="tab:blue")
    h2, l2 = [], []
    if percentage_points:
        ax1_r = ax1.twinx()
        x, y = zip(*percentage_points)
        ax1_r.plot(x, y, color="tab:orange", linestyle="--", label="Percentage (%)")
        ax1_r.set_ylabel("Percentage (%)", color="tab:orange")
        ax1_r.set_ylim(-2, 105)
        h2, l2 = ax1_r.get_legend_handles_labels()
    h1, l1 = ax1.get_legend_handles_labels()
    ax1.legend(h1 + h2, l1 + l2, loc="best", fontsize=8.5)
    # 2) Remaining capacity
    if mAh_points:
        x, y = zip(*mAh_points)
        ax2.plot(x, y, color="tab:purple", label="Remaining (mAh)")
        ax2.set_ylabel("Remaining (mAh)", color="tab:purple")
        ax2.legend(loc="best", fontsize=8.5)
    # 3) Temperature and FPS
    if temperature_points:
        x, y = zip(*temperature_points)
        ax3.plot(x, y, color="tab:red", label="Temperature (C)")
        ax3.set_ylabel("Temperature (C)", color="tab:red")
    hf, lf = [], []
    if fps_points:
        ax3_r = ax3.twinx() if temperature_points else ax3
        x, y = zip(*fps_points)
        ax3_r.plot(x, y, color="tab:cyan", label="FPS")
        ax3_r.set_ylabel("FPS", color="tab:cyan")
        if ax3_r is not ax3:
            hf, lf = ax3_r.get_legend_handles_labels()
    ht, lt = ax3.get_legend_handles_labels()
    if ht or hf:
        ax3.legend(ht + hf, lt + lf, loc="best", fontsize=8.5)
    ax3.set_xlabel("Time (min)")

    title = f"PSP Battery - Run {run_id} ({duration_minutes:.1f} min)"
    if game_estimate:
        title += f" | Game load: ~{game_estimate[2]:.0f} mAh/hr ({format_hours_minutes(game_estimate[4])})"
    elif light_estimate:
        title += f" | Battery page: ~{light_estimate[2]:.0f} mAh/hr ({format_hours_minutes(light_estimate[4])})"
    ax1.set_title(title, fontsize=10)
    fig.tight_layout()

    if show:
        plt.show()
    else:
        fig.savefig(out_path, dpi=150)
        print(f"Plot Path: {out_path}")
    plt.close(fig)

def main():
    if len(sys.argv) < 2:
        sys.exit(f"Usage: python3 {sys.argv[0]} battery.csv [--show]")
    csv_path = Path(sys.argv[1])
    show = "--show" in sys.argv[2:]
    if not show:
        plt.switch_backend("Agg")
    try:
        runs = read_battery_runs(csv_path)
    except OSError as e:
        sys.exit(f"Cannot read {csv_path}: {e.strerror}")
    if not runs:
        sys.exit("No valid measurements found in the CSV file.")
    for run_id in sorted(runs):
        out_path = csv_path.with_name(f"{csv_path.stem}_run{run_id}.png")
        plot_run(run_id, runs[run_id], out_path, show=show)

if __name__ == "__main__":
    main()
