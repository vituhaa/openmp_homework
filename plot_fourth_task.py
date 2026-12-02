import pandas as pd
import numpy as np
import matplotlib.pyplot as plt

with open("exp_results_fourth.csv", "r", encoding="utf-8") as f:
    first_line = f.readline()

if ";" in first_line:
    rows = []
    with open("exp_results_fourth.csv", "r", encoding="utf-8") as f:
        for line in f:
            if "=" not in line:
                continue
            item = {}
            for part in line.strip().split(";"):
                if "=" in part:
                    k, v = part.strip().split("=")
                    item[k.strip()] = float(v.strip())
            rows.append(item)
    df = pd.DataFrame(rows)
else:
    df = pd.read_csv("exp_results_fourth.csv")

base_df = df[
    (np.isclose(df["S0"], 100.0)) &
    (np.isclose(df["K"], 100.0)) &
    (np.isclose(df["T"], 1.0)) &
    (np.isclose(df["r"], 0.05)) &
    (np.isclose(df["sigma"], 0.2))
].copy()

seq_mcg = base_df[base_df["threads"] == 1].set_index("n")["time_mcg"]
seq_sob = base_df[base_df["threads"] == 1].set_index("n")["time_sobol"]

base_df["speedup_mcg"] = base_df["n"].map(seq_mcg) / base_df["time_mcg"]
base_df["efficiency_mcg"] = base_df["speedup_mcg"] / base_df["threads"]

base_df["speedup_sobol"] = base_df["n"].map(seq_sob) / base_df["time_sobol"]
base_df["efficiency_sobol"] = base_df["speedup_sobol"] / base_df["threads"]

n_values = sorted(base_df["n"].unique())
colors = plt.cm.viridis(np.linspace(0, 1, len(n_values)))

fig, axes = plt.subplots(1, 2, figsize=(14, 5), sharey=True)
for n, c in zip(n_values, colors):
    sub = base_df[base_df["n"] == n].sort_values("threads")
    axes[0].plot(sub["threads"], sub["time_mcg"], "o-", color=c, label=f"n={int(n)}")
    axes[1].plot(sub["threads"], sub["time_sobol"], "o-", color=c, label=f"n={int(n)}")

for ax, title in zip(axes, ["MCG59 (псевдослучайный)", "Генератор Соболя (квазислучайный)"]):
    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.set_xlabel("Число потоков t")
    ax.set_title(f"Время выполнения: {title}")
    ax.grid(True, which="both", alpha=0.3)
    ax.legend()

axes[0].set_ylabel("Время T, с")
plt.tight_layout()
plt.savefig("time_fourth.png", dpi=150)

def plot_speedup_grid(col_name, title_prefix, filename):
    fig, axes = plt.subplots(2, 3, figsize=(15, 9), sharey=True)
    axes = axes.flatten()
    max_s = max(6, base_df[col_name].max() + 1)

    for i, n in enumerate(n_values[:6]):
        ax = axes[i]
        sub = base_df[base_df["n"] == n].sort_values("threads")
        ax.plot(sub["threads"], sub[col_name], "o-", color="tab:blue", markersize=8, linewidth=2, label="Параллельная версия")
        ax.axhline(1.0, color="tab:red", linestyle="--", linewidth=1.5, label="Последовательная (S=1)")
        ax.set_ylim(0, max_s)
        ax.set_xscale("log")
        ax.set_title(f"{title_prefix}: n = {int(n)}", fontsize=11)
        ax.grid(True, which="major", alpha=0.5)
        ax.set_xlabel("Число потоков t")
        if i % 3 == 0:
            ax.set_ylabel("Ускорение S = T₁/Tₜ")
        if i == 0:
            ax.legend(loc="upper left", framealpha=0.9)

    for j in range(len(n_values), 6):
        axes[j].set_visible(False)

    plt.tight_layout()
    plt.savefig(filename, dpi=150)

plot_speedup_grid("speedup_mcg", "MCG59", "speedup_mcg59.png")
plot_speedup_grid("speedup_sobol", "Соболь", "speedup_sobol.png")


fig, axes = plt.subplots(1, 2, figsize=(14, 5), sharey=True)
for n, c in zip(n_values, colors):
    sub = base_df[base_df["n"] == n].sort_values("threads")
    axes[0].plot(sub["threads"], sub["efficiency_mcg"], "o-", color=c, label=f"n={int(n)}")
    axes[1].plot(sub["threads"], sub["efficiency_sobol"], "o-", color=c, label=f"n={int(n)}")

for ax, title in zip(axes, ["MCG59", "Генератор Соболя"]):
    ax.axhline(1.0, color="k", ls="--", label="идеал E=1")
    ax.set_xscale("log")
    ax.set_xlabel("Число потоков t")
    ax.set_title(f"Эффективность: {title}")
    ax.set_ylim(0, 1.15)
    ax.grid(True, which="both", alpha=0.3)
    ax.legend()

axes[0].set_ylabel("Эффективность E = S/t")
plt.tight_layout()
plt.savefig("efficiency_fourth.png", dpi=150)

acc_df = base_df[base_df["threads"] == 4].sort_values("n")
if acc_df.empty:
    acc_df = base_df[base_df["threads"] == base_df["threads"].min()].sort_values("n")

plt.figure(figsize=(8, 5))
plt.plot(acc_df["n"], acc_df["err_mcg"], "o-", color="tab:orange", linewidth=2, label="MCG59 |C - C_est|")
plt.plot(acc_df["n"], acc_df["err_sobol"], "s-", color="tab:green", linewidth=2, label="Соболь |C - C_est|")
plt.xscale("log")
plt.yscale("log")
plt.xlabel("Число итераций N")
plt.ylabel("Абсолютная погрешность |C - C_est|")
plt.title("Сравнение точности методов Монте-Карло с формулой Блэка–Шоулса")
plt.grid(True, which="both", alpha=0.3)
plt.legend()
plt.tight_layout()
plt.savefig("accuracy_fourth.png", dpi=150)
