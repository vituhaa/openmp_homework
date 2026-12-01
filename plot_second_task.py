#!/usr/bin/env python3

import numpy as np 
import matplotlib.pyplot as plt 

points = np.loadtxt("build/output.txt")

x, y = points[:, 0], points[:, 1]
plt.scatter(x, y, s=20, color="#333")

plt.axis("equal")
plt.grid(True, linestyle=":")
plt.title(f"Точек: {len(points)}")

plt.show()
