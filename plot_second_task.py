#!/usr/bin/env python3
import numpy as np
import matplotlib.pyplot as plt

all_points = np.loadtxt("build/output.txt", ndmin=2)
all_x, all_y = all_points[:, 0], all_points[:, 1]

hull_raw = np.loadtxt("build/hull.txt", ndmin=2)
hx, hy = hull_raw[:, 0], hull_raw[:, 1]

poly_x = np.append(hx, hx[0])
poly_y = np.append(hy, hy[0])

fig, ax = plt.subplots(figsize=(8, 6))

ax.scatter(all_x, all_y, s=10, color="#888", label=f"Все точки ({len(all_x)})", zorder=1)
ax.scatter(hx, hy, s=40, color="red", label=f"Вершины оболочки ({len(hx)})", zorder=3)

ax.fill(poly_x, poly_y, color="skyblue", alpha=0.3, zorder=0)
ax.plot(poly_x, poly_y, color="red", linewidth=2, label="Выпуклая оболочка", zorder=2)

ax.set_aspect("equal")
ax.grid(True, linestyle=":")
ax.set_title(f"Точек: {len(all_x)}  |  Вершин оболочки: {len(hx)}")
ax.legend()
plt.tight_layout()
plt.show()
