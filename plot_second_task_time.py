import pandas as pd
import numpy as np
import matplotlib.pyplot as plt

df = pd.read_csv("exp_results_second.csv", header=None, names=["n", "threads", "time"])

seq = df[df.threads == 1].set_index("n")["time"]
df["speedup"] = df["n"].map(seq) / df["time"]
df["efficiency"] = df["speedup"] / df["threads"]

n_values = sorted(df.n.unique())
colors = plt.cm.viridis(np.linspace(0, 1, len(n_values)))

# время выполнения
plt.figure(figsize=(8, 5))
for n, c in zip(n_values, colors):
    sub = df[df.n == n].sort_values("threads")
    plt.plot(sub.threads, sub.time, "o-", color=c, label=f"n={n}")
plt.xscale("log")
plt.yscale("log")
plt.xlabel("Число потоков t")
plt.ylabel("Время T, с")
plt.title("Время выполнения")
plt.grid(True, which="both", alpha=0.3)
plt.legend()
plt.tight_layout()
plt.savefig("time_second.png", dpi=150)


# ускорение относительно t=1
n_values = sorted(df.n.unique())
fig, axes = plt.subplots(2, 3, figsize=(15, 9), sharey=True) # 2x3 сетка
axes = axes.flatten()

for i, n in enumerate(n_values):
    ax = axes[i]
    sub = df[df.n == n].sort_values("threads")
    
    ax.plot(sub.threads, sub.speedup, "o-", color="tab:blue", markersize=8, linewidth=2, label="Параллельная версия")
    
    ax.axhline(1.0, color="tab:red", linestyle="--", linewidth=1.5, label="Последовательная (S=1)")
    
    ax.set_ylim(0, max(6, df.speedup.max() + 1)) 
    
    ax.set_xscale("log")
    ax.set_title(f"n = {n}", fontsize=12)
    ax.grid(True, which="major", alpha=0.5)
    ax.set_xlabel("Число потоков t")
    
    if i == 0:
        ax.set_ylabel("Ускорение S = T₁/Tₜ")
        ax.legend(loc="upper left", framealpha=0.9)

for j in range(len(n_values), 6):
    axes[j].set_visible(False)

plt.tight_layout()
plt.savefig("speedup_second.png", dpi=150)


# эффективность
plt.figure(figsize=(8, 5))
for n, c in zip(n_values, colors):
    sub = df[df.n == n].sort_values("threads")
    plt.plot(sub.threads, sub.efficiency, "o-", color=c, label=f"n={n}")

plt.axhline(1.0, color="k", ls="--", label="идеал E=1")
plt.xscale("log")
plt.xlabel("Число потоков t")
plt.ylabel("Эффективность E = S/t")
plt.title("Эффективность")
plt.ylim(0, 1.1)
plt.grid(True, which="both", alpha=0.3)
plt.legend()
plt.tight_layout()
plt.savefig("efficiency_second.png", dpi=150)

