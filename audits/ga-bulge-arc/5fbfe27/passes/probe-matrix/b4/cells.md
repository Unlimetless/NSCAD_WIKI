# probe-matrix batch 4: F05 bulge_midpoint, F06 bulge_segment_length

Command: `python3 scripts/run_probe.py --driver /tmp/gba_b4_matrix.cpp --evidence-dir audits/ga-bulge-arc/5fbfe27/evidence --name gba_b4_matrix`

| cell_id | status | contract | evidence |
|---|---|---|---|
| F05.p1.C1 | ACTIVE | CONTRACT=REJECT | EV:CELL F05.p1.C1 evidence/gba_b4_matrix |
| F05.p1.C2 | ACTIVE | CONTRACT=REJECT | EV:CELL F05.p1.C2 evidence/gba_b4_matrix |
| F05.p1.C3 | ACTIVE | CONTRACT=OK | EV:CELL F05.p1.C3 evidence/gba_b4_matrix |
| F05.p1.C4 | ACTIVE | CONTRACT=OK | EV:CELL F05.p1.C4 evidence/gba_b4_matrix |
| F05.p1.C5 | ACTIVE | CONTRACT=OK | EV:CELL F05.p1.C5 evidence/gba_b4_matrix |
| F05.p1.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:548 |
| F05.p1.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:548 |
| F05.p2.C1 | ACTIVE | CONTRACT=REJECT | EV:CELL F05.p2.C1 evidence/gba_b4_matrix |
| F05.p2.C2 | ACTIVE | CONTRACT=REJECT | EV:CELL F05.p2.C2 evidence/gba_b4_matrix |
| F05.p2.C3 | ACTIVE | CONTRACT=OK | EV:CELL F05.p2.C3 evidence/gba_b4_matrix |
| F05.p2.C4 | ACTIVE | CONTRACT=OK | EV:CELL F05.p2.C4 evidence/gba_b4_matrix |
| F05.p2.C5 | ACTIVE | CONTRACT=OK | EV:CELL F05.p2.C5 evidence/gba_b4_matrix |
| F05.p2.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:548 |
| F05.p2.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:548 |
| F05.bulge.C1 | ACTIVE | CONTRACT=WRONG FINDING F-1 | EV:CELL F05.bulge.C1 evidence/gba_b4_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:569-571 EV:SOURCE nscad/src/geometry/Geometry.cpp:548-553 |
| F05.bulge.C2 | ACTIVE | CONTRACT=WRONG FINDING F-1 | EV:CELL F05.bulge.C2 evidence/gba_b4_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:569-571 EV:SOURCE nscad/src/geometry/Geometry.cpp:548-553 |
| F05.bulge.C3 | ACTIVE | CONTRACT=OK | EV:CELL F05.bulge.C3 evidence/gba_b4_matrix |
| F05.bulge.C4 | ACTIVE | CONTRACT=OK | EV:CELL F05.bulge.C4 evidence/gba_b4_matrix |
| F05.bulge.C5 | ACTIVE | CONTRACT=OK | EV:CELL F05.bulge.C5 evidence/gba_b4_matrix |
| F05.bulge.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:548 |
| F05.bulge.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:548 |
| F05.C8 | ACTIVE | CONTRACT=OK | EV:CELL F05.C8 evidence/gba_b4_matrix |
| F05.C9 | ACTIVE | CONTRACT=OK | EV:CELL F05.C9 evidence/gba_b4_matrix |
| F05.C10 | ACTIVE | CONTRACT=OK | EV:CELL F05.C10 evidence/gba_b4_matrix |
| F05.C11 | ACTIVE | CONTRACT=OK | EV:CELL F05.C11 evidence/gba_b4_matrix |
| F05.C12 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:548 |
| F05.C13 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:548 |
| F06.p1.C1 | ACTIVE | CONTRACT=REJECT | EV:CELL F06.p1.C1 evidence/gba_b4_matrix |
| F06.p1.C2 | ACTIVE | CONTRACT=REJECT | EV:CELL F06.p1.C2 evidence/gba_b4_matrix |
| F06.p1.C3 | ACTIVE | CONTRACT=OK | EV:CELL F06.p1.C3 evidence/gba_b4_matrix |
| F06.p1.C4 | ACTIVE | CONTRACT=OK | EV:CELL F06.p1.C4 evidence/gba_b4_matrix |
| F06.p1.C5 | ACTIVE | CONTRACT=OK | EV:CELL F06.p1.C5 evidence/gba_b4_matrix |
| F06.p1.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:556 |
| F06.p1.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:556 |
| F06.p2.C1 | ACTIVE | CONTRACT=REJECT | EV:CELL F06.p2.C1 evidence/gba_b4_matrix |
| F06.p2.C2 | ACTIVE | CONTRACT=REJECT | EV:CELL F06.p2.C2 evidence/gba_b4_matrix |
| F06.p2.C3 | ACTIVE | CONTRACT=OK | EV:CELL F06.p2.C3 evidence/gba_b4_matrix |
| F06.p2.C4 | ACTIVE | CONTRACT=OK | EV:CELL F06.p2.C4 evidence/gba_b4_matrix |
| F06.p2.C5 | ACTIVE | CONTRACT=OK | EV:CELL F06.p2.C5 evidence/gba_b4_matrix |
| F06.p2.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:556 |
| F06.p2.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:556 |
| F06.bulge.C1 | ACTIVE | CONTRACT=WRONG FINDING F-2 | EV:CELL F06.bulge.C1 evidence/gba_b4_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:572-573 EV:SOURCE nscad/src/geometry/Geometry.cpp:556-561 |
| F06.bulge.C2 | ACTIVE | CONTRACT=WRONG FINDING F-2 | EV:CELL F06.bulge.C2 evidence/gba_b4_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:572-573 EV:SOURCE nscad/src/geometry/Geometry.cpp:556-561 |
| F06.bulge.C3 | ACTIVE | CONTRACT=OK | EV:CELL F06.bulge.C3 evidence/gba_b4_matrix |
| F06.bulge.C4 | ACTIVE | CONTRACT=OK | EV:CELL F06.bulge.C4 evidence/gba_b4_matrix |
| F06.bulge.C5 | ACTIVE | CONTRACT=OK | EV:CELL F06.bulge.C5 evidence/gba_b4_matrix |
| F06.bulge.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:556 |
| F06.bulge.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:556 |
| F06.C8 | ACTIVE | CONTRACT=OK | EV:CELL F06.C8 evidence/gba_b4_matrix |
| F06.C9 | ACTIVE | CONTRACT=OK | EV:CELL F06.C9 evidence/gba_b4_matrix |
| F06.C10 | ACTIVE | CONTRACT=OK | EV:CELL F06.C10 evidence/gba_b4_matrix |
| F06.C11 | ACTIVE | CONTRACT=OK | EV:CELL F06.C11 evidence/gba_b4_matrix |
| F06.C12 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:556 |
| F06.C13 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:556 |
