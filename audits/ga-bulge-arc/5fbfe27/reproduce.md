# Reproduce: ga-bulge-arc

Evidence sets:

- gba_b1_matrix
- gba_b2_matrix
- gba_b3_matrix
- gba_b4_matrix
- gba_b5_matrix-2
- gba_b5_matrix
- gba_ci
- gba_cs
- gba_cs2
- gba_les
- gba_om_area
- gba_om_area2
- gba_om_core
- gba_sib
- gba_b2_oracle
- gba_om_oracle
- gba_om_ref
- gba_sib_oracle

Probe command: python3 scripts/run_probe.py --driver <file.cpp> --evidence-dir <dir>
Oracle command: python3 scripts/ref_oracle.py --spec <file.json> --evidence-dir <dir>
