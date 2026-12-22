# probe-matrix batch 1

Unit: ga-angle-clip-offset. Functions: signed_area, angle, normalize_angle, clip_line_to_box.
Probe: `python3 scripts/run_probe.py --driver /tmp/gaco_b1_matrix.cpp --evidence-dir audits/ga-angle-clip-offset/8fc33c5/evidence --name gaco_b1_matrix`
Follow-up: `python3 scripts/run_probe.py --driver /tmp/gaco_b1_extra.cpp --evidence-dir audits/ga-angle-clip-offset/8fc33c5/evidence --name gaco_b1_extra`
Both probes were IDENTICAL at -O0 and -O2.

| cell_id | status | contract | evidence |
| F01.pts.C1 | ACTIVE | CONTRACT=OK | EV:CELL F01.pts.C1 evidence/gaco_b1_matrix |
| F01.pts.C2 | ACTIVE | CONTRACT=OK | EV:CELL F01.pts.C2 evidence/gaco_b1_matrix |
| F01.pts.C3 | ACTIVE | CONTRACT=OK | EV:CELL F01.pts.C3 evidence/gaco_b1_matrix |
| F01.pts.C4 | ACTIVE | CONTRACT=OK | EV:CELL F01.pts.C4 evidence/gaco_b1_matrix |
| F01.pts.C5 | ACTIVE | CONTRACT=OK | EV:CELL F01.pts.C5 evidence/gaco_b1_matrix |
| F01.pts.C6 | ACTIVE | CONTRACT=OK | EV:CELL F01.pts.C6 evidence/gaco_b1_matrix |
| F01.pts.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:239 |
| F01.C8 | ACTIVE | CONTRACT=OK | EV:CELL F01.C8 evidence/gaco_b1_matrix |
| F01.C9 | ACTIVE | CONTRACT=OK | EV:CELL F01.C9 evidence/gaco_b1_matrix |
| F01.C10 | ACTIVE | CONTRACT=OK | EV:CELL F01.C10 evidence/gaco_b1_matrix |
| F01.C11 | ACTIVE | CONTRACT=OK | EV:CELL F01.C11 evidence/gaco_b1_matrix |
| F01.C12 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:239 |
| F01.C13 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:239 |
| F02.from.C1 | ACTIVE | CONTRACT=OK | EV:CELL F02.from.C1 evidence/gaco_b1_matrix |
| F02.from.C2 | ACTIVE | CONTRACT=OK | EV:CELL F02.from.C2 evidence/gaco_b1_matrix |
| F02.from.C3 | ACTIVE | CONTRACT=OK | EV:CELL F02.from.C3 evidence/gaco_b1_matrix |
| F02.from.C4 | ACTIVE | CONTRACT=OK | EV:CELL F02.from.C4 evidence/gaco_b1_matrix |
| F02.from.C5 | ACTIVE | CONTRACT=OK | EV:CELL F02.from.C5 evidence/gaco_b1_matrix |
| F02.from.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:256 |
| F02.from.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:256 |
| F02.to.C1 | ACTIVE | CONTRACT=OK | EV:CELL F02.to.C1 evidence/gaco_b1_matrix |
| F02.to.C2 | ACTIVE | CONTRACT=OK | EV:CELL F02.to.C2 evidence/gaco_b1_matrix |
| F02.to.C3 | ACTIVE | CONTRACT=OK | EV:CELL F02.to.C3 evidence/gaco_b1_matrix |
| F02.to.C4 | ACTIVE | CONTRACT=OK | EV:CELL F02.to.C4 evidence/gaco_b1_matrix |
| F02.to.C5 | ACTIVE | CONTRACT=OK | EV:CELL F02.to.C5 evidence/gaco_b1_matrix |
| F02.to.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:256 |
| F02.to.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:256 |
| F02.C8 | ACTIVE | CONTRACT=OK | EV:CELL F02.C8 evidence/gaco_b1_matrix |
| F02.C9 | ACTIVE | CONTRACT=OK | EV:CELL F02.C9 evidence/gaco_b1_matrix |
| F02.C10 | ACTIVE | CONTRACT=OK | EV:CELL F02.C10 evidence/gaco_b1_matrix |
| F02.C11 | ACTIVE | CONTRACT=OK | EV:CELL F02.C11 evidence/gaco_b1_matrix |
| F02.C12 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:256 |
| F02.C13 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:256 |
| F03.rad.C1 | ACTIVE | CONTRACT=OK | EV:CELL F03.rad.C1 evidence/gaco_b1_matrix |
| F03.rad.C2 | ACTIVE | CONTRACT=OK | EV:CELL F03.rad.C2 evidence/gaco_b1_matrix |
| F03.rad.C3 | ACTIVE | CONTRACT=OK | EV:CELL F03.rad.C3 evidence/gaco_b1_matrix |
| F03.rad.C4 | ACTIVE | CONTRACT=OK | EV:CELL F03.rad.C4 evidence/gaco_b1_matrix |
| F03.rad.C5 | ACTIVE | CONTRACT=OK | EV:CELL F03.rad.C5 evidence/gaco_b1_matrix |
| F03.rad.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:260 |
| F03.rad.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:260 |
| F03.C8 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:260 |
| F03.C9 | ACTIVE | CONTRACT=OK | EV:CELL F03.C9 evidence/gaco_b1_matrix |
| F03.C10 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:260 |
| F03.C11 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:260 |
| F03.C12 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:260 |
| F03.C13 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:260 |
| F04.p1.C1 | ACTIVE | CONTRACT=REJECT | EV:CELL F04.p1.C1 evidence/gaco_b1_matrix |
| F04.p1.C2 | ACTIVE | CONTRACT=REJECT | EV:CELL F04.p1.C2 evidence/gaco_b1_matrix |
| F04.p1.C3 | ACTIVE | CONTRACT=OK | EV:CELL F04.p1.C3 evidence/gaco_b1_matrix |
| F04.p1.C4 | ACTIVE | CONTRACT=OK | EV:CELL F04.p1.C4 evidence/gaco_b1_matrix |
| F04.p1.C5 | ACTIVE | CONTRACT=WRONG FINDING F-3 | EV:CELL F04.p1.C5 evidence/gaco_b1_matrix EV:MEASURED evidence/gaco_b1_extra-O0.txt:14 EV:SOURCE nscad/include/nscad/geometry.hpp:510-511 |
| F04.p1.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:269 |
| F04.p1.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:269 |
| F04.p2.C1 | ACTIVE | CONTRACT=REJECT | EV:CELL F04.p2.C1 evidence/gaco_b1_matrix |
| F04.p2.C2 | ACTIVE | CONTRACT=REJECT | EV:CELL F04.p2.C2 evidence/gaco_b1_matrix |
| F04.p2.C3 | ACTIVE | CONTRACT=OK | EV:CELL F04.p2.C3 evidence/gaco_b1_matrix |
| F04.p2.C4 | ACTIVE | CONTRACT=OK | EV:CELL F04.p2.C4 evidence/gaco_b1_matrix |
| F04.p2.C5 | ACTIVE | CONTRACT=OK | EV:CELL F04.p2.C5 evidence/gaco_b1_matrix EV:MEASURED evidence/gaco_b1_extra-O0.txt:13 |
| F04.p2.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:269 |
| F04.p2.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:269 |
| F04.box.C1 | ACTIVE | CONTRACT=WRONG FINDING F-1 | EV:CELL F04.box.C1 evidence/gaco_b1_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:510-511 EV:SOURCE nscad/src/geometry/Geometry.cpp:274-276 |
| F04.box.C2 | ACTIVE | CONTRACT=WRONG FINDING F-2 | EV:CELL F04.box.C2 evidence/gaco_b1_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:510-511 EV:SOURCE nscad/src/geometry/Geometry.cpp:274-276 |
| F04.box.C3 | ACTIVE | CONTRACT=OK | EV:CELL F04.box.C3 evidence/gaco_b1_matrix |
| F04.box.C4 | ACTIVE | CONTRACT=OK | EV:CELL F04.box.C4 evidence/gaco_b1_matrix |
| F04.box.C5 | ACTIVE | CONTRACT=OK | EV:CELL F04.box.C5 evidence/gaco_b1_matrix |
| F04.box.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:269 |
| F04.box.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:269 |
| F04.C8 | ACTIVE | CONTRACT=OK | EV:CELL F04.C8 evidence/gaco_b1_matrix |
| F04.C9 | ACTIVE | CONTRACT=OK | EV:CELL F04.C9 evidence/gaco_b1_matrix |
| F04.C10 | ACTIVE | CONTRACT=OK | EV:CELL F04.C10 evidence/gaco_b1_matrix |
| F04.C11 | ACTIVE | CONTRACT=OK | EV:CELL F04.C11 evidence/gaco_b1_matrix |
| F04.C12 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:269 |
| F04.C13 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:269 |

## Findings

- FINDING F-1: clip_line_to_box returns intersects=true when a Bounds2D corner leaf is NaN and empty is false. EV:CELL F04.box.C1 evidence/gaco_b1_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:510-511
- FINDING F-2: clip_line_to_box returns intersects=true for several Inf box corner drives with empty false. EV:CELL F04.box.C2 evidence/gaco_b1_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:510-511
- FINDING F-3: clip_line_to_box of p1.x=-DBL_MAX and p2.x=+DBL_MAX against box [-1,1]x[-1,1] returns intersects=true with NaN enter.x and exit.x. EV:CELL F04.p1.C5 evidence/gaco_b1_matrix EV:MEASURED evidence/gaco_b1_extra-O0.txt:14 EV:SOURCE nscad/include/nscad/geometry.hpp:510-511
