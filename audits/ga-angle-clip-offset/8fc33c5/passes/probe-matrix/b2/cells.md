# probe-matrix batch 2

Unit: ga-angle-clip-offset. Functions: extend_segment, offset_polygon_variable.
Probe: `python3 scripts/run_probe.py --driver /tmp/gaco_b2_matrix.cpp --evidence-dir audits/ga-angle-clip-offset/8fc33c5/evidence --name gaco_b2_fix`
The probe was IDENTICAL at -O0 and -O2.

| cell_id | status | contract | evidence |
| F05.p1.C1 | ACTIVE | CONTRACT=OK | EV:CELL F05.p1.C1 evidence/gaco_b2_fix |
| F05.p1.C2 | ACTIVE | CONTRACT=OK | EV:CELL F05.p1.C2 evidence/gaco_b2_fix |
| F05.p1.C3 | ACTIVE | CONTRACT=OK | EV:CELL F05.p1.C3 evidence/gaco_b2_fix |
| F05.p1.C4 | ACTIVE | CONTRACT=OK | EV:CELL F05.p1.C4 evidence/gaco_b2_fix |
| F05.p1.C5 | ACTIVE | CONTRACT=OK | EV:CELL F05.p1.C5 evidence/gaco_b2_fix |
| F05.p1.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:320 |
| F05.p1.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:320 |
| F05.p2.C1 | ACTIVE | CONTRACT=OK | EV:CELL F05.p2.C1 evidence/gaco_b2_fix |
| F05.p2.C2 | ACTIVE | CONTRACT=OK | EV:CELL F05.p2.C2 evidence/gaco_b2_fix |
| F05.p2.C3 | ACTIVE | CONTRACT=OK | EV:CELL F05.p2.C3 evidence/gaco_b2_fix |
| F05.p2.C4 | ACTIVE | CONTRACT=OK | EV:CELL F05.p2.C4 evidence/gaco_b2_fix |
| F05.p2.C5 | ACTIVE | CONTRACT=WRONG FINDING F-4 | EV:CELL F05.p2.C5 evidence/gaco_b2_fix EV:SOURCE nscad/include/nscad/geometry.hpp:512-513 EV:SOURCE nscad/src/geometry/Geometry.cpp:327-328 |
| F05.p2.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:320 |
| F05.p2.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:320 |
| F05.d1.C1 | ACTIVE | CONTRACT=OK | EV:CELL F05.d1.C1 evidence/gaco_b2_fix |
| F05.d1.C2 | ACTIVE | CONTRACT=OK | EV:CELL F05.d1.C2 evidence/gaco_b2_fix |
| F05.d1.C3 | ACTIVE | CONTRACT=OK | EV:CELL F05.d1.C3 evidence/gaco_b2_fix |
| F05.d1.C4 | ACTIVE | CONTRACT=OK | EV:CELL F05.d1.C4 evidence/gaco_b2_fix |
| F05.d1.C5 | ACTIVE | CONTRACT=OK | EV:CELL F05.d1.C5 evidence/gaco_b2_fix |
| F05.d1.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:320 |
| F05.d1.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:320 |
| F05.d2.C1 | ACTIVE | CONTRACT=OK | EV:CELL F05.d2.C1 evidence/gaco_b2_fix |
| F05.d2.C2 | ACTIVE | CONTRACT=OK | EV:CELL F05.d2.C2 evidence/gaco_b2_fix |
| F05.d2.C3 | ACTIVE | CONTRACT=OK | EV:CELL F05.d2.C3 evidence/gaco_b2_fix |
| F05.d2.C4 | ACTIVE | CONTRACT=OK | EV:CELL F05.d2.C4 evidence/gaco_b2_fix |
| F05.d2.C5 | ACTIVE | CONTRACT=OK | EV:CELL F05.d2.C5 evidence/gaco_b2_fix |
| F05.d2.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:320 |
| F05.d2.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:320 |
| F05.C8 | ACTIVE | CONTRACT=OK | EV:CELL F05.C8 evidence/gaco_b2_fix |
| F05.C9 | ACTIVE | CONTRACT=OK | EV:CELL F05.C9 evidence/gaco_b2_fix |
| F05.C10 | ACTIVE | CONTRACT=OK | EV:CELL F05.C10 evidence/gaco_b2_fix |
| F05.C11 | ACTIVE | CONTRACT=OK | EV:CELL F05.C11 evidence/gaco_b2_fix |
| F05.C12 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:320 |
| F05.C13 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:320 |
| F06.polygon.C1 | ACTIVE | CONTRACT=REJECT | EV:CELL F06.polygon.C1 evidence/gaco_b2_fix EV:SOURCE nscad/src/geometry/Geometry.cpp:338-345 |
| F06.polygon.C2 | ACTIVE | CONTRACT=REJECT | EV:CELL F06.polygon.C2 evidence/gaco_b2_fix EV:SOURCE nscad/src/geometry/Geometry.cpp:338-345 |
| F06.polygon.C3 | ACTIVE | CONTRACT=OK | EV:CELL F06.polygon.C3 evidence/gaco_b2_fix |
| F06.polygon.C4 | ACTIVE | CONTRACT=OK | EV:CELL F06.polygon.C4 evidence/gaco_b2_fix |
| F06.polygon.C5 | ACTIVE | CONTRACT=OK | EV:CELL F06.polygon.C5 evidence/gaco_b2_fix |
| F06.polygon.C6 | ACTIVE | CONTRACT=OK | EV:CELL F06.polygon.C6 evidence/gaco_b2_fix EV:SOURCE nscad/src/geometry/Geometry.cpp:335-336 |
| F06.polygon.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:331 |
| F06.edge_insets.C1 | ACTIVE | CONTRACT=REJECT | EV:CELL F06.edge_insets.C1 evidence/gaco_b2_fix EV:SOURCE nscad/src/geometry/Geometry.cpp:338-341 |
| F06.edge_insets.C2 | ACTIVE | CONTRACT=REJECT | EV:CELL F06.edge_insets.C2 evidence/gaco_b2_fix EV:SOURCE nscad/src/geometry/Geometry.cpp:338-341 |
| F06.edge_insets.C3 | ACTIVE | CONTRACT=OK | EV:CELL F06.edge_insets.C3 evidence/gaco_b2_fix |
| F06.edge_insets.C4 | ACTIVE | CONTRACT=OK | EV:CELL F06.edge_insets.C4 evidence/gaco_b2_fix |
| F06.edge_insets.C5 | ACTIVE | CONTRACT=OK | EV:CELL F06.edge_insets.C5 evidence/gaco_b2_fix |
| F06.edge_insets.C6 | ACTIVE | CONTRACT=OK | EV:CELL F06.edge_insets.C6 evidence/gaco_b2_fix EV:SOURCE nscad/src/geometry/Geometry.cpp:335-336 |
| F06.edge_insets.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:331 |
| F06.C8 | ACTIVE | CONTRACT=OK | EV:CELL F06.C8 evidence/gaco_b2_fix |
| F06.C9 | ACTIVE | CONTRACT=OK | EV:CELL F06.C9 evidence/gaco_b2_fix |
| F06.C10 | ACTIVE | CONTRACT=OK | EV:CELL F06.C10 evidence/gaco_b2_fix |
| F06.C11 | ACTIVE | CONTRACT=WRONG FINDING F-5 | EV:CELL F06.C11 evidence/gaco_b2_fix EV:SOURCE nscad/src/geometry/Geometry.cpp:338-341 |
| F06.C12 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:331 |
| F06.C13 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:331 |

## Findings

- FINDING F-4: extend_segment of p1=(0,0) and p2=(DBL_MAX,0) with d1=d2=1 returns the original endpoints, so the requested extension is dropped after length overflow. EV:CELL F05.p2.C5 evidence/gaco_b2_fix EV:SOURCE nscad/include/nscad/geometry.hpp:512-513 EV:SOURCE nscad/src/geometry/Geometry.cpp:327-328
- FINDING F-5: offset_polygon_variable of a 10 m square with insets [1,1,1,1] plus one excess NaN, +Inf or -Inf inset returns a 4-vertex offset, while a NaN or Inf in the first n insets returns empty. EV:CELL F06.C11 evidence/gaco_b2_fix EV:SOURCE nscad/src/geometry/Geometry.cpp:338-341
