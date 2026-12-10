"""Turn the benchmark CSVs into the graphs for the demo.

Usage (from the repo root, after running both benchmarks):
    python plots/plot_results.py
Needs: pip install pandas matplotlib
"""
import pandas as pd
import matplotlib.pyplot as plt

NAMES = {"rr": "Round-robin array", "heap": "Binary heap", "wheel": "Timing wheel"}

# 1) Time per event vs N (log x). The wheel should stay flat; the heap climbs like log N;
#    round-robin climbs like N.
df = pd.read_csv("benchmarks/results/scheduler.csv")
avg = df.groupby(["impl", "N"])["ns_per_event"].mean().reset_index()
plt.figure(figsize=(7, 4.5))
for impl in ["rr", "heap", "wheel"]:
    g = avg[avg["impl"] == impl]
    if len(g):
        plt.plot(g["N"], g["ns_per_event"], marker="o", label=NAMES[impl])
plt.xscale("log"); plt.yscale("log")
plt.xlabel("Items watched (N)"); plt.ylabel("Time per check event (ns, log scale)")
plt.title("Scheduler cost as N grows"); plt.legend(); plt.grid(True, which="both", alpha=0.3)
plt.tight_layout(); plt.savefig("plots/scheduler_runtime.png", dpi=150); plt.close()

# 2) Memory per item for heap vs wheel
mem = df.groupby(["impl", "N"])["bytes"].mean().reset_index()
plt.figure(figsize=(7, 4.5))
for impl in ["heap", "wheel"]:
    g = mem[mem["impl"] == impl]
    plt.plot(g["N"], g["bytes"] / g["N"], marker="o", label=NAMES[impl])
plt.xscale("log"); plt.xlabel("Items watched (N)"); plt.ylabel("Bytes per item")
plt.title("Scheduler memory per item"); plt.legend(); plt.grid(True, alpha=0.3)
plt.tight_layout(); plt.savefig("plots/scheduler_memory.png", dpi=150); plt.close()

# 3) Bloom filter: measured vs formula false-positive rate as memory grows, hash set for scale
b = pd.read_csv("benchmarks/results/bloom.csv").sort_values("bloom_bytes")
fig, ax = plt.subplots(figsize=(7, 4.5))
ax.plot(b["bloom_bytes"] / 1024, b["measured_fp"], marker="o", label="Bloom filter (measured)")
ax.plot(b["bloom_bytes"] / 1024, b["expected_fp"], linestyle="--", label="Formula (1 - e^(-kn/m))^k")
ax.axvline(b["hashset_bytes"].iloc[0] / 1024, color="gray", linestyle=":",
           label="Hash set memory (0% false positives)")
ax.set_xscale("log"); ax.set_yscale("log")
ax.set_xlabel("Memory (KB, log scale)"); ax.set_ylabel("False-positive rate (log scale)")
ax.set_title("Bloom filter: false positives vs memory (n = 100,000)")
ax.legend(); ax.grid(True, which="both", alpha=0.3)
plt.tight_layout(); plt.savefig("plots/bloom_fp.png", dpi=150); plt.close()

print("saved plots/scheduler_runtime.png, plots/scheduler_memory.png, plots/bloom_fp.png")
