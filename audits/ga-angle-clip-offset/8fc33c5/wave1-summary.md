# Wave 1 summary for ga-angle-clip-offset

## Findings

- probe-matrix:F-3 | passes/probe-matrix/b1/cells.md:59 | F04.p1.C5 ACTIVE | EV:CELL F04.p1.C5 evidence/gaco_b1_matrix EV:MEASURED evidence/gaco_b1_extra-O0.txt:14 EV:SOURCE nscad/include/nscad/geometry.hpp:510-511
- probe-matrix:F-1 | passes/probe-matrix/b1/cells.md:69 | F04.box.C1 ACTIVE | EV:CELL F04.box.C1 evidence/gaco_b1_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:510-511 EV:SOURCE nscad/src/geometry/Geometry.cpp:274-276
- probe-matrix:F-2 | passes/probe-matrix/b1/cells.md:70 | F04.box.C2 ACTIVE | EV:CELL F04.box.C2 evidence/gaco_b1_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:510-511 EV:SOURCE nscad/src/geometry/Geometry.cpp:274-276
- probe-matrix:F-1 | passes/probe-matrix/b1/cells.md:85 | : clip_line_to_box returns intersects=true when a Bounds2D corner leaf is NaN and empty is false | EV:CELL F04.box.C1 evidence/gaco_b1_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:510-511
- probe-matrix:F-2 | passes/probe-matrix/b1/cells.md:86 | : clip_line_to_box returns intersects=true for several Inf box corner drives with empty false | EV:CELL F04.box.C2 evidence/gaco_b1_matrix EV:SOURCE nscad/include/nscad/geometry.hpp:510-511
- probe-matrix:F-3 | passes/probe-matrix/b1/cells.md:87 | : clip_line_to_box of p1.x=-DBL_MAX and p2.x=+DBL_MAX against box [-1,1]x[-1,1] returns intersects=true with NaN enter.x and exit.x | EV:CELL F04.p1.C5 evidence/gaco_b1_matrix EV:MEASURED evidence/gaco_b1_extra-O0.txt:14 EV:SOURCE nscad/include/nscad/geometry.hpp:510-511
- probe-matrix:F-4 | passes/probe-matrix/b2/cells.md:19 | F05.p2.C5 ACTIVE | EV:CELL F05.p2.C5 evidence/gaco_b2_fix EV:SOURCE nscad/include/nscad/geometry.hpp:512-513 EV:SOURCE nscad/src/geometry/Geometry.cpp:327-328
- probe-matrix:F-5 | passes/probe-matrix/b2/cells.md:59 | F06.C11 ACTIVE | EV:CELL F06.C11 evidence/gaco_b2_fix EV:SOURCE nscad/src/geometry/Geometry.cpp:338-341
- probe-matrix:F-4 | passes/probe-matrix/b2/cells.md:65 | : extend_segment of p1=(0,0) and p2=(DBL_MAX,0) with d1=d2=1 returns the original endpoints, so the requested extension is dropped after length overflow | EV:CELL F05.p2.C5 evidence/gaco_b2_fix EV:SOURCE nscad/include/nscad/geometry.hpp:512-513 EV:SOURCE nscad/src/geometry/Geometry.cpp:327-328
- probe-matrix:F-5 | passes/probe-matrix/b2/cells.md:66 | : offset_polygon_variable of a 10 m square with insets [1,1,1,1] plus one excess NaN, +Inf or -Inf inset returns a 4-vertex offset, while a NaN or Inf in the... | EV:CELL F06.C11 evidence/gaco_b2_fix EV:SOURCE nscad/src/geometry/Geometry.cpp:338-341
- oracle-math:F-1 | passes/oracle-math/report.md:20 | F03 nscad::kernel::normalize_angle. | EV:MEASURED evidence/gaco_om_drv-O0.txt:15 EV:MEASURED evidence/gaco_om_drv-O2.txt:15 EV:REFERENCE evidence/gaco_om_f03.ref.txt:8 EV:REFERENCE evidence/gaco_om_f03.ref.txt:11 EV:REFERENCE evidence/gaco_om_f03.ref.txt:14 EV:REFERENCE evidence/gaco_om_f03.ref.txt:17 EV:REFERENCE evidence/gaco_om_f03.ref.txt:20 EV:REFERENCE evidence/gaco_om_f03.ref.txt:21 EV:REFERENCE evidence/gaco_om_f03.ref.txt:23 EV:REFERENCE evidence/gaco_om_f03.ref.txt:24 EV:REFERENCE evidence/gaco_om_f03.ref.txt:26 EV:REFERENCE evidence/gaco_om_f03.ref.txt:27 EV:SOURCE nscad/src/geometry/Geometry.cpp:260-266 EV:SOURCE nscad/include/nscad/geometry.hpp:518 EV:SOURCE LES-MATH-001 EV:SOURCE LES-MATH-009
- oracle-math:F-2 | passes/oracle-math/report.md:22 | F04 nscad::kernel::clip_line_to_box. | EV:MEASURED evidence/gaco_om_drv-O0.txt:16 EV:MEASURED evidence/gaco_om_drv-O2.txt:16 EV:REFERENCE evidence/gaco_om_f04.ref.txt:9 EV:REFERENCE evidence/gaco_om_f04.ref.txt:15 EV:REFERENCE evidence/gaco_om_f04.ref.txt:21 EV:REFERENCE evidence/gaco_om_f04.ref.txt:27 EV:REFERENCE evidence/gaco_om_f04.ref.txt:33 EV:REFERENCE evidence/gaco_om_f04.ref.txt:39 EV:REFERENCE evidence/gaco_om_f04.ref.txt:45 EV:SOURCE nscad/src/geometry/Geometry.cpp:269-317 EV:SOURCE nscad/include/nscad/geometry.hpp:510-511
- oracle-math:F-3 | passes/oracle-math/report.md:24 | F05 nscad::kernel::extend_segment. | EV:MEASURED evidence/gaco_om_drv-O0.txt:17 EV:MEASURED evidence/gaco_om_drv-O2.txt:17 EV:REFERENCE evidence/gaco_om_f05.ref.txt:8 EV:REFERENCE evidence/gaco_om_f05.ref.txt:10 EV:REFERENCE evidence/gaco_om_f05.ref.txt:12 EV:REFERENCE evidence/gaco_om_f05.ref.txt:14 EV:REFERENCE evidence/gaco_om_f05.ref.txt:16 EV:REFERENCE evidence/gaco_om_f05.ref.txt:19 EV:REFERENCE evidence/gaco_om_f05.ref.txt:22 EV:SOURCE nscad/src/geometry/Geometry.cpp:320-328 EV:SOURCE nscad/include/nscad/geometry.hpp:512-513
- oracle-math:F-1 | passes/oracle-math/report.md:30 | F03 nscad::kernel::normalize_angle at input 1e7 returns 2.7075436367120531 while the true 2*pi remainder is 2.707543636322236, abs 3.89817e-10 rad, ulp 877790. | EV:MEASURED evidence/gaco_om_drv-O0.txt:15 EV:MEASURED evidence/gaco_om_drv-O2.txt:15 EV:REFERENCE evidence/gaco_om_f03.ref.txt:20 EV:REFERENCE evidence/gaco_om_f03.ref.txt:23 EV:REFERENCE evidence/gaco_om_f03.ref.txt:26 EV:REFERENCE evidence/gaco_om_f03.ref.txt:27 EV:SOURCE nscad/src/geometry/Geometry.cpp:261 EV:SOURCE LES-MATH-001 EV:SOURCE LES-MATH-009
- oracle-math:F-2 | passes/oracle-math/report.md:32 | F04 nscad::kernel::clip_line_to_box of p1=(-DBL_MAX,0) and p2=(DBL_MAX,0) against box [-1,1]x[-1,1] returns intersects=1 with enter.x nan and exit.x nan. | EV:MEASURED evidence/gaco_om_drv-O0.txt:16 EV:MEASURED evidence/gaco_om_drv-O2.txt:16 EV:REFERENCE evidence/gaco_om_f04.ref.txt:39 EV:REFERENCE evidence/gaco_om_f04.ref.txt:45 EV:SOURCE nscad/include/nscad/geometry.hpp:510-511 EV:SOURCE nscad/src/geometry/Geometry.cpp:283-284
- oracle-math:F-3 | passes/oracle-math/report.md:34 | F05 nscad::kernel::extend_segment of p1=(0,0) and p2=(DBL_MAX,0) with d1=d2=1 returns (0,0) and (DBL_MAX,0). | EV:MEASURED evidence/gaco_om_drv-O0.txt:17 EV:MEASURED evidence/gaco_om_drv-O2.txt:17 EV:REFERENCE evidence/gaco_om_f05.ref.txt:22 EV:SOURCE nscad/src/geometry/Geometry.cpp:323-328 EV:SOURCE nscad/include/nscad/geometry.hpp:512-513
- siblings:F-1 | passes/siblings/report.md:19 | F03 nscad::kernel::normalize_angle. | EV:MEASURED evidence/gaco_sib-O0.txt:15 EV:MEASURED evidence/gaco_sib-O2.txt:15 EV:SOURCE nscad/src/geometry/Geometry.cpp:260-266 EV:SOURCE nscad/src/internal/angle_reduce.hpp:33-40 EV:SOURCE nscad/include/nscad/geometry.hpp:518 EV:SOURCE LES-MATH-001 EV:SOURCE LES-MATH-009
- siblings:F-2 | passes/siblings/report.md:21 | F04 nscad::kernel::clip_line_to_box. | EV:MEASURED evidence/gaco_sib-O0.txt:16 EV:MEASURED evidence/gaco_sib-O2.txt:16 EV:SOURCE nscad/src/geometry/Geometry.cpp:269-276 EV:SOURCE nscad/src/geometry/Bounds.cpp:63-80 EV:SOURCE nscad/include/nscad/geometry.hpp:510-511 EV:SOURCE LES-GEOMETRY-007
- siblings:F-3 | passes/siblings/report.md:21 | F04 nscad::kernel::clip_line_to_box. | EV:MEASURED evidence/gaco_sib-O0.txt:16 EV:MEASURED evidence/gaco_sib-O2.txt:16 EV:SOURCE nscad/src/geometry/Geometry.cpp:269-276 EV:SOURCE nscad/src/geometry/Bounds.cpp:63-80 EV:SOURCE nscad/include/nscad/geometry.hpp:510-511 EV:SOURCE LES-GEOMETRY-007
- siblings:F-4 | passes/siblings/report.md:23 | F05 nscad::kernel::extend_segment. | EV:MEASURED evidence/gaco_sib-O0.txt:17 EV:MEASURED evidence/gaco_sib-O2.txt:17 EV:SOURCE nscad/src/geometry/Geometry.cpp:320-328 EV:SOURCE nscad/src/geometry/Geometry.cpp:64-67 EV:SOURCE nscad/src/geometry/Point.cpp:23-32 EV:SOURCE nscad/include/nscad/geometry.hpp:512-513 EV:SOURCE LES-GEOMETRY-008 EV:SOURCE LES-GEOMETRY-012
- siblings:F-1 | passes/siblings/report.md:41 | F03 nscad::kernel::normalize_angle at 1e7 returns 2.7075436367120531. | EV:MEASURED evidence/gaco_sib-O0.txt:15 EV:MEASURED evidence/gaco_sib-O2.txt:15 EV:SOURCE nscad/src/geometry/Geometry.cpp:261 EV:SOURCE nscad/src/internal/angle_reduce.hpp:33-45 EV:SOURCE LES-MATH-001 EV:SOURCE LES-MATH-009
- siblings:F-2 | passes/siblings/report.md:43 | F04 nscad::kernel::clip_line_to_box of (-1,5)-(11,5) against a Bounds2D with empty false and min_pt.x NaN returns intersects 1 and enter.x -1. | EV:MEASURED evidence/gaco_sib-O0.txt:16 EV:MEASURED evidence/gaco_sib-O2.txt:16 EV:SOURCE nscad/src/geometry/Geometry.cpp:274-276 EV:SOURCE nscad/src/geometry/Bounds.cpp:63-80 EV:SOURCE nscad/include/nscad/geometry.hpp:510-511 EV:SOURCE LES-GEOMETRY-007
- siblings:F-3 | passes/siblings/report.md:45 | F04 nscad::kernel::clip_line_to_box of (-DBL_MAX,0)-(DBL_MAX,0) against [-1,1]x[-1,1] returns intersects 1 with enter.x nan. | EV:MEASURED evidence/gaco_sib-O0.txt:16 EV:MEASURED evidence/gaco_sib-O2.txt:16 EV:SOURCE nscad/include/nscad/geometry.hpp:510-511 EV:SOURCE nscad/src/geometry/Geometry.cpp:309-317 EV:SOURCE nscad/src/geometry/Geometry.cpp:168-171
- siblings:F-4 | passes/siblings/report.md:47 | F05 nscad::kernel::extend_segment of (0,0)-(DBL_MAX,0) with d1=d2=1 returns the original endpoints 0 and DBL_MAX after length overflows to +Inf. | EV:MEASURED evidence/gaco_sib-O0.txt:17 EV:MEASURED evidence/gaco_sib-O2.txt:17 EV:SOURCE nscad/src/geometry/Geometry.cpp:322-328 EV:SOURCE nscad/src/geometry/Point.cpp:23-27 EV:SOURCE LES-GEOMETRY-008
- helpers:F-1 | passes/helpers/report.md:15 | nscad::kernel::detail::reduce_large_angle nscad/src/internal/angle_reduce.hpp: for a <= 2^20 the helper returns a; for a non-finite a it returns quiet NaN; a... | EV:SOURCE nscad/src/internal/angle_reduce.hpp:33 EV:SOURCE nscad/src/geometry/Geometry.cpp:260-266 EV:SOURCE Tree-1.4 EV:SOURCE LES-MATH-001 EV:SOURCE LES-MATH-009
- helpers:F-1 | passes/helpers/report.md:83 | normalize_angle re-implements large-angle reduction inline with std::fmod(rad, TWO_PI) at nscad/src/geometry/Geometry.cpp:261. | EV:SOURCE nscad/src/geometry/Geometry.cpp:261 EV:SOURCE nscad/src/internal/angle_reduce.hpp:33 EV:SOURCE Tree-1.4 EV:SOURCE LES-MATH-001 EV:SOURCE LES-MATH-009
- lessons:F-1 | passes/lessons/report.md:56 | LES-MATH-001 and LES-MATH-009 apply: normalize_angle reduces by std::fmod against the rounded double TWO_PI. | EV:SOURCE LES-MATH-001 EV:SOURCE LES-MATH-009 EV:SOURCE nscad/src/geometry/Geometry.cpp:261 EV:MEASURED evidence/gaco_les-O0.txt:13 EV:MEASURED evidence/gaco_les-O2.txt:13 EV:REFERENCE evidence/gaco_les_na.ref.txt:8 EV:REFERENCE evidence/gaco_les_na.ref.txt:9

