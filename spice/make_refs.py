#!/usr/bin/env python3
"""Runs the VCF AC sweeps in ngspice and writes tests/data/vcf_ac_spice.csv."""
import os, subprocess, tempfile
import numpy as np

here = os.path.dirname(os.path.abspath(__file__))
out = os.path.join(here, '..', 'tests', 'data', 'vcf_ac_spice.csv')
rows = []
for k in ['0', '1', '2', '3', '3.8']:
    with tempfile.TemporaryDirectory() as tmp:
        data = os.path.join(tmp, 'ac.txt')
        cir = os.path.join(tmp, 'run.cir')
        with open(cir, 'w') as f:
            f.write(f'.include {os.path.join(here, "vcf.cir")}\n.param kres={k}\n.control\n'
                    f'ac dec 40 5 40k\nwrdata {data} vm(o4)\nquit\n.endc\n.end\n')
        subprocess.run(['ngspice', '-b', cir], check=True, capture_output=True)
        d = np.loadtxt(data)
    for F in [50, 200, 500, 800, 1000, 1200, 2000, 5000]:
        rows.append((float(k), F, 20 * np.log10(np.interp(F, d[:, 0], d[:, 1]))))
with open(out, 'w') as f:
    f.write('# ngspice 42, spice/vcf.cir, fc=1000 Hz per stage, |V(o4)/V(in)| in dB\n')
    for r in rows:
        f.write('%.1f,%d,%.3f\n' % r)
print('wrote', out)
