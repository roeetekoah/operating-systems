"""Regenerate the figure from the historical run (requires matplotlib)."""
import csv
from pathlib import Path

import matplotlib.pyplot as plt

directory = Path(__file__).resolve().parent
with (directory / "data" / "i5-8500.csv").open() as stream:
    samples = list(csv.DictReader(stream))
sizes = [int(row["bytes"]) for row in samples]
fig, ax = plt.subplots(figsize=(8.6, 4.4), layout="constrained")
for column, label, color in [
    ("random_ns", "Pseudorandom", "#176b67"),
    ("sequential_ns", "Sequential", "#ad5b2e"),
]:
    ax.plot(sizes, [float(row[column]) for row in samples],
            label=label, color=color, linewidth=1.8)
for size, label in [(32 * 1024, "L1d"), (256 * 1024, "L2"), (9 * 1024**2, "L3")]:
    ax.axvline(size, linewidth=0.8, linestyle=":", color="#70807a")
    ax.text(size, 0.95, " " + label, transform=ax.get_xaxis_transform(),
            va="top", color="#475752", fontsize=9)
ax.set(xscale="log", yscale="log", xlabel="Working set (bytes)",
       ylabel="Time per iteration above baseline (ns)",
       title="Sequential and pseudorandom memory access on an Intel Core i5-8500")
ax.spines[["top", "right"]].set_visible(False)
ax.legend(loc="upper left", frameon=False)
fig.savefig(directory / "data" / "i5-8500.png", dpi=150)