## NA_JUSTIFIED cells

- none

## Per-function contract summary

### F01

- F01.pts.C1 CONTRACT=OK | passes/probe-matrix/b1/cells.md:9
- F01.pts.C2 CONTRACT=OK | passes/probe-matrix/b1/cells.md:10
- F01.pts.C3 CONTRACT=OK | passes/probe-matrix/b1/cells.md:11
- F01.pts.C4 CONTRACT=OK | passes/probe-matrix/b1/cells.md:12
- F01.pts.C5 CONTRACT=OK | passes/probe-matrix/b1/cells.md:13
- F01.pts.C6 CONTRACT=OK | passes/probe-matrix/b1/cells.md:14
- F01.pts.C7 CONTRACT=NA | passes/probe-matrix/b1/cells.md:15
- F01.C8 CONTRACT=OK | passes/probe-matrix/b1/cells.md:16
- F01.C9 CONTRACT=OK | passes/probe-matrix/b1/cells.md:17
- F01.C10 CONTRACT=OK | passes/probe-matrix/b1/cells.md:18
- F01.C11 CONTRACT=OK | passes/probe-matrix/b1/cells.md:19
- F01.C12 CONTRACT=NA | passes/probe-matrix/b1/cells.md:20
- F01.C13 CONTRACT=NA | passes/probe-matrix/b1/cells.md:21

