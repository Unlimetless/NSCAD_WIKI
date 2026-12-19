# Reproduce: ga-distance-intersect

Evidence sets:

- ga_b1_f03_scale
- ga_b1_matrix
- ga_b2_matrix
- ga_b2_scale
- ga_b3_matrix
- ga_b3_scale
- ga_b4_matrix
- ga_b4_p3dmax
- ga_b4_scale
- ga_caller_impact
- ga_di_copy
- ga_di_copy2
- ga_di_copy3
- ga_di_helpers
- lessons_clamp
- lessons_unit
- om_probe
- sib_ga
- sib_ga2
- sib_ga3
- ga_b1_oracle
- ga_b1_oracle_tiny
- ga_b2_oracle
- ga_b2_oracle_dmax
- ga_b3_oracle
- ga_b3_ref
- ga_b4_ref
- ga_caller_impact
- ga_di_copy
- lessons_distance
- om_ref
- sib_ga
- sib_ga2

Probe command: python3 scripts/run_probe.py --driver <file.cpp> --evidence-dir <dir>
Oracle command: python3 scripts/ref_oracle.py --spec <file.json> --evidence-dir <dir>
