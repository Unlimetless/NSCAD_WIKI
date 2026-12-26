# probe-matrix batch 5: F07 bulge_segment_area, F08 bulge_ring_signed_area

Command: `python3 scripts/run_probe.py --driver /tmp/gba_b5_matrix.cpp --evidence-dir audits/ga-bulge-arc/5fbfe27/evidence --name gba_b5_matrix` (evidence stem `gba_b5_matrix-2`)

| cell_id | status | contract | evidence |
|---|---|---|---|
| F07.p1.C1 | ACTIVE | CONTRACT=WRONG FINDING F-1 | EV:CELL F07.p1.C1 evidence/gba_b5_matrix-2 EV:SOURCE nscad/include/nscad/geometry.hpp:574-576 EV:SOURCE nscad/src/geometry/Geometry.cpp:564-567 EV:SOURCE LES-INTERNAL-002 |
| F07.p1.C2 | ACTIVE | CONTRACT=WRONG FINDING F-1 | EV:CELL F07.p1.C2 evidence/gba_b5_matrix-2 EV:SOURCE nscad/include/nscad/geometry.hpp:574-576 EV:SOURCE nscad/src/geometry/Geometry.cpp:564-567 EV:SOURCE LES-INTERNAL-002 |
| F07.p1.C3 | ACTIVE | CONTRACT=OK | EV:CELL F07.p1.C3 evidence/gba_b5_matrix-2 |
| F07.p1.C4 | ACTIVE | CONTRACT=OK | EV:CELL F07.p1.C4 evidence/gba_b5_matrix-2 |
| F07.p1.C5 | ACTIVE | CONTRACT=WRONG FINDING F-2 | EV:CELL F07.p1.C5 evidence/gba_b5_matrix-2 EV:SOURCE nscad/src/geometry/Geometry.cpp:564-567 EV:SOURCE LES-GEOMETRY-008 |
| F07.p1.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:564 |
| F07.p1.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:564 |
| F07.p2.C1 | ACTIVE | CONTRACT=WRONG FINDING F-1 | EV:CELL F07.p2.C1 evidence/gba_b5_matrix-2 EV:SOURCE nscad/include/nscad/geometry.hpp:574-576 EV:SOURCE nscad/src/geometry/Geometry.cpp:564-567 EV:SOURCE LES-INTERNAL-002 |
| F07.p2.C2 | ACTIVE | CONTRACT=WRONG FINDING F-1 | EV:CELL F07.p2.C2 evidence/gba_b5_matrix-2 EV:SOURCE nscad/include/nscad/geometry.hpp:574-576 EV:SOURCE nscad/src/geometry/Geometry.cpp:564-567 EV:SOURCE LES-INTERNAL-002 |
| F07.p2.C3 | ACTIVE | CONTRACT=OK | EV:CELL F07.p2.C3 evidence/gba_b5_matrix-2 |
| F07.p2.C4 | ACTIVE | CONTRACT=OK | EV:CELL F07.p2.C4 evidence/gba_b5_matrix-2 |
| F07.p2.C5 | ACTIVE | CONTRACT=WRONG FINDING F-2 | EV:CELL F07.p2.C5 evidence/gba_b5_matrix-2 EV:SOURCE nscad/src/geometry/Geometry.cpp:564-567 EV:SOURCE LES-GEOMETRY-008 |
| F07.p2.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:564 |
| F07.p2.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:564 |
| F07.bulge.C1 | ACTIVE | CONTRACT=WRONG FINDING F-1 | EV:CELL F07.bulge.C1 evidence/gba_b5_matrix-2 EV:SOURCE nscad/include/nscad/geometry.hpp:574-576 EV:SOURCE nscad/src/geometry/Geometry.cpp:564-567 EV:SOURCE LES-INTERNAL-002 |
| F07.bulge.C2 | ACTIVE | CONTRACT=WRONG FINDING F-1 | EV:CELL F07.bulge.C2 evidence/gba_b5_matrix-2 EV:SOURCE nscad/include/nscad/geometry.hpp:574-576 EV:SOURCE nscad/src/geometry/Geometry.cpp:564-567 EV:SOURCE LES-INTERNAL-002 |
| F07.bulge.C3 | ACTIVE | CONTRACT=OK | EV:CELL F07.bulge.C3 evidence/gba_b5_matrix-2 |
| F07.bulge.C4 | ACTIVE | CONTRACT=OK | EV:CELL F07.bulge.C4 evidence/gba_b5_matrix-2 |
| F07.bulge.C5 | ACTIVE | CONTRACT=WRONG FINDING F-2 | EV:CELL F07.bulge.C5 evidence/gba_b5_matrix-2 EV:SOURCE nscad/src/geometry/Geometry.cpp:564-567 EV:SOURCE LES-GEOMETRY-008 |
| F07.bulge.C6 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:564 |
| F07.bulge.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:564 |
| F07.C8 | ACTIVE | CONTRACT=OK | EV:CELL F07.C8 evidence/gba_b5_matrix-2 |
| F07.C9 | ACTIVE | CONTRACT=OK | EV:CELL F07.C9 evidence/gba_b5_matrix-2 |
| F07.C10 | ACTIVE | CONTRACT=WRONG FINDING F-2 | EV:CELL F07.C10 evidence/gba_b5_matrix-2 EV:SOURCE nscad/src/geometry/Geometry.cpp:564-567 EV:SOURCE LES-GEOMETRY-008 |
| F07.C11 | ACTIVE | CONTRACT=OK | EV:CELL F07.C11 evidence/gba_b5_matrix-2 |
| F07.C12 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:564 |
| F07.C13 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:564 |
| F08.pts.C1 | ACTIVE | CONTRACT=REJECT | EV:CELL F08.pts.C1 evidence/gba_b5_matrix-2 EV:SOURCE nscad/src/geometry/Geometry.cpp:276-280 EV:SOURCE nscad/src/geometry/Geometry.cpp:587-593 |
| F08.pts.C2 | ACTIVE | CONTRACT=REJECT | EV:CELL F08.pts.C2 evidence/gba_b5_matrix-2 EV:SOURCE nscad/src/geometry/Geometry.cpp:276-280 EV:SOURCE nscad/src/geometry/Geometry.cpp:587-593 |
| F08.pts.C3 | ACTIVE | CONTRACT=OK | EV:CELL F08.pts.C3 evidence/gba_b5_matrix-2 |
| F08.pts.C4 | ACTIVE | CONTRACT=OK | EV:CELL F08.pts.C4 evidence/gba_b5_matrix-2 |
| F08.pts.C5 | ACTIVE | CONTRACT=WRONG FINDING F-4 | EV:CELL F08.pts.C5 evidence/gba_b5_matrix-2 EV:SOURCE nscad/src/geometry/Geometry.cpp:587-596 EV:SOURCE LES-GEOMETRY-008 |
| F08.pts.C6 | ACTIVE | CONTRACT=OK | EV:CELL F08.pts.C6 evidence/gba_b5_matrix-2 |
| F08.pts.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:587 |
| F08.bulges.C1 | ACTIVE | CONTRACT=WRONG FINDING F-3 | EV:CELL F08.bulges.C1 evidence/gba_b5_matrix-2 EV:SOURCE nscad/include/nscad/geometry.hpp:578-580 EV:SOURCE nscad/src/geometry/Geometry.cpp:587-596 EV:SOURCE LES-INTERNAL-002 |
| F08.bulges.C2 | ACTIVE | CONTRACT=WRONG FINDING F-3 | EV:CELL F08.bulges.C2 evidence/gba_b5_matrix-2 EV:SOURCE nscad/include/nscad/geometry.hpp:578-580 EV:SOURCE nscad/src/geometry/Geometry.cpp:587-596 EV:SOURCE LES-INTERNAL-002 |
| F08.bulges.C3 | ACTIVE | CONTRACT=OK | EV:CELL F08.bulges.C3 evidence/gba_b5_matrix-2 |
| F08.bulges.C4 | ACTIVE | CONTRACT=OK | EV:CELL F08.bulges.C4 evidence/gba_b5_matrix-2 |
| F08.bulges.C5 | ACTIVE | CONTRACT=WRONG FINDING F-3 | EV:CELL F08.bulges.C5 evidence/gba_b5_matrix-2 EV:SOURCE nscad/src/geometry/Geometry.cpp:587-596 EV:SOURCE LES-GEOMETRY-008 |
| F08.bulges.C6 | ACTIVE | CONTRACT=OK | EV:CELL F08.bulges.C6 evidence/gba_b5_matrix-2 |
| F08.bulges.C7 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:587 |
| F08.C8 | ACTIVE | CONTRACT=OK | EV:CELL F08.C8 evidence/gba_b5_matrix-2 |
| F08.C9 | ACTIVE | CONTRACT=OK | EV:CELL F08.C9 evidence/gba_b5_matrix-2 |
| F08.C10 | ACTIVE | CONTRACT=OK | EV:CELL F08.C10 evidence/gba_b5_matrix-2 |
| F08.C11 | ACTIVE | CONTRACT=SILENT_DROP FINDING F-5 | EV:CELL F08.C11 evidence/gba_b5_matrix-2 EV:SOURCE nscad/include/nscad/geometry.hpp:578-580 EV:SOURCE nscad/src/geometry/Geometry.cpp:594-596 EV:SOURCE LES-GEOMETRY-017 |
| F08.C12 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:587 |
| F08.C13 | NA_SCRIPT | CONTRACT=NA | EV:SOURCE nscad/src/geometry/Geometry.cpp:587 |