### F02

- F02.from.C1 CONTRACT=OK | passes/probe-matrix/b1/cells.md:22
- F02.from.C2 CONTRACT=OK | passes/probe-matrix/b1/cells.md:23
- F02.from.C3 CONTRACT=OK | passes/probe-matrix/b1/cells.md:24
- F02.from.C4 CONTRACT=OK | passes/probe-matrix/b1/cells.md:25
- F02.from.C5 CONTRACT=OK | passes/probe-matrix/b1/cells.md:26
- F02.from.C6 CONTRACT=NA | passes/probe-matrix/b1/cells.md:27
- F02.from.C7 CONTRACT=NA | passes/probe-matrix/b1/cells.md:28
- F02.to.C1 CONTRACT=OK | passes/probe-matrix/b1/cells.md:29
- F02.to.C2 CONTRACT=OK | passes/probe-matrix/b1/cells.md:30
- F02.to.C3 CONTRACT=OK | passes/probe-matrix/b1/cells.md:31
- F02.to.C4 CONTRACT=OK | passes/probe-matrix/b1/cells.md:32
- F02.to.C5 CONTRACT=OK | passes/probe-matrix/b1/cells.md:33
- F02.to.C6 CONTRACT=NA | passes/probe-matrix/b1/cells.md:34
- F02.to.C7 CONTRACT=NA | passes/probe-matrix/b1/cells.md:35
- F02.C8 CONTRACT=OK | passes/probe-matrix/b1/cells.md:36
- F02.C9 CONTRACT=OK | passes/probe-matrix/b1/cells.md:37
- F02.C10 CONTRACT=OK | passes/probe-matrix/b1/cells.md:38
- F02.C11 CONTRACT=OK | passes/probe-matrix/b1/cells.md:39
- F02.C12 CONTRACT=NA | passes/probe-matrix/b1/cells.md:40
- F02.C13 CONTRACT=NA | passes/probe-matrix/b1/cells.md:41

