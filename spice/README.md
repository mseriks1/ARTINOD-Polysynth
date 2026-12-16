# SPICE references

Netlists of voice-board stages, built from the service manual schematic (module board, p. 12),
with the component values listed in `docs/circuits/voice-board.md`. OTA cells are ideal
differential pairs (`I = Iabc * tanh(Vd / 2Vt)`), buffers are ideal.

- `vcf.cir`: HPF output -> IR3109 four stages -> pin 15, with the IC25A resonance OTA and the
  bass-compensation branch.
- `make_refs.py`: AC sweeps at resonance loop gain 0, 1, 2, 3 and 3.8 into `tests/data`.

`tests/data/vcf_ac_spice.csv` holds the sweep results that `tests/CircuitTests.cpp` compares
the DSP model against. Regenerate with ngspice 42 (`apt install ngspice`): `python3 spice/make_refs.py`.
