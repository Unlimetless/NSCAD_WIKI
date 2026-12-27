# Reproduce: ga-tessellate-curves

Evidence sets:

- gtc_b1_link2
- gtc_b1_matrix
- gtc_b2_matrix
- gtc_b2_matrix2
- gtc_b3_matrix
- gtc_b4_matrix
- gtc_b5_matrix
- gtc_b6_matrix
- gtc_ci
- gtc_cs
- gtc_cs2
- gtc_helpers
- gtc_les
- gtc_om_core
- gtc_om_env
- gtc_sib
- gtc_sib_nan
- gtc_om_env
- gtc_om_meas
- gtc_om_oracle
- gtc_sib_oracle

Probe command: python3 scripts/run_probe.py --driver <file.cpp> --evidence-dir <dir>
Oracle command: python3 scripts/ref_oracle.py --spec <file.json> --evidence-dir <dir>