### F03

- F03.rad.C1 CONTRACT=OK | passes/probe-matrix/b1/cells.md:42
- F03.rad.C2 CONTRACT=OK | passes/probe-matrix/b1/cells.md:43
- F03.rad.C3 CONTRACT=OK | passes/probe-matrix/b1/cells.md:44
- F03.rad.C4 CONTRACT=OK | passes/probe-matrix/b1/cells.md:45
- F03.rad.C5 CONTRACT=OK | passes/probe-matrix/b1/cells.md:46
- F03.rad.C6 CONTRACT=NA | passes/probe-matrix/b1/cells.md:47
- F03.rad.C7 CONTRACT=NA | passes/probe-matrix/b1/cells.md:48
- F03.C8 CONTRACT=NA | passes/probe-matrix/b1/cells.md:49
- F03.C9 CONTRACT=OK | passes/probe-matrix/b1/cells.md:50
- F03.C10 CONTRACT=NA | passes/probe-matrix/b1/cells.md:51
- F03.C11 CONTRACT=NA | passes/probe-matrix/b1/cells.md:52
- F03.C12 CONTRACT=NA | passes/probe-matrix/b1/cells.md:53
- F03.C13 CONTRACT=NA | passes/probe-matrix/b1/cells.md:54

### F04

- F04.p1.C1 CONTRACT=REJECT | passes/probe-matrix/b1/cells.md:55
- F04.p1.C2 CONTRACT=REJECT | passes/probe-matrix/b1/cells.md:56
- F04.p1.C3 CONTRACT=OK | passes/probe-matrix/b1/cells.md:57
- F04.p1.C4 CONTRACT=OK | passes/probe-matrix/b1/cells.md:58
- F04.p1.C5 CONTRACT=WRONG | passes/probe-matrix/b1/cells.md:59
- F04.p1.C6 CONTRACT=NA | passes/probe-matrix/b1/cells.md:60
- F04.p1.C7 CONTRACT=NA | passes/probe-matrix/b1/cells.md:61
- F04.p2.C1 CONTRACT=REJECT | passes/probe-matrix/b1/cells.md:62
- F04.p2.C2 CONTRACT=REJECT | passes/probe-matrix/b1/cells.md:63
- F04.p2.C3 CONTRACT=OK | passes/probe-matrix/b1/cells.md:64
- F04.p2.C4 CONTRACT=OK | passes/probe-matrix/b1/cells.md:65
- F04.p2.C5 CONTRACT=OK | passes/probe-matrix/b1/cells.md:66
- F04.p2.C6 CONTRACT=NA | passes/probe-matrix/b1/cells.md:67
- F04.p2.C7 CONTRACT=NA | passes/probe-matrix/b1/cells.md:68
- F04.box.C1 CONTRACT=WRONG | passes/probe-matrix/b1/cells.md:69
- F04.box.C2 CONTRACT=WRONG | passes/probe-matrix/b1/cells.md:70
- F04.box.C3 CONTRACT=OK | passes/probe-matrix/b1/cells.md:71
- F04.box.C4 CONTRACT=OK | passes/probe-matrix/b1/cells.md:72
- F04.box.C5 CONTRACT=OK | passes/probe-matrix/b1/cells.md:73
- F04.box.C6 CONTRACT=NA | passes/probe-matrix/b1/cells.md:74
- F04.box.C7 CONTRACT=NA | passes/probe-matrix/b1/cells.md:75
- F04.C8 CONTRACT=OK | passes/probe-matrix/b1/cells.md:76
- F04.C9 CONTRACT=OK | passes/probe-matrix/b1/cells.md:77
- F04.C10 CONTRACT=OK | passes/probe-matrix/b1/cells.md:78
- F04.C11 CONTRACT=OK | passes/probe-matrix/b1/cells.md:79
- F04.C12 CONTRACT=NA | passes/probe-matrix/b1/cells.md:80
- F04.C13 CONTRACT=NA | passes/probe-matrix/b1/cells.md:81

