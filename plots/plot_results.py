"""Turn benchmark CSVs into the graphs for the demo.
Usage (from repo root):  python plots/plot_results.py
Needs: pip install pandas matplotlib
"""
import pandas as pd
import matplotlib.pyplot as plt

# Runtime vs N (log-log), one line per scheduler
df = pd.read_csv("benchmarks/results/scheduler.csv")
avg = df.groupby(["impl", "N"])["ms"].mean().reset_index()
for impl, g in avg.groupby("impl"):
    plt.plot(g["N"], g["ms"], marker="o", label=impl)
plt.xscale("log"); plt.yscale("log")
plt.xlabel("Items watched (N)"); plt.ylabel("Time (ms)")
plt.title("Scheduler runtime vs N"); plt.legend(); plt.grid(True, which="both", alpha=0.3)
plt.savefig("plots/scheduler_runtime.png", dpi=150); plt.clf()

# Bloom filter: measured vs expected false-positive rate
b = pd.read_csv("benchmarks/results/bloom.csv")
plt.plot(b["bloom_bytes"] / 1024, b["measured_fp"], marker="o", label="measured")
plt.plot(b["bloom_bytes"] / 1024, b["expected_fp"], linestyle="--", label="formula")
plt.xlabel("Bloom filter size (KB)"); plt.ylabel("False-positive rate")
plt.title("Bloom filter: FP rate vs memory"); plt.legend(); plt.grid(True, alpha=0.3)
plt.savefig("plots/bloom_fp.png", dpi=150)
print("saved plots/scheduler_runtime.png and plots/bloom_fp.png")
