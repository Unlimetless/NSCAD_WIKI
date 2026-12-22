# Reproduce: ga-angle-clip-offset

Evidence sets:

- gaco_b1_extra
- gaco_b1_matrix
- gaco_b2_fix
- gaco_b2_matrix
- gaco_ci
- gaco_ci2
- gaco_ci3
- gaco_ci4
- gaco_ci5
- gaco_ci6
- gaco_ci7
- gaco_ci8
- gaco_cs
- gaco_les
- gaco_om_drv
- gaco_sib
- gaco_ci_na
- gaco_cs_clip
- gaco_cs_ext
- gaco_cs_na
- gaco_cs_oe
- gaco_les_na
- gaco_om_f01
- gaco_om_f02
- gaco_om_f03
- gaco_om_f04
- gaco_om_f05
- gaco_om_f06

Probe command: python3 scripts/run_probe.py --driver <file.cpp> --evidence-dir <dir>
Oracle command: python3 scripts/ref_oracle.py --spec <file.json> --evidence-dir <dir>