### F05

- F05.p1.C1 CONTRACT=OK | passes/probe-matrix/b2/cells.md:8
- F05.p1.C2 CONTRACT=OK | passes/probe-matrix/b2/cells.md:9
- F05.p1.C3 CONTRACT=OK | passes/probe-matrix/b2/cells.md:10
- F05.p1.C4 CONTRACT=OK | passes/probe-matrix/b2/cells.md:11
- F05.p1.C5 CONTRACT=OK | passes/probe-matrix/b2/cells.md:12
- F05.p1.C6 CONTRACT=NA | passes/probe-matrix/b2/cells.md:13
- F05.p1.C7 CONTRACT=NA | passes/probe-matrix/b2/cells.md:14
- F05.p2.C1 CONTRACT=OK | passes/probe-matrix/b2/cells.md:15
- F05.p2.C2 CONTRACT=OK | passes/probe-matrix/b2/cells.md:16
- F05.p2.C3 CONTRACT=OK | passes/probe-matrix/b2/cells.md:17
- F05.p2.C4 CONTRACT=OK | passes/probe-matrix/b2/cells.md:18
- F05.p2.C5 CONTRACT=WRONG | passes/probe-matrix/b2/cells.md:19
- F05.p2.C6 CONTRACT=NA | passes/probe-matrix/b2/cells.md:20
- F05.p2.C7 CONTRACT=NA | passes/probe-matrix/b2/cells.md:21
- F05.d1.C1 CONTRACT=OK | passes/probe-matrix/b2/cells.md:22
- F05.d1.C2 CONTRACT=OK | passes/probe-matrix/b2/cells.md:23
- F05.d1.C3 CONTRACT=OK | passes/probe-matrix/b2/cells.md:24
- F05.d1.C4 CONTRACT=OK | passes/probe-matrix/b2/cells.md:25
- F05.d1.C5 CONTRACT=OK | passes/probe-matrix/b2/cells.md:26
- F05.d1.C6 CONTRACT=NA | passes/probe-matrix/b2/cells.md:27
- F05.d1.C7 CONTRACT=NA | passes/probe-matrix/b2/cells.md:28
- F05.d2.C1 CONTRACT=OK | passes/probe-matrix/b2/cells.md:29
- F05.d2.C2 CONTRACT=OK | passes/probe-matrix/b2/cells.md:30
- F05.d2.C3 CONTRACT=OK | passes/probe-matrix/b2/cells.md:31
- F05.d2.C4 CONTRACT=OK | passes/probe-matrix/b2/cells.md:32
- F05.d2.C5 CONTRACT=OK | passes/probe-matrix/b2/cells.md:33
- F05.d2.C6 CONTRACT=NA | passes/probe-matrix/b2/cells.md:34
- F05.d2.C7 CONTRACT=NA | passes/probe-matrix/b2/cells.md:35
- F05.C8 CONTRACT=OK | passes/probe-matrix/b2/cells.md:36
- F05.C9 CONTRACT=OK | passes/probe-matrix/b2/cells.md:37
- F05.C10 CONTRACT=OK | passes/probe-matrix/b2/cells.md:38
- F05.C11 CONTRACT=OK | passes/probe-matrix/b2/cells.md:39
- F05.C12 CONTRACT=NA | passes/probe-matrix/b2/cells.md:40
- F05.C13 CONTRACT=NA | passes/probe-matrix/b2/cells.md:41

