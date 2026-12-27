# probe-matrix batch 2: F03 tessellate_polyline, F04 arc_segment_bounds

Command: `python3 scripts/run_probe.py --driver /tmp/gtc_b2_matrix.cpp --evidence-dir audits/ga-tessellate-curves/6cc6630/evidence --name gtc_b2_matrix2`

| cell_id | status | contract | evidence |
|---|---|---|---|
| F03.pts.C1 | ACTIVE | CONTRACT=WRONG FINDING F-1 | EV:CELL F03.pts.C1 evidence/gtc_b2_matrix2 EV:SOURCE Tree-2.1 |
| F03.pts.C2 | ACTIVE | CONTRACT=WRONG FINDING F-1 | EV:CELL F03.pts.C2 evidence/gtc_b2_matrix2 EV:SOURCE Tree-2.1 |
| F03.pts.C3 | ACTIVE | CONTRACT=OK | EV:CELL F03.pts.C3 evidence/gtc_b2_matrix2 |
| F03.pts.C4 | ACTIVE | CONTRACT=OK | EV:CELL F03.pts.C4 evidence/gtc_b2_matrix2 |
| F03.pts.C5 | ACTIVE | CONTRACT=OK | EV:CELL F03.pts.C5 evidence/gtc_b2_matrix2 |
| F03.pts.C6 | ACTIVE | CONTRACT=OK | EV:CELL F03.pts.C6 evidence/gtc_b2_matrix2 EV:SOURCE nscad/include/nscad/geometry.hpp:598-600 |
| F03.pts.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:662 |
| F03.bulges.C1 | ACTIVE | CONTRACT=SILENT_DROP FINDING F-2 | EV:CELL F03.bulges.C1 evidence/gtc_b2_matrix2 EV:SOURCE nscad/include/nscad/geometry.hpp:613-615 EV:SOURCE LES-GEOMETRY-019 |
| F03.bulges.C2 | ACTIVE | CONTRACT=SILENT_DROP FINDING F-2 | EV:CELL F03.bulges.C2 evidence/gtc_b2_matrix2 EV:SOURCE nscad/include/nscad/geometry.hpp:613-615 EV:SOURCE LES-GEOMETRY-019 |
| F03.bulges.C3 | ACTIVE | CONTRACT=OK | EV:CELL F03.bulges.C3 evidence/gtc_b2_matrix2 |
| F03.bulges.C4 | ACTIVE | CONTRACT=OK | EV:CELL F03.bulges.C4 evidence/gtc_b2_matrix2 |
| F03.bulges.C5 | ACTIVE | CONTRACT=OK | EV:CELL F03.bulges.C5 evidence/gtc_b2_matrix2 EV:SOURCE nscad/include/nscad/geometry.hpp:616-617 |
| F03.bulges.C6 | ACTIVE | CONTRACT=OK | EV:CELL F03.bulges.C6 evidence/gtc_b2_matrix2 EV:SOURCE nscad/include/nscad/geometry.hpp:600 |
| F03.bulges.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:662 |
| F03.closed.C1 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:662 |
| F03.closed.C2 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:662 |
| F03.closed.C3 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:662 |
| F03.closed.C4 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:662 |
| F03.closed.C5 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:662 |
| F03.closed.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:662 |
| F03.closed.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:662 |
| F03.max_chord_error.C1 | ACTIVE | CONTRACT=OK | EV:CELL F03.max_chord_error.C1 evidence/gtc_b2_matrix2 EV:SOURCE nscad/include/nscad/geometry.hpp:613-615 |
| F03.max_chord_error.C2 | ACTIVE | CONTRACT=OK | EV:CELL F03.max_chord_error.C2 evidence/gtc_b2_matrix2 EV:SOURCE nscad/include/nscad/geometry.hpp:613-615 |
| F03.max_chord_error.C3 | ACTIVE | CONTRACT=OK | EV:CELL F03.max_chord_error.C3 evidence/gtc_b2_matrix2 EV:SOURCE nscad/include/nscad/geometry.hpp:613-615 |
| F03.max_chord_error.C4 | ACTIVE | CONTRACT=OK | EV:CELL F03.max_chord_error.C4 evidence/gtc_b2_matrix2 EV:SOURCE nscad/include/nscad/geometry.hpp:613-615 |
| F03.max_chord_error.C5 | ACTIVE | CONTRACT=OK | EV:CELL F03.max_chord_error.C5 evidence/gtc_b2_matrix2 |
| F03.max_chord_error.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:662 |
| F03.max_chord_error.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:662 |
| F03.C8 | ACTIVE | CONTRACT=OK | EV:CELL F03.C8 evidence/gtc_b2_matrix2 |
| F03.C9 | ACTIVE | CONTRACT=OK | EV:CELL F03.C9 evidence/gtc_b2_matrix2 |
| F03.C10 | ACTIVE | CONTRACT=OK | EV:CELL F03.C10 evidence/gtc_b2_matrix2 EV:SOURCE nscad/include/nscad/geometry.hpp:598-600 |
| F03.C11 | ACTIVE | CONTRACT=SILENT_DROP FINDING F-3 | EV:CELL F03.C11 evidence/gtc_b2_matrix2 EV:SOURCE nscad/include/nscad/geometry.hpp:598-600 EV:SOURCE LES-GEOMETRY-017 |
| F03.C12 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:662 |
| F03.C13 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:662 |
| F04.p1.C1 | ACTIVE | CONTRACT=REJECT | EV:CELL F04.p1.C1 evidence/gtc_b2_matrix2 EV:SOURCE nscad/src/geometry/Geometry.cpp:693-695 |
| F04.p1.C2 | ACTIVE | CONTRACT=REJECT | EV:CELL F04.p1.C2 evidence/gtc_b2_matrix2 EV:SOURCE nscad/src/geometry/Geometry.cpp:693-695 |
| F04.p1.C3 | ACTIVE | CONTRACT=OK | EV:CELL F04.p1.C3 evidence/gtc_b2_matrix2 |
| F04.p1.C4 | ACTIVE | CONTRACT=OK | EV:CELL F04.p1.C4 evidence/gtc_b2_matrix2 |
| F04.p1.C5 | ACTIVE | CONTRACT=OK | EV:CELL F04.p1.C5 evidence/gtc_b2_matrix2 |
| F04.p1.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:692 |
| F04.p1.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:692 |
| F04.p2.C1 | ACTIVE | CONTRACT=REJECT | EV:CELL F04.p2.C1 evidence/gtc_b2_matrix2 EV:SOURCE nscad/src/geometry/Geometry.cpp:693-695 |
| F04.p2.C2 | ACTIVE | CONTRACT=REJECT | EV:CELL F04.p2.C2 evidence/gtc_b2_matrix2 EV:SOURCE nscad/src/geometry/Geometry.cpp:693-695 |
| F04.p2.C3 | ACTIVE | CONTRACT=OK | EV:CELL F04.p2.C3 evidence/gtc_b2_matrix2 |
| F04.p2.C4 | ACTIVE | CONTRACT=OK | EV:CELL F04.p2.C4 evidence/gtc_b2_matrix2 |
| F04.p2.C5 | ACTIVE | CONTRACT=SILENT_DROP FINDING F-5 | EV:CELL F04.p2.C5 evidence/gtc_b2_matrix2 EV:SOURCE nscad/src/geometry/Geometry.cpp:693-703 |
| F04.p2.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:692 |
| F04.p2.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:692 |
| F04.bulge.C1 | ACTIVE | CONTRACT=SILENT_DROP FINDING F-4 | EV:CELL F04.bulge.C1 evidence/gtc_b2_matrix2 EV:SOURCE nscad/src/geometry/Geometry.cpp:693-703 EV:SOURCE LES-GEOMETRY-019 |
| F04.bulge.C2 | ACTIVE | CONTRACT=SILENT_DROP FINDING F-4 | EV:CELL F04.bulge.C2 evidence/gtc_b2_matrix2 EV:SOURCE nscad/src/geometry/Geometry.cpp:693-703 EV:SOURCE LES-GEOMETRY-019 |
| F04.bulge.C3 | ACTIVE | CONTRACT=OK | EV:CELL F04.bulge.C3 evidence/gtc_b2_matrix2 |
| F04.bulge.C4 | ACTIVE | CONTRACT=OK | EV:CELL F04.bulge.C4 evidence/gtc_b2_matrix2 |
| F04.bulge.C5 | ACTIVE | CONTRACT=OK | EV:CELL F04.bulge.C5 evidence/gtc_b2_matrix2 |
| F04.bulge.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:692 |
| F04.bulge.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:692 |
| F04.C8 | ACTIVE | CONTRACT=OK | EV:CELL F04.C8 evidence/gtc_b2_matrix2 |
| F04.C9 | ACTIVE | CONTRACT=OK | EV:CELL F04.C9 evidence/gtc_b2_matrix2 |
| F04.C10 | ACTIVE | CONTRACT=OK | EV:CELL F04.C10 evidence/gtc_b2_matrix2 |
| F04.C11 | ACTIVE | CONTRACT=OK | EV:CELL F04.C11 evidence/gtc_b2_matrix2 |
| F04.C12 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:692 |
| F04.C13 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:692 |
