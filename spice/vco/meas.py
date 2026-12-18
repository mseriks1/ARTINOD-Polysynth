"""Summarises a run: saw range, reset pulse width and period after the first millisecond."""
import sys
import numpy as np
t, s, c = np.loadtxt(sys.argv[1]).T
w = t > 1e-3
t, s, c = t[w], s[w], c[w]
hi = (c > 0).astype(int)
e = np.diff(hi)
r = np.where(e == 1)[0]
f = np.where(e == -1)[0]
pw = [(t[f[f > a][0]] - t[a]) * 1e6 for a in r[:3] if (f > a).any()]
per = np.diff(t[r]) * 1e6
print(f"saw {s.min():.2f}..{s.max():.2f} V, reset pulse {np.round(pw, 2)} us, period {np.round(per[:3], 2)} us")