### F06

- F06.polygon.C1 CONTRACT=REJECT | passes/probe-matrix/b2/cells.md:42
- F06.polygon.C2 CONTRACT=REJECT | passes/probe-matrix/b2/cells.md:43
- F06.polygon.C3 CONTRACT=OK | passes/probe-matrix/b2/cells.md:44
- F06.polygon.C4 CONTRACT=OK | passes/probe-matrix/b2/cells.md:45
- F06.polygon.C5 CONTRACT=OK | passes/probe-matrix/b2/cells.md:46
- F06.polygon.C6 CONTRACT=OK | passes/probe-matrix/b2/cells.md:47
- F06.polygon.C7 CONTRACT=NA | passes/probe-matrix/b2/cells.md:48
- F06.edge_insets.C1 CONTRACT=REJECT | passes/probe-matrix/b2/cells.md:49
- F06.edge_insets.C2 CONTRACT=REJECT | passes/probe-matrix/b2/cells.md:50
- F06.edge_insets.C3 CONTRACT=OK | passes/probe-matrix/b2/cells.md:51
- F06.edge_insets.C4 CONTRACT=OK | passes/probe-matrix/b2/cells.md:52
- F06.edge_insets.C5 CONTRACT=OK | passes/probe-matrix/b2/cells.md:53
- F06.edge_insets.C6 CONTRACT=OK | passes/probe-matrix/b2/cells.md:54
- F06.edge_insets.C7 CONTRACT=NA | passes/probe-matrix/b2/cells.md:55
- F06.C8 CONTRACT=OK | passes/probe-matrix/b2/cells.md:56
- F06.C9 CONTRACT=OK | passes/probe-matrix/b2/cells.md:57
- F06.C10 CONTRACT=OK | passes/probe-matrix/b2/cells.md:58
- F06.C11 CONTRACT=WRONG | passes/probe-matrix/b2/cells.md:59
- F06.C12 CONTRACT=NA | passes/probe-matrix/b2/cells.md:60
- F06.C13 CONTRACT=NA | passes/probe-matrix/b2/cells.md:61
