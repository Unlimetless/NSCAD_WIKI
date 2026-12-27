# probe-matrix batch 3: F05 tessellate_bulge, F06 is_angle_on_arc

Command: `python3 scripts/run_probe.py --driver /tmp/gtc_b3_matrix.cpp --evidence-dir audits/ga-tessellate-curves/6cc6630/evidence --name gtc_b3_matrix`

| cell_id | status | contract | evidence |
|---|---|---|---|
| F05.p1.C1 | ACTIVE | CONTRACT=WRONG FINDING F-1 | EV:CELL F05.p1.C1 evidence/gtc_b3_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:611-615 EV:SOURCE Tree-2.1 |
| F05.p1.C2 | ACTIVE | CONTRACT=WRONG FINDING F-1 | EV:CELL F05.p1.C2 evidence/gtc_b3_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:611-615 EV:SOURCE Tree-2.1 |
| F05.p1.C3 | ACTIVE | CONTRACT=OK | EV:CELL F05.p1.C3 evidence/gtc_b3_matrix |
| F05.p1.C4 | ACTIVE | CONTRACT=OK | EV:CELL F05.p1.C4 evidence/gtc_b3_matrix |
| F05.p1.C5 | ACTIVE | CONTRACT=OK | EV:CELL F05.p1.C5 evidence/gtc_b3_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:613-617 |
| F05.p1.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:726 |
| F05.p1.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:726 |
| F05.p2.C1 | ACTIVE | CONTRACT=WRONG FINDING F-1 | EV:CELL F05.p2.C1 evidence/gtc_b3_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:611-615 EV:SOURCE Tree-2.1 |
| F05.p2.C2 | ACTIVE | CONTRACT=WRONG FINDING F-1 | EV:CELL F05.p2.C2 evidence/gtc_b3_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:611-615 EV:SOURCE Tree-2.1 |
| F05.p2.C3 | ACTIVE | CONTRACT=OK | EV:CELL F05.p2.C3 evidence/gtc_b3_matrix |
| F05.p2.C4 | ACTIVE | CONTRACT=OK | EV:CELL F05.p2.C4 evidence/gtc_b3_matrix |
| F05.p2.C5 | ACTIVE | CONTRACT=OK | EV:CELL F05.p2.C5 evidence/gtc_b3_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:613-617 |
| F05.p2.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:726 |
| F05.p2.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:726 |
| F05.bulge.C1 | ACTIVE | CONTRACT=OK | EV:CELL F05.bulge.C1 evidence/gtc_b3_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:613-615 |
| F05.bulge.C2 | ACTIVE | CONTRACT=OK | EV:CELL F05.bulge.C2 evidence/gtc_b3_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:613-615 |
| F05.bulge.C3 | ACTIVE | CONTRACT=OK | EV:CELL F05.bulge.C3 evidence/gtc_b3_matrix |
| F05.bulge.C4 | ACTIVE | CONTRACT=OK | EV:CELL F05.bulge.C4 evidence/gtc_b3_matrix |
| F05.bulge.C5 | ACTIVE | CONTRACT=OK | EV:CELL F05.bulge.C5 evidence/gtc_b3_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:613-617 |
| F05.bulge.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:726 |
| F05.bulge.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:726 |
| F05.max_chord_error.C1 | ACTIVE | CONTRACT=OK | EV:CELL F05.max_chord_error.C1 evidence/gtc_b3_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:613-615 |
| F05.max_chord_error.C2 | ACTIVE | CONTRACT=OK | EV:CELL F05.max_chord_error.C2 evidence/gtc_b3_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:613-615 |
| F05.max_chord_error.C3 | ACTIVE | CONTRACT=OK | EV:CELL F05.max_chord_error.C3 evidence/gtc_b3_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:613-615 |
| F05.max_chord_error.C4 | ACTIVE | CONTRACT=OK | EV:CELL F05.max_chord_error.C4 evidence/gtc_b3_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:613-615 |
| F05.max_chord_error.C5 | ACTIVE | CONTRACT=OK | EV:CELL F05.max_chord_error.C5 evidence/gtc_b3_matrix |
| F05.max_chord_error.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:726 |
| F05.max_chord_error.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:726 |
| F05.C8 | ACTIVE | CONTRACT=OK | EV:CELL F05.C8 evidence/gtc_b3_matrix |
| F05.C9 | ACTIVE | CONTRACT=OK | EV:CELL F05.C9 evidence/gtc_b3_matrix |
| F05.C10 | ACTIVE | CONTRACT=OK | EV:CELL F05.C10 evidence/gtc_b3_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:613-615 |
| F05.C11 | ACTIVE | CONTRACT=OK | EV:CELL F05.C11 evidence/gtc_b3_matrix |
| F05.C12 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:726 |
| F05.C13 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:726 |
| F06.angle.C1 | ACTIVE | CONTRACT=REJECT | EV:CELL F06.angle.C1 evidence/gtc_b3_matrix EV:SOURCE LES-GEOMETRY-016 |
| F06.angle.C2 | ACTIVE | CONTRACT=REJECT | EV:CELL F06.angle.C2 evidence/gtc_b3_matrix EV:SOURCE LES-GEOMETRY-016 |
| F06.angle.C3 | ACTIVE | CONTRACT=OK | EV:CELL F06.angle.C3 evidence/gtc_b3_matrix |
| F06.angle.C4 | ACTIVE | CONTRACT=OK | EV:CELL F06.angle.C4 evidence/gtc_b3_matrix |
| F06.angle.C5 | ACTIVE | CONTRACT=OK | EV:CELL F06.angle.C5 evidence/gtc_b3_matrix |
| F06.angle.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:784 |
| F06.angle.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:784 |
| F06.start_angle.C1 | ACTIVE | CONTRACT=REJECT | EV:CELL F06.start_angle.C1 evidence/gtc_b3_matrix EV:SOURCE LES-GEOMETRY-016 |
| F06.start_angle.C2 | ACTIVE | CONTRACT=REJECT | EV:CELL F06.start_angle.C2 evidence/gtc_b3_matrix EV:SOURCE LES-GEOMETRY-016 |
| F06.start_angle.C3 | ACTIVE | CONTRACT=OK | EV:CELL F06.start_angle.C3 evidence/gtc_b3_matrix |
| F06.start_angle.C4 | ACTIVE | CONTRACT=OK | EV:CELL F06.start_angle.C4 evidence/gtc_b3_matrix |
| F06.start_angle.C5 | ACTIVE | CONTRACT=OK | EV:CELL F06.start_angle.C5 evidence/gtc_b3_matrix |
| F06.start_angle.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:784 |
| F06.start_angle.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:784 |
| F06.end_angle.C1 | ACTIVE | CONTRACT=REJECT | EV:CELL F06.end_angle.C1 evidence/gtc_b3_matrix EV:SOURCE LES-GEOMETRY-016 |
| F06.end_angle.C2 | ACTIVE | CONTRACT=REJECT | EV:CELL F06.end_angle.C2 evidence/gtc_b3_matrix EV:SOURCE LES-GEOMETRY-016 |
| F06.end_angle.C3 | ACTIVE | CONTRACT=OK | EV:CELL F06.end_angle.C3 evidence/gtc_b3_matrix |
| F06.end_angle.C4 | ACTIVE | CONTRACT=OK | EV:CELL F06.end_angle.C4 evidence/gtc_b3_matrix |
| F06.end_angle.C5 | ACTIVE | CONTRACT=OK | EV:CELL F06.end_angle.C5 evidence/gtc_b3_matrix |
| F06.end_angle.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:784 |
| F06.end_angle.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:784 |
| F06.C8 | ACTIVE | CONTRACT=OK | EV:CELL F06.C8 evidence/gtc_b3_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:554 |
| F06.C9 | ACTIVE | CONTRACT=OK | EV:CELL F06.C9 evidence/gtc_b3_matrix |
| F06.C10 | ACTIVE | CONTRACT=OK | EV:CELL F06.C10 evidence/gtc_b3_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:554 EV:SOURCE nscad/include/nscad/policy.hpp:27 |
| F06.C11 | ACTIVE | CONTRACT=OK | EV:CELL F06.C11 evidence/gtc_b3_matrix |
| F06.C12 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:784 |
| F06.C13 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:784 |
