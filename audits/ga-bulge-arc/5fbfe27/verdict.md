# Verdict: ga-bulge-arc

Cross-comparator report for unit ga-bulge-arc (audits/units.json id ga-bulge-arc, card wiki/sources/mod-geometry.md). Kernel commit 5fbfe271437e2935ca31dc5a17bc62be059c8589. Report file audits/ga-bulge-arc/5fbfe27/verdict.md.

## Scope

- Inputs read in full: internal.md (Format: staged-index-v2), passes/<id>/report.md for the eight passes, passes/probe-matrix/b1/cells.md through b5/cells.md, research.md, verify.md, na-justified.md, and lessons.md (Kernel Design Tree plus every LES- record).
- No probe was run in this stage. Every runtime claim cites a measured line that verify.md already cites, from audits/ga-bulge-arc/5fbfe27/evidence/.
- nscad/ and the NSCAD_WIKI repository were not modified.

## Method

- Every item compares the verified NSCAD behaviour with the external 2D CAD systems and geometric kernels quoted in research.md. No external behaviour is used that research.md does not quote.
- Verification status is carried forward from verify.md. verify.md:110 records that no verdict is CONTRADICTED. No INSUFFICIENT_EVIDENCE row is treated as established fact.
- Five fixed criteria are applied to every item: mathematical correctness; numerical stability and determinism; 2D CAD scale (1e-6 m to 1e8 m coordinate envelope); kernel simplicity; Kernel Design Tree consistency.
- Kernel Design Tree branches 4.2, 4.3 and 4.4 are pending, so they carry no contract and are never cited. A covering non-pending branch is cited with a Tree source tag in the Tree line of the item; an item without such a branch carries the line Tree: none - <reason>.
- Commands that produced the cited measured lines, as named in verify.md:15-22 and recorded in evidence/vf_gba_*.commands.txt:
  - python3 scripts/run_probe.py --driver /tmp/vf_gba_w1.cpp --evidence-dir audits/ga-bulge-arc/5fbfe27/evidence --name vf_gba_w1
  - python3 scripts/run_probe.py --driver /tmp/vf_gba_call.cpp --evidence-dir audits/ga-bulge-arc/5fbfe27/evidence --name vf_gba_call
  - python3 scripts/run_probe.py --driver /tmp/vf_gba_ref.cpp --evidence-dir audits/ga-bulge-arc/5fbfe27/evidence --name vf_gba_ref
  - python3 scripts/run_probe.py --driver /tmp/vf_gba_sign.cpp --evidence-dir audits/ga-bulge-arc/5fbfe27/evidence --name vf_gba_sign
  - python3 scripts/run_probe.py --driver /tmp/vf_gba_gap.cpp --evidence-dir audits/ga-bulge-arc/5fbfe27/evidence --name vf_gba_gap
  - python3 scripts/ref_oracle.py --spec /tmp/vf_gba_oracle.json --evidence-dir audits/ga-bulge-arc/5fbfe27/evidence --name vf_gba_oracle
  - python3 scripts/ref_oracle.py --spec /tmp/vf_gba_angles.json --evidence-dir audits/ga-bulge-arc/5fbfe27/evidence --name vf_gba_angles
  - python3 scripts/ref_oracle.py --spec /tmp/vf_gba_len.json --evidence-dir audits/ga-bulge-arc/5fbfe27/evidence --name vf_gba_len
- Every cited probe printed IDENTICAL bodies at -O0 and -O2 (verify.md:7).

## Item 1 - bulge_kind classifies by sagitta against GEOMETRIC_EPS and rejects non-finite input

**Verdict:** CORRECT

**Difference:** cleaner_in_nscad. Autodesk DXF states that a bulge of 0 is a straight segment and a bulge of 1 is a semicircle (research.md:68-70, https://damassets.autodesk.net/content/dam/autodesk/www/developer-network/platform-technologies/autocad-dxf-archive/acad_r12_dxf.pdf). ezdxf treats abs(bulge) < 1e-6 as straight and refuses a zero bulge with ValueError (research.md:72-78, https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/bulge.py). NSCAD classifies from the physical sagitta s = |bulge| * chord / 2 against GEOMETRIC_EPS, so a small bulge on a long chord stays an arc when the sagitta exceeds 1e-6 m. That threshold is a documented design choice grounded in the header and in Tree-1.1.

**Criteria:**

- Mathematical correctness: on (0,0)-(2,0) a NaN bulge, a +Inf bulge and a -Inf bulge all return kind 2 (Degenerate). The unit semicircle returns kind 1 (Arc). Chord (0,0)-(2,0) with bulge 1e-7 returns kind 0 (Straight).
- Numerical stability and determinism: the three drives are identical at -O0 and -O2.
- 2D CAD scale: GEOMETRIC_EPS is the 1e-6 m same-point distance. The envelope semicircle on (-1e8,0)-(1e8,0) with bulge 1 returns kind 1.
- Kernel simplicity: one classifier is the shared gate for every bulge consumer.
- Kernel Design Tree consistency: Tree-1.1 requires a dimensioned length tolerance; Tree-2.1 requires non-finite rejection before numeric comparison. Both are followed on the measured drives.

**Tree:** EV:SOURCE Tree-1.1 (non-pending, followed). EV:SOURCE Tree-2.1 (non-pending, followed).

**Evidence:** EV:CELL F05.bulge.C1 evidence/vf_gba_w1 EV:CELL F05.bulge.C2 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:13-14 EV:MEASURED evidence/vf_gba_w1-O2.txt:13-14 EV:MEASURED evidence/vf_gba_w1-O0.txt:36 EV:MEASURED evidence/vf_gba_w1-O2.txt:36 EV:MEASURED evidence/vf_gba_w1-O0.txt:38-39 EV:MEASURED evidence/vf_gba_w1-O2.txt:38-39 EV:SOURCE nscad/include/nscad/geometry.hpp:416-422 EV:SOURCE nscad/src/geometry/Geometry.cpp:473-488 EV:SOURCE nscad/include/nscad/policy.hpp:26 EV:SOURCE Tree-1.1 EV:SOURCE Tree-2.1

**Sources:** internal.md:15-17; passes/probe-matrix/b1/cells.md:6-31; passes/oracle-math/report.md:18; passes/siblings/report.md:15; verify.md:31-32, verify.md:67-69, verify.md:82 (VERIFIED classification on the same non-finite drives); research.md:68-78, research.md:484-486.

## Item 2 - is_arc_bulge is true if and only if bulge_kind is Arc

**Verdict:** CORRECT

**Difference:** design_choice. DXF and GEOS publish binary or local classifications (zero bulge versus non-zero; collinear versus circular) and no researched system publishes a named Arc predicate beside a three-way kind (research.md:68-70, https://damassets.autodesk.net/content/dam/autodesk/www/developer-network/platform-technologies/autocad-dxf-archive/acad_r12_dxf.pdf; research.md:93-97, https://libgeos.org/doxygen/classgeos_1_1geom_1_1CircularArc.html; research.md:507-509). NSCAD derives the boolean from bulge_kind, which matches the header.

**Criteria:**

- Mathematical correctness: on (0,0)-(2,0) with a NaN bulge, is_arc_bulge returns 0 while kind is 2. The unit semicircle is the Arc case used by the finite family measurements.
- Numerical stability and determinism: identical at -O0 and -O2.
- 2D CAD scale: the predicate inherits the sagitta rule of Item 1, including the envelope semicircle of Item 1.
- Kernel simplicity: one comparison against BulgeKind::Arc keeps the boolean from inventing a second threshold.
- Kernel Design Tree consistency: Tree-1.3 asks sibling predicates to share one helper. is_arc_bulge calls bulge_kind.

**Tree:** EV:SOURCE Tree-1.3 (non-pending, followed).

**Evidence:** EV:MEASURED evidence/vf_gba_w1-O0.txt:13 EV:MEASURED evidence/vf_gba_w1-O2.txt:13 EV:MEASURED evidence/vf_gba_w1-O0.txt:36 EV:MEASURED evidence/vf_gba_w1-O2.txt:36 EV:SOURCE nscad/include/nscad/geometry.hpp:562-563 EV:SOURCE nscad/src/geometry/Geometry.cpp:491-492 EV:SOURCE Tree-1.3

**Sources:** internal.md:15-17; passes/probe-matrix/b1/cells.md:34-40; passes/oracle-math/report.md:19; passes/siblings/report.md:16; verify.md:31 (VERIFIED is_arc=0 on the NaN bulge); research.md:68-70, research.md:93-97, research.md:507-509.

## Item 3 - bulge_arc converts a finite DXF bulge and rejects a non-finite bulge

**Verdict:** CORRECT

**Difference:** design_choice. DXF defines bulge as tan(sweep/4), negative when the arc runs clockwise, with magnitude 2*h/d (research.md:68-70, research.md:166-168, https://damassets.autodesk.net/content/dam/autodesk/www/developer-network/platform-technologies/autocad-dxf-archive/acad_r12_dxf.pdf). ezdxf returns centre, start angle, end angle and radius, and swaps the angles for a negative bulge so the returned arc is always counter-clockwise (research.md:113-125, https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/bulge.py). NSCAD keeps a signed sweep 4*atan(bulge) and places a positive bulge on the right of p1 to p2. ezdxf returns a degenerate radius-0 arc for a zero-length chord (research.md:128-130). The header classifies a chord at most GEOMETRIC_EPS as Degenerate; this item does not treat an unmeasured zero-chord return as established.

**Criteria:**

- Mathematical correctness: unit semicircle radius 1, centre (1,0), midpoint (1,-1), all abs 0 ulp 0 against the oracle. Half-arc bulge 0.5 radius 1.25, centre (1, 0.75), midpoint (1, -0.5), all abs 0. A NaN bulge returns arc_hit 0.
- Numerical stability and determinism: identical at -O0 and -O2.
- 2D CAD scale: the envelope semicircle of Item 1 is classified Arc; the finite conversion of the unit and half arcs is exact on the measured oracle cases.
- Kernel simplicity: one conversion formula is shared by every consumer.
- Kernel Design Tree consistency: Tree-2.1 and Tree-2.2 require rejection of non-finite input and an explicit failure. bulge_arc returns false on the measured NaN bulge.

**Tree:** EV:SOURCE Tree-2.1 (non-pending, followed). EV:SOURCE Tree-2.2 (non-pending, followed).

**Evidence:** EV:MEASURED evidence/vf_gba_ref-O0.txt:13-14 EV:MEASURED evidence/vf_gba_ref-O2.txt:13-14 EV:REFERENCE evidence/vf_gba_oracle.ref.txt:13-17 EV:REFERENCE evidence/vf_gba_oracle.ref.txt:24-28 EV:MEASURED evidence/vf_gba_w1-O0.txt:13 EV:MEASURED evidence/vf_gba_w1-O2.txt:13 EV:SOURCE nscad/include/nscad/geometry.hpp:403-414 EV:SOURCE nscad/include/nscad/geometry.hpp:564-568 EV:SOURCE nscad/src/geometry/Geometry.cpp:495-531 EV:SOURCE Tree-2.1 EV:SOURCE Tree-2.2

**Sources:** internal.md:16-17; passes/probe-matrix/b2/cells.md:6-15; passes/oracle-math/report.md:20; passes/siblings/report.md:17; verify.md:31, verify.md:39 (VERIFIED reject and finite midpoint of the same conversion); research.md:68-70, research.md:113-130, research.md:166-168.

## Item 4 - bulge_to_arc maps start and end angles into [0, 2 pi)

**Verdict:** CORRECT

**Difference:** design_choice. ezdxf always describes a counter-clockwise arc and swaps start and end for a negative bulge (research.md:122-125, https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/bulge.py). Qt uses degrees and a signed sweep (research.md:193-194, https://doc.qt.io/qt-6/QPainterPath.html). NSCAD keeps the signed sweep of bulge_arc. The bulge_to_arc header states that the end angle is normalized to [0, 2 pi). The BulgeArc comment places start_angle in [0, 2 pi).

**Criteria:**

- Mathematical correctness: unit semicircle start 3.1415926535897931 abs 1.22465e-16 ulp 0, end 0 abs 0. Half-arc start 3.7850937623830774 ulp 1, end 5.639684198386302 ulp 0, both WITHIN.
- Numerical stability and determinism: identical at -O0 and -O2. The angles come from normalize_angle, the Tree-1.4 reduction path.
- 2D CAD scale: the measured angles are inside [0, 2 pi) on the unit and half arcs.
- Kernel simplicity: bulge_to_arc reuses bulge_arc and normalize_angle.
- Kernel Design Tree consistency: Tree-1.4 and Tree-4.1.3 require Payne-Hanek reduction into [0, TWO_PI). The measured start 3.1415926535897931 and end 0 on the unit semicircle sit in that interval.

**Tree:** EV:SOURCE Tree-1.4 (non-pending, followed). EV:SOURCE Tree-4.1.3 (non-pending, followed).

**Evidence:** EV:MEASURED evidence/vf_gba_ref-O0.txt:13-14 EV:MEASURED evidence/vf_gba_ref-O2.txt:13-14 EV:REFERENCE evidence/vf_gba_angles.ref.txt:10-12 EV:REFERENCE evidence/vf_gba_angles.ref.txt:17-19 EV:SOURCE nscad/include/nscad/geometry.hpp:411 EV:SOURCE nscad/include/nscad/geometry.hpp:590-594 EV:SOURCE nscad/src/geometry/Geometry.cpp:523 EV:SOURCE nscad/src/geometry/Geometry.cpp:534-545 EV:SOURCE nscad/src/geometry/Geometry.cpp:305-370 EV:SOURCE LES-GEOMETRY-013 EV:SOURCE Tree-1.4 EV:SOURCE Tree-4.1.3

**Sources:** internal.md:16-17; passes/probe-matrix/b3/cells.md:6-15; passes/oracle-math/report.md:21; passes/lessons/report.md:21; verify.md:85 (end 0 on the unit semicircle); research.md:122-125, research.md:193-194.

## Item 5 - finite arc midpoint, length, segment area and ring area match the closed forms

**Verdict:** CORRECT

**Difference:** cleaner_in_nscad. GEOS documents arc midpoint, arc length and the area enclosed by the arc and its chord (research.md:209-210, research.md:241-242, research.md:291-292, https://libgeos.org/doxygen/classgeos_1_1geom_1_1CircularArc.html). Clipper2, Shapely and Boost.Geometry document signed polygon area and orientation, and no researched source states an exact analytic mixed line-and-arc ring formula (research.md:315-347, https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h, https://shapely.readthedocs.io/en/stable/manual.html, https://raw.githubusercontent.com/boostorg/geometry/develop/doc/reference/algorithms/area.qbk; research.md:491-495). NSCAD returns the analytic arc midpoint, radius times absolute sweep, signed circular-segment area, and shoelace plus segment areas. On the measured finite inputs those values match the oracle or the closed form.

**Criteria:**

- Mathematical correctness: unit semicircle midpoint (1,-1) abs 0, length 3.1415926535897931 abs 1.22465e-16 ulp 0, area 1.5707963267948966 abs 0. Negative semicircle area -1.5707963267948966. Zero-bulge square ring 4 abs 0 against signed_area and the oracle. Semicircle square ring 5.5707963267948966 abs 0. Donut ring 3.1415926535897931 abs 0. Envelope chord (-1e8,0)-(1e8,0) bulge 1: midpoint (50000000,-50000000), length 157079632.67948964, area 3926990816987241.5. Swap of arguments with negated bulge keeps the midpoint and length and flips the area sign.
- Numerical stability and determinism: identical at -O0 and -O2.
- 2D CAD scale: the envelope semicircle stays finite and classified Arc. Sagitta at bulge 1e-7 on chord 2 returns the documented Straight fallback: midpoint (1,0), length 2, area 0.
- Kernel simplicity: F05, F06 and F07 share bulge_arc; F08 adds signed_area to the segment areas.
- Kernel Design Tree consistency: Tree-3.1 requires sibling agreement on valid finite inputs. The measured finite family agrees.

**Tree:** EV:SOURCE Tree-3.1 (non-pending, followed on the finite drives). EV:SOURCE Tree-1.1 (non-pending, followed on the sagitta threshold).

**Evidence:** EV:MEASURED evidence/vf_gba_w1-O0.txt:33 EV:MEASURED evidence/vf_gba_w1-O2.txt:33 EV:MEASURED evidence/vf_gba_w1-O0.txt:36-39 EV:MEASURED evidence/vf_gba_w1-O2.txt:36-39 EV:MEASURED evidence/vf_gba_ref-O0.txt:13-17 EV:MEASURED evidence/vf_gba_ref-O2.txt:13-17 EV:MEASURED evidence/vf_gba_sign-O0.txt:13 EV:MEASURED evidence/vf_gba_sign-O2.txt:13 EV:MEASURED evidence/vf_gba_sign-O0.txt:15 EV:MEASURED evidence/vf_gba_sign-O2.txt:15 EV:REFERENCE evidence/vf_gba_oracle.ref.txt:16-17 EV:REFERENCE evidence/vf_gba_oracle.ref.txt:31 EV:REFERENCE evidence/vf_gba_len.ref.txt:13 EV:REFERENCE evidence/vf_gba_angles.ref.txt:10-13 EV:PROPERTY evidence/vf_gba_ref-O0.txt:16-17 EV:PROPERTY evidence/vf_gba_ref-O2.txt:16-17 EV:SOURCE nscad/include/nscad/geometry.hpp:569-581 EV:SOURCE nscad/src/geometry/Geometry.cpp:548-597 EV:SOURCE Tree-3.1 EV:SOURCE Tree-1.1

**Sources:** internal.md:52-55; passes/oracle-math/report.md:22-25; passes/siblings/report.md:19-22; verify.md:39, verify.md:41, verify.md:43, verify.md:45, verify.md:67-69 (all VERIFIED); research.md:209-210, research.md:241-242, research.md:291-292, research.md:315-347, research.md:491-495.

## Item 6 - a null size-0 span returns 0, matching the empty span

**Verdict:** CORRECT

**Difference:** design_choice. Clipper2 returns 0.0 for a path with fewer than three points (research.md:317-318, https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h). NSCAD returns 0 for a finite span shorter than 2, and a std::span built from a null pointer with size 0 returns the same 0 as the empty span. The header states the ring rule for pts and bulges and does not name the null pointer; the measured size-0 result equals the empty-span result, so the null size-0 drive is the empty-span case.

**Criteria:**

- Mathematical correctness: pts null size 0 returns 0, identical to the empty span. bulges null size 0 on the two-point ring returns 0, identical to the empty bulges span. Both-null returns 0.
- Numerical stability and determinism: identical at -O0 and -O2.
- 2D CAD scale: the drive is a size check, independent of coordinate magnitude.
- Kernel simplicity: size 0 needs no extra pointer test beyond the n < 2 return.
- Kernel Design Tree consistency: Tree: none for a null size-0 span; the covering unit branch is pending, and the measured result matches the finite short-span return.

**Tree:** Tree: none - no non-pending branch names a null std::span; branches 4.2-4.4 are pending.

**Evidence:** EV:CELL F08.pts.C7 evidence/vf_gba_gap EV:CELL F08.bulges.C7 evidence/vf_gba_gap EV:MEASURED evidence/vf_gba_gap-O0.txt:13-14 EV:MEASURED evidence/vf_gba_gap-O2.txt:13-14 EV:MEASURED evidence/vf_gba_w1-O0.txt:32 EV:MEASURED evidence/vf_gba_w1-O2.txt:32 EV:SOURCE nscad/src/geometry/Geometry.cpp:589-591 EV:SOURCE nscad/include/nscad/geometry.hpp:578-581

**Sources:** passes/probe-matrix/b5/cells.md:40, passes/probe-matrix/b5/cells.md:47 (NA_SCRIPT); verify.md:91-96 (gap measured, VERIFIED); research.md:317-318, https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h.

## Item 7 - bulge_midpoint returns the finite chord midpoint on a NaN or Inf bulge

**Verdict:** DEFECT

**Difference:** clear_defect. undocumented contract. The header states the arc midpoint, or the chord midpoint when the segment has no arc, and does not name a NaN or Inf bulge (nscad/include/nscad/geometry.hpp:569-571). bulge_kind classifies that input Degenerate and bulge_arc rejects it. GEOS documents the arc midpoint as a curve quantity (research.md:209-210, https://libgeos.org/doxygen/classgeos_1_1geom_1_1CircularArc.html). No researched system documents a finite chord midpoint for a non-finite bulge (research.md:475-482). Tree-2.2 and LES-INTERNAL-002 forbid a finite sentinel on non-finite input.

**Criteria:**

- Mathematical correctness: on (0,0)-(2,0) a NaN bulge returns midpoint (1,0) with val_finite=1, while kind is 2 and arc_hit is 0. +Inf and -Inf return the same finite midpoint (1,0).
- Numerical stability and determinism: identical at -O0 and -O2.
- 2D CAD scale: the finite fallback is independent of the 1e8 m envelope; a poisoned bulge still yields a legal-looking point.
- Kernel simplicity: returning a quiet NaN point on Degenerate non-finite input is one extra gate beside the existing chord fallback for finite Straight and short-chord cases.
- Kernel Design Tree consistency: Tree-2.2 and Tree-3.1 are contradicted. F01-F04 reject the same input; F05 publishes a finite point.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted). EV:SOURCE Tree-3.1 (non-pending, contradicted).

**Evidence:** EV:CELL F05.bulge.C1 evidence/vf_gba_w1 EV:CELL F05.bulge.C2 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:13-14 EV:MEASURED evidence/vf_gba_w1-O2.txt:13-14 EV:SOURCE nscad/include/nscad/geometry.hpp:569-571 EV:SOURCE nscad/src/geometry/Geometry.cpp:548-553 EV:SOURCE LES-INTERNAL-002 EV:SOURCE Tree-2.2 EV:SOURCE Tree-3.1

**Sources:** internal.md:33-34, internal.md:58, internal.md:66; passes/probe-matrix/b4/cells.md:21-22; passes/siblings/report.md:37; passes/copy-sweep/report.md:25; verify.md:31-32, verify.md:40, verify.md:49 (all VERIFIED); research.md:209-210, research.md:475-482.

## Item 8 - bulge_segment_length returns the finite chord length on a NaN or Inf bulge

**Verdict:** DEFECT

**Difference:** clear_defect. undocumented contract. The header states the arc length, or the chord length, and does not name a NaN or Inf bulge (nscad/include/nscad/geometry.hpp:572-573). GEOS documents "Return the length of the arc." (research.md:241-242, https://libgeos.org/doxygen/classgeos_1_1geom_1_1CircularArc.html). On the measured non-finite bulge the classification siblings reject and the length is the finite chord 2.

**Criteria:**

- Mathematical correctness: NaN bulge returns length 2 with val_finite=1. +Inf and -Inf return length 2. The chord oracle distance is 2 abs 0, which is the Straight length, while kind is Degenerate.
- Numerical stability and determinism: identical at -O0 and -O2.
- 2D CAD scale: a poisoned bulge still yields a legal length inside any envelope.
- Kernel simplicity: a quiet NaN length on non-finite Degenerate input matches the sibling reject of F01-F04.
- Kernel Design Tree consistency: Tree-2.2 and Tree-3.1 are contradicted.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted). EV:SOURCE Tree-3.1 (non-pending, contradicted).

**Evidence:** EV:CELL F06.bulge.C1 evidence/vf_gba_w1 EV:CELL F06.bulge.C2 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:15-16 EV:MEASURED evidence/vf_gba_w1-O2.txt:15-16 EV:REFERENCE evidence/vf_gba_oracle.ref.txt:34 EV:SOURCE nscad/include/nscad/geometry.hpp:572-573 EV:SOURCE nscad/src/geometry/Geometry.cpp:556-561 EV:SOURCE LES-INTERNAL-002 EV:SOURCE Tree-2.2 EV:SOURCE Tree-3.1

**Sources:** internal.md:35-36, internal.md:59, internal.md:70; passes/probe-matrix/b4/cells.md:48-49; passes/siblings/report.md:38; passes/copy-sweep/report.md:28; verify.md:33, verify.md:42, verify.md:53 (all VERIFIED); research.md:241-242, research.md:475-482.

## Item 9 - bulge_segment_area returns the finite sentinel 0 on NaN or Inf input

**Verdict:** DEFECT

**Difference:** clear_defect. undocumented contract. The header states 0 when the segment has no arc and does not name NaN or Inf (nscad/include/nscad/geometry.hpp:574-576). GEOS documents the enclosed arc-chord area (research.md:291-292, https://libgeos.org/doxygen/classgeos_1_1geom_1_1CircularArc.html). On a NaN point the midpoint and the length of the same input are NaN, while the area is 0. On a NaN or Inf bulge the area is 0 while kind is Degenerate.

**Criteria:**

- Mathematical correctness: NaN p1.x returns area 0 with mid_x nan and length nan. NaN p1.y, Inf p1, NaN p2 and Inf p2 all return area 0. NaN bulge returns area 0 with val_finite=1. +Inf and -Inf bulge return area 0.
- Numerical stability and determinism: identical at -O0 and -O2.
- 2D CAD scale: a poisoned coordinate still yields a legal area 0.
- Kernel simplicity: quiet NaN on non-finite input aligns F07 with F05 and F06 on the same point drives.
- Kernel Design Tree consistency: Tree-2.2, Tree-3.1 and LES-INTERNAL-002 are contradicted.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted). EV:SOURCE Tree-3.1 (non-pending, contradicted).

**Evidence:** EV:CELL F07.p1.C1 evidence/vf_gba_w1 EV:CELL F07.p1.C2 evidence/vf_gba_w1 EV:CELL F07.p2.C1 evidence/vf_gba_w1 EV:CELL F07.p2.C2 evidence/vf_gba_w1 EV:CELL F07.bulge.C1 evidence/vf_gba_w1 EV:CELL F07.bulge.C2 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:17-22 EV:MEASURED evidence/vf_gba_w1-O2.txt:17-22 EV:MEASURED evidence/vf_gba_sign-O0.txt:14 EV:MEASURED evidence/vf_gba_sign-O2.txt:14 EV:SOURCE nscad/include/nscad/geometry.hpp:574-576 EV:SOURCE nscad/src/geometry/Geometry.cpp:564-567 EV:SOURCE LES-INTERNAL-002 EV:SOURCE Tree-2.2 EV:SOURCE Tree-3.1

**Sources:** internal.md:37-44, internal.md:60, internal.md:69; passes/probe-matrix/b5/cells.md:7-22; passes/siblings/report.md:39; passes/copy-sweep/report.md:27; verify.md:34, verify.md:44, verify.md:54 (all VERIFIED); research.md:291-292, research.md:475-482.

## Item 10 - bulge_segment_area returns 0 when a DBL_MAX or 1e300 input overflows the arc

**Verdict:** DEFECT

**Difference:** clear_defect. undocumented contract. The header states 0 when the segment has no arc (nscad/include/nscad/geometry.hpp:574-576). On a 1e300 bulge, kind is Arc (huge_kind=1) and the area is 0. Open CASCADE treats abs(R) > 1e100 as infinite (research.md:442-443, https://occt3d.com/dev/doc/refman/html/class_precision.html). Clipper2 reports a range error and returns an empty path (research.md:356-360). LES-GEOMETRY-008 requires quiet NaN when a computed length is non-finite, rather than the short-vector sentinel. The header of bulge_arc documents overflow as a failed conversion; F07 then publishes the finite sentinel 0. Tree-2.2 forbids that sentinel, so the header fallback is not a design choice grounded in Tree-2.2.

**Criteria:**

- Mathematical correctness: DBL_MAX p1.x returns area 0 while the length of the same input is +Inf and the midpoint x is 8.9884656743115785e+307. DBL_MAX p2, DBL_MAX bulge and 1e300 bulge all return area 0. huge_kind=1 shows the 1e300 bulge is still classified Arc.
- Numerical stability and determinism: identical at -O0 and -O2. The three fallback siblings disagree on the DBL_MAX endpoint: midpoint finite, length +Inf, area 0.
- 2D CAD scale: DBL_MAX and 1e300 sit outside the 1e8 m envelope. The envelope chord (-1e8,0)-(1e8,0) with bulge 1 still returns the finite area 15707963267948966. The overflow path is the one LES-GEOMETRY-008 names.
- Kernel simplicity: quiet NaN on overflow matches the explicit failure of bulge_arc.
- Kernel Design Tree consistency: Tree-2.2, Tree-3.1 and LES-GEOMETRY-008 are contradicted.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted). EV:SOURCE Tree-3.1 (non-pending, contradicted).

**Evidence:** EV:CELL F07.p1.C5 evidence/vf_gba_w1 EV:CELL F07.p2.C5 evidence/vf_gba_w1 EV:CELL F07.bulge.C5 evidence/vf_gba_w1 EV:CELL F07.C10 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:23-26 EV:MEASURED evidence/vf_gba_w1-O2.txt:23-26 EV:MEASURED evidence/vf_gba_sign-O0.txt:14 EV:MEASURED evidence/vf_gba_sign-O2.txt:14 EV:SOURCE nscad/include/nscad/geometry.hpp:564-568 EV:SOURCE nscad/include/nscad/geometry.hpp:574-576 EV:SOURCE nscad/src/geometry/Geometry.cpp:564-567 EV:SOURCE LES-GEOMETRY-008 EV:SOURCE LES-INTERNAL-002 EV:SOURCE Tree-2.2 EV:SOURCE Tree-3.1

**Sources:** internal.md:39, internal.md:42, internal.md:45-46, internal.md:60; passes/probe-matrix/b5/cells.md:11, passes/probe-matrix/b5/cells.md:18, passes/probe-matrix/b5/cells.md:25, passes/probe-matrix/b5/cells.md:30; verify.md:35, verify.md:70-72 (VERIFIED); research.md:356-360, https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h; research.md:442-443, https://occt3d.com/dev/doc/refman/html/class_precision.html.

## Item 11 - bulge_ring_signed_area absorbs a NaN or Inf bulge as a zero segment

**Verdict:** DEFECT

**Difference:** clear_defect. undocumented contract. The header states that a missing bulge reads as 0 and does not name a non-finite bulge (nscad/include/nscad/geometry.hpp:578-581). A NaN, +Inf or -Inf bulge in the two-point ring is absorbed as segment area 0, so the ring stays at the one-semicircle value 1.5707963267948966. A NaN first bulge on the unit square returns 4, equal to the zero-bulge ring. Clipper2 returns 0 for a short polygon (research.md:317-318, https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h); that rule does not license absorbing a poisoned bulge as a straight segment.

**Criteria:**

- Mathematical correctness: two-point ring with bulges (nan,1) or (1,nan) returns 1.5707963267948966. The same holds for +Inf and -Inf in either slot. Unit square with a NaN first bulge returns 4, equal to the zero-bulge ring.
- Numerical stability and determinism: identical at -O0 and -O2.
- 2D CAD scale: a poisoned bulge on an otherwise finite ring still yields a legal area.
- Kernel simplicity: scanning each used bulge for finiteness before adding the segment area is one gate.
- Kernel Design Tree consistency: Tree-2.1 requires shoelace area to reject non-finite input. Tree-2.2 forbids the silent zero. Both are contradicted.

**Tree:** EV:SOURCE Tree-2.1 (non-pending, contradicted). EV:SOURCE Tree-2.2 (non-pending, contradicted).

**Evidence:** EV:CELL F08.bulges.C1 evidence/vf_gba_w1 EV:CELL F08.bulges.C2 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:28-30 EV:MEASURED evidence/vf_gba_w1-O2.txt:28-30 EV:MEASURED evidence/vf_gba_w1-O0.txt:33 EV:MEASURED evidence/vf_gba_w1-O2.txt:33 EV:SOURCE nscad/include/nscad/geometry.hpp:578-581 EV:SOURCE nscad/src/geometry/Geometry.cpp:587-596 EV:SOURCE LES-INTERNAL-002 EV:SOURCE Tree-2.1 EV:SOURCE Tree-2.2

**Sources:** internal.md:48-49, internal.md:61, internal.md:67; passes/probe-matrix/b5/cells.md:41-42; passes/siblings/report.md:40; passes/copy-sweep/report.md:26; verify.md:37, verify.md:46, verify.md:55 (all VERIFIED); research.md:317-318, research.md:475-482. F08.bulges.C5 is Item 20.

## Item 12 - a one-point NaN span returns ring area 0 while signed_area returns NaN

**Verdict:** DEFECT

**Difference:** clear_defect. undocumented contract. Geometry::signed_area documents quiet NaN for any NaN or Inf vertex, including a span shorter than 3 (nscad/include/nscad/geometry.hpp:527-530). bulge_ring_signed_area returns 0 when n < 2 before that scan (nscad/src/geometry/Geometry.cpp:589-591). LES-GEOMETRY-018 requires the stricter NaN rule to be documented when two signed-area entry points differ. The ring header states neither the n < 2 return nor the non-finite rule. Clipper2 returns 0 for a path with fewer than three points (research.md:317-318, https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h).

**Criteria:**

- Mathematical correctness: one-point NaN span returns ring 0 while signed_area returns nan. Two-point NaN span returns nan on both functions.
- Numerical stability and determinism: identical at -O0 and -O2.
- 2D CAD scale: the short-span gate fires before any coordinate magnitude test.
- Kernel simplicity: scanning vertices with finite_pt before the n < 2 return aligns F08 with signed_area.
- Kernel Design Tree consistency: Tree-2.1 names shoelace area among the gates that reject non-finite input. Tree-4.1.3 records the signed_area NaN contract. Both are contradicted on the one-point NaN span.

**Tree:** EV:SOURCE Tree-2.1 (non-pending, contradicted). EV:SOURCE Tree-4.1.3 (non-pending, contradicted).

**Evidence:** EV:MEASURED evidence/vf_gba_w1-O0.txt:34-35 EV:MEASURED evidence/vf_gba_w1-O2.txt:34-35 EV:SOURCE nscad/include/nscad/geometry.hpp:527-530 EV:SOURCE nscad/include/nscad/geometry.hpp:578-581 EV:SOURCE nscad/src/geometry/Geometry.cpp:276-284 EV:SOURCE nscad/src/geometry/Geometry.cpp:587-593 EV:SOURCE LES-GEOMETRY-018 EV:SOURCE Tree-2.1 EV:SOURCE Tree-4.1.3

**Sources:** internal.md:62; passes/siblings/report.md:41; passes/lessons/report.md:26; verify.md:47 (VERIFIED); research.md:317-318.

## Item 13 - bulge_ring_signed_area ignores an excess NaN or Inf bulge past the vertex count

**Verdict:** DEFECT

**Difference:** clear_defect. undocumented contract. The header states that bulges is empty or has one value per point and that a missing value reads as 0; it does not state the excess-span rule (nscad/include/nscad/geometry.hpp:578-581). LES-GEOMETRY-017 requires a span-validated API to scan the whole span. An excess NaN, +Inf or -Inf bulge past two vertices leaves the ring at 3.1415926535897931. An excess NaN after four square points and four finite bulges leaves 5.5707963267948966.

**Criteria:**

- Mathematical correctness: base_n=2 base_out=3.1415926535897931; over_nan, over_pinf and over_ninf keep that same value. Square semicircle ring with an excess NaN stays 5.5707963267948966.
- Numerical stability and determinism: identical at -O0 and -O2.
- 2D CAD scale: the ignored entry is a count error, independent of the envelope.
- Kernel simplicity: looping the full bulges span is the same rule already used by offset_polygon_variable.
- Kernel Design Tree consistency: LES-GEOMETRY-017 and Tree-2.1 are contradicted. The loop stops at i < n && i < bulges.size().

**Tree:** EV:SOURCE Tree-2.1 (non-pending, contradicted).

**Evidence:** EV:CELL F08.C11 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:31 EV:MEASURED evidence/vf_gba_w1-O2.txt:31 EV:MEASURED evidence/vf_gba_w1-O0.txt:33 EV:MEASURED evidence/vf_gba_w1-O2.txt:33 EV:PROPERTY evidence/vf_gba_ref-O0.txt:17 EV:PROPERTY evidence/vf_gba_ref-O2.txt:17 EV:SOURCE nscad/include/nscad/geometry.hpp:578-581 EV:SOURCE nscad/src/geometry/Geometry.cpp:594-596 EV:SOURCE LES-GEOMETRY-017 EV:SOURCE Tree-2.1

**Sources:** internal.md:51, internal.md:63, internal.md:68; passes/probe-matrix/b5/cells.md:51; passes/siblings/report.md:42; passes/copy-sweep/report.md:26; passes/lessons/report.md:25; verify.md:38, verify.md:48, verify.md:56 (all VERIFIED); research.md:475-482. No researched system documents an excess-bulge rule for a mixed ring.

## Item 14 - a two-point ring with a DBL_MAX vertex returns 0

**Verdict:** DEFECT

**Difference:** clear_defect. undocumented contract. The header states the signed ring area and does not name overflow (nscad/include/nscad/geometry.hpp:578-581). The two-point ring with bulges (1,1) and a DBL_MAX second vertex returns 0. The envelope two-point ring (-1e8,0)-(1e8,0) with the same bulges returns 31415926535897932. LES-GEOMETRY-008 and Tree-2.2 require an explicit non-finite failure when a computed quantity overflows, rather than the finite sentinel 0. Open CASCADE treats abs(R) > 1e100 as infinite (research.md:442-443, https://occt3d.com/dev/doc/refman/html/class_precision.html).

**Criteria:**

- Mathematical correctness: dmax_out=0 on F08.pts.C5. The same cell at MAX_COORDINATE returns 31415926535897932.
- Numerical stability and determinism: identical at -O0 and -O2.
- 2D CAD scale: MAX_COORDINATE stays finite; DBL_MAX collapses to 0.
- Kernel simplicity: returning quiet NaN when signed_area or a segment area is non-finite is one check after the accumulation.
- Kernel Design Tree consistency: Tree-2.2 and LES-GEOMETRY-008 are contradicted.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted).

**Evidence:** EV:CELL F08.pts.C5 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:27 EV:MEASURED evidence/vf_gba_w1-O2.txt:27 EV:SOURCE nscad/include/nscad/geometry.hpp:578-581 EV:SOURCE nscad/src/geometry/Geometry.cpp:587-596 EV:SOURCE LES-GEOMETRY-008 EV:SOURCE Tree-2.2

**Sources:** internal.md:47; passes/probe-matrix/b5/cells.md:38; verify.md:36 (VERIFIED); research.md:442-443, https://occt3d.com/dev/doc/refman/html/class_precision.html.

## Item 15 - grip_points and snap inherit the finite chord midpoint of a NaN or Inf bulge

**Verdict:** DEFECT

**Difference:** clear_defect. undocumented contract. grip_points and snap call bulge_midpoint and publish the finite midpoint (1,0) on an in-memory open polyline (0,0)-(2,0) with a NaN or +Inf bulge. The same polyline with bulge 1 yields midpoint y=-1. add_polyline of a NaN bulge is refused (nan_id_zero=1), so the stored database path does not deliver that bulge; the in-memory CadEntity path does. GEOS documents the arc midpoint as a curve quantity (research.md:209-210, https://libgeos.org/doxygen/classgeos_1_1geom_1_1CircularArc.html). Tree-3.2 defers a copy in a future unaudited unit unless it is fixed through a shared helper. The copies sit in future units edit-grip and snap-engine.

**Criteria:**

- Mathematical correctness: NaN bulge: grip_n=3, grip midpoint (1,0), snap=1 at (1,0). +Inf bulge: the same finite midpoint. Semicircle: grip and snap y=-1.
- Numerical stability and determinism: identical at -O0 and -O2.
- 2D CAD scale: the inherited fallback is independent of the envelope.
- Kernel simplicity: fixing bulge_midpoint removes the finite sentinel at both call sites.
- Kernel Design Tree consistency: Tree-2.2 and Tree-3.2 apply. The caller copies inherit Item 7.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted). EV:SOURCE Tree-3.2 (non-pending, future-unit copies deferred).

**Evidence:** EV:MEASURED evidence/vf_gba_call-O0.txt:13-15 EV:MEASURED evidence/vf_gba_call-O2.txt:13-15 EV:MEASURED evidence/vf_gba_call-O0.txt:17 EV:MEASURED evidence/vf_gba_call-O2.txt:17 EV:SOURCE nscad/src/edit/Grip.cpp:47-48 EV:SOURCE nscad/src/snap/SnapEngine.cpp:295-296 EV:SOURCE LES-INTERNAL-002 EV:SOURCE Tree-2.2 EV:SOURCE Tree-3.2

**Sources:** internal.md:71-72, internal.md:81-84; passes/copy-sweep/report.md:31-32; passes/caller-impact/report.md:15, passes/caller-impact/report.md:20, passes/caller-impact/report.md:26-27; verify.md:50-52, verify.md:60-61 (all VERIFIED); research.md:209-210, https://libgeos.org/doxygen/classgeos_1_1geom_1_1CircularArc.html.

## Item 16 - arc_segment_bounds and CadEntity::bounds return a finite chord box for a NaN bulge

**Verdict:** DEFECT

**Difference:** clear_defect. undocumented contract. arc_segment_bounds expands the two endpoints and, when bulge_arc fails, returns that chord box (nscad/src/geometry/Geometry.cpp:630-641). CadEntity::bounds expands arc_segment_bounds for each polyline segment (nscad/src/geometry/Entity.cpp:36-42). A NaN bulge on finite (0,0)-(2,0) returns a non-empty box min (0,0) max (2,0), while the unit semicircle box has min y=-1. LES-GEOMETRY-004 and LES-GEOMETRY-007 require a box built from non-finite geometry to fail closed. Tree-3.2 defers the copies in future units ga-tessellate-curves and entity-bounds.

**Criteria:**

- Mathematical correctness: NaN bulge box_empty=0, min (0,0), max (2,0); entity box min y=0 max y=0. Semicircle box min y=-1.
- Numerical stability and determinism: identical at -O0 and -O2. +Inf bulge returns the same chord box.
- 2D CAD scale: a poisoned bulge still yields a legal finite box.
- Kernel simplicity: returning an empty Bounds2D when the bulge is non-finite matches the existing empty-box rule for non-finite corners.
- Kernel Design Tree consistency: Tree-2.2 is contradicted. The copies sit outside this unit.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted). EV:SOURCE Tree-3.2 (non-pending, future-unit copies deferred).

**Evidence:** EV:MEASURED evidence/vf_gba_call-O0.txt:13-15 EV:MEASURED evidence/vf_gba_call-O2.txt:13-15 EV:SOURCE nscad/src/geometry/Geometry.cpp:630-641 EV:SOURCE nscad/src/geometry/Entity.cpp:36-42 EV:SOURCE LES-INTERNAL-002 EV:SOURCE LES-GEOMETRY-004 EV:SOURCE LES-GEOMETRY-007 EV:SOURCE Tree-2.2 EV:SOURCE Tree-3.2

**Sources:** internal.md:64-65, internal.md:79; passes/copy-sweep/report.md:22-23; verify.md:57-58 (VERIFIED); research.md:475-482. No researched system documents a finite chord box for a non-finite bulge.

## Item 17 - tessellate_polyline ignores an excess NaN or Inf bulge

**Verdict:** DEFECT

**Difference:** clear_defect. undocumented contract. The header states that a missing bulge value reads as 0 and does not state the excess-span rule (nscad/include/nscad/geometry.hpp:583-585). A closed square with semicircle bulges tessellates to 15 points; the same ring with an excess NaN or +Inf bulge also returns 15 points. LES-GEOMETRY-017 requires the whole span to be scanned. The open two-point NaN span returns 2 points through the documented tessellate_bulge chord fallback. Tree-3.2 defers the copy in future unit ga-tessellate-curves.

**Criteria:**

- Mathematical correctness: semi_n=15, excess_nan_n=15, excess_inf_n=15, open_nan_n=2.
- Numerical stability and determinism: identical at -O0 and -O2.
- 2D CAD scale: the ignored entry is a count error.
- Kernel simplicity: scanning every bulge in the span is the same rule as Item 13.
- Kernel Design Tree consistency: LES-GEOMETRY-017 is contradicted. The function belongs to future unit ga-tessellate-curves.

**Tree:** EV:SOURCE Tree-2.1 (non-pending, contradicted). EV:SOURCE Tree-3.2 (non-pending, future-unit copy deferred).

**Evidence:** EV:MEASURED evidence/vf_gba_call-O0.txt:16 EV:MEASURED evidence/vf_gba_call-O2.txt:16 EV:SOURCE nscad/src/geometry/Geometry.cpp:610-621 EV:SOURCE nscad/include/nscad/geometry.hpp:583-585 EV:SOURCE LES-GEOMETRY-017 EV:SOURCE Tree-2.1 EV:SOURCE Tree-3.2

**Sources:** internal.md:73, internal.md:80; passes/copy-sweep/report.md:35; verify.md:59 (VERIFIED); research.md:475-482. No researched system documents an excess-bulge rule for polyline tessellation.

## Item 18 - no listed test drives the F05-F08 NaN, Inf, overflow or excess-span paths

**Verdict:** DEFECT

**Difference:** clear_defect. The existing-tests pass records that no assertion calls bulge_midpoint, bulge_segment_length, bulge_segment_area or bulge_ring_signed_area with a NaN or Inf bulge, a NaN point, or an excess NaN bulge (passes/existing-tests/report.md:23). BulgeArc_NoArcCases comments that a non-finite value makes the midpoint the chord midpoint and the area 0, while the assertions only require bulge_arc false for NaN, the chord midpoint for finite bulge 1e-13, and area 0 for bulge 0 (nscad/tests/geometry/bulge_arc_math.cpp:309-322). LES-POLICY-011 requires a driving test of the defect paths. The defect behaviour itself is VERIFIED in Items 7-14 and Item 20. No researched system is cited for this coverage gap (research.md:475-482).

**Criteria:**

- Mathematical correctness: the untested paths are the finite sentinels of Items 7-14 and Item 20.
- Numerical stability and determinism: those measured lines are identical at -O0 and -O2, so a driving test is level independent.
- 2D CAD scale: the untested paths include the envelope-adjacent overflow drives of Items 10 and 14.
- Kernel simplicity: the drives belong in the existing bulge and input-gate tests.
- Kernel Design Tree consistency: Tree-3.2 requires the pinning tests to be rewritten in the same step as the fix.

**Tree:** EV:SOURCE Tree-3.2 (non-pending, contradicted).

**Evidence:** EV:MEASURED evidence/vf_gba_w1-O0.txt:13-31 EV:MEASURED evidence/vf_gba_w1-O2.txt:13-31 EV:SOURCE nscad/tests/geometry/bulge_arc_math.cpp:309-322 EV:SOURCE nscad/tests/geometry/bulge.cpp:19-36 EV:SOURCE LES-POLICY-011 EV:SOURCE Tree-3.2

**Sources:** passes/existing-tests/report.md:13-14, passes/existing-tests/report.md:23, passes/existing-tests/report.md:28; verify.md:31-38 (VERIFIED defect drives); research.md:475-482.

## Item 19 - is_arc_bulge has no direct call in nscad/tests

**Verdict:** DEFECT

**Difference:** clear_defect. The existing-tests pass records that is_arc_bulge has no call in nscad/tests, while bulge_kind is covered on finite Straight, Arc and overflowing-chord Degenerate inputs (passes/existing-tests/report.md:31). LES-INTERNAL-004 applies to header-only internal predicates and does not cover this Geometry.cpp function. Tree-3.2 requires the whole surface of a predicate to be tested. The boolean contract itself is CORRECT in Item 2; the gap is coverage. No researched system publishes this named predicate (research.md:507-509).

**Criteria:**

- Mathematical correctness: Item 2 is the contract; this item is the missing direct test of that contract.
- Numerical stability and determinism: the measured is_arc=0 drive of Item 2 is identical at -O0 and -O2.
- 2D CAD scale: a direct test can use the same envelope and threshold drives as bulge_kind.
- Kernel simplicity: one TEST_CASE that calls is_arc_bulge beside bulge_kind is enough.
- Kernel Design Tree consistency: Tree-3.2 requires the whole surface of a predicate to be tested.

**Tree:** EV:SOURCE Tree-3.2 (non-pending, coverage gap).

**Evidence:** EV:MEASURED evidence/vf_gba_w1-O0.txt:13 EV:MEASURED evidence/vf_gba_w1-O2.txt:13 EV:SOURCE nscad/include/nscad/geometry.hpp:562-563 EV:SOURCE nscad/src/geometry/Geometry.cpp:491-492 EV:SOURCE nscad/tests/geometry/bulge.cpp:22-23 EV:SOURCE Tree-3.2

**Sources:** passes/existing-tests/report.md:31; verify.md:31 (VERIFIED is_arc=0 on the NaN bulge); research.md:507-509.

## Item 20 - a two-point ring absorbs a DBL_MAX bulge as a zero segment

**Verdict:** DEFECT

**Difference:** clear_defect. undocumented contract. The header states that a missing bulge reads as 0 and does not name overflow (nscad/include/nscad/geometry.hpp:578-581). On the two-point ring (0,0)-(2,0) with bulges (DBL_MAX, 1), the ring stays at the one-semicircle value 1.5707963267948966. The same ring with a MAX_COORDINATE first bulge returns 7853981633974485. Open CASCADE treats abs(R) > 1e100 as infinite (research.md:442-443, https://occt3d.com/dev/doc/refman/html/class_precision.html). Clipper2 reports a range error and returns an empty path (research.md:356-360, https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h). LES-GEOMETRY-008 and Tree-2.2 require an explicit non-finite failure when a computed quantity overflows, rather than absorbing the overflow as a finite zero segment.

**Criteria:**

- Mathematical correctness: F08.bulges.C5 dmax_out=1.5707963267948966. The same cell at MAX_COORDINATE returns 7853981633974485.
- Numerical stability and determinism: identical at -O0 and -O2.
- 2D CAD scale: MAX_COORDINATE on the bulge stays finite; DBL_MAX collapses the first segment to the zero-area fallback and leaves a legal ring area.
- Kernel simplicity: returning quiet NaN when a used bulge overflows the arc matches the explicit failure of bulge_arc.
- Kernel Design Tree consistency: Tree-2.2 and LES-GEOMETRY-008 are contradicted. The header fallback of 0 when the segment has no arc does not license a finite ring result after overflow.

**Tree:** EV:SOURCE Tree-2.2 (non-pending, contradicted).

**Evidence:** EV:CELL F08.bulges.C5 evidence/vf_gba_w1 EV:MEASURED evidence/vf_gba_w1-O0.txt:30 EV:MEASURED evidence/vf_gba_w1-O2.txt:30 EV:SOURCE nscad/include/nscad/geometry.hpp:578-581 EV:SOURCE nscad/src/geometry/Geometry.cpp:587-596 EV:SOURCE LES-GEOMETRY-008 EV:SOURCE LES-INTERNAL-002 EV:SOURCE Tree-2.2

**Sources:** internal.md:50; passes/probe-matrix/b5/cells.md:45; verify.md:37 (VERIFIED F08.bulges.C5); research.md:356-360, research.md:442-443.

## NA_JUSTIFIED cells

# NA_JUSTIFIED cells: ga-bulge-arc

| cell_id | pass | file |
|---|---|---|

verify.md:100 records that na-justified.md lists no cell id, so there is no NA_JUSTIFIED cell to accept or reject and no coverage gap arises from this file.

## Action Items

| ID | Kind | Target | Summary | Source |
|---|---|---|---|---|
| ACT-GEOMETRY-060 | DEFECT | nscad/src/geometry/Geometry.cpp:548-553 | bulge_midpoint returns the finite chord midpoint (1,0) for a NaN, +Inf or -Inf bulge on (0,0)-(2,0) while bulge_kind is Degenerate and bulge_arc rejects; undocumented contract: the header at nscad/include/nscad/geometry.hpp:569-571 states the no-arc chord midpoint and does not name a non-finite bulge | Item 7, verify.md:31, verify.md:32, internal.md:33 |
| ACT-GEOMETRY-061 | DEFECT | nscad/src/geometry/Geometry.cpp:556-561 | bulge_segment_length returns the finite chord length 2 for a NaN, +Inf or -Inf bulge on (0,0)-(2,0) while the classification siblings reject; undocumented contract: the header at nscad/include/nscad/geometry.hpp:572-573 states the no-arc chord length and does not name a non-finite bulge | Item 8, verify.md:33, internal.md:35 |
| ACT-GEOMETRY-062 | DEFECT | nscad/src/geometry/Geometry.cpp:564-567 | bulge_segment_area returns the finite sentinel 0 for a NaN or Inf point coordinate and for a NaN or Inf bulge, while the midpoint and the length of the same non-finite point inputs are NaN or Inf; undocumented contract: the header at nscad/include/nscad/geometry.hpp:574-576 states 0 when the segment has no arc and does not name NaN or Inf | Item 9, verify.md:34, internal.md:37 |
| ACT-GEOMETRY-063 | DEFECT | nscad/src/geometry/Geometry.cpp:564-567 | bulge_segment_area returns 0 for a DBL_MAX endpoint, a DBL_MAX bulge and a 1e300 bulge, while the sibling length of a DBL_MAX endpoint is +Inf and bulge_kind of the 1e300 bulge is Arc; undocumented contract: the header states 0 when the segment has no arc and does not name overflow | Item 10, verify.md:35, internal.md:39 |
| ACT-GEOMETRY-064 | DEFECT | nscad/src/geometry/Geometry.cpp:587-596 | bulge_ring_signed_area absorbs a NaN, +Inf or -Inf bulge as a zero segment area, so a two-point ring stays at 1.5707963267948966 and a unit square with a NaN first bulge returns 4; undocumented contract: the header at nscad/include/nscad/geometry.hpp:578-581 states that a missing bulge reads as 0 and does not name a non-finite bulge | Item 11, verify.md:37, internal.md:48 |
| ACT-GEOMETRY-065 | DEFECT | nscad/src/geometry/Geometry.cpp:589-591 | a one-point span with a NaN vertex returns bulge_ring_signed_area 0 while sibling signed_area returns nan, because n < 2 returns before the finite_pt scan; undocumented contract: the ring header states neither the n < 2 return nor the non-finite vertex rule | Item 12, verify.md:47, internal.md:62 |
| ACT-GEOMETRY-066 | DEFECT | nscad/src/geometry/Geometry.cpp:594-596 | bulge_ring_signed_area ignores an excess NaN, +Inf or -Inf bulge past the vertex count, leaving the two-point ring at 3.1415926535897931 and the semicircle square at 5.5707963267948966; undocumented contract: the header states that a missing bulge reads as 0 and does not state the excess-span rule | Item 13, verify.md:38, internal.md:51 |
| ACT-GEOMETRY-067 | DEFECT | nscad/src/geometry/Geometry.cpp:587-596 | the two-point ring with bulges (1,1) and a DBL_MAX second vertex returns 0, while the same cell at MAX_COORDINATE returns 31415926535897932; undocumented contract: the ring header does not name overflow | Item 14, verify.md:36, internal.md:47 |
| ACT-GEOMETRY-068 | DEFECT | nscad/src/edit/Grip.cpp:47-48 | grip_points on an in-memory open polyline (0,0)-(2,0) with a NaN or +Inf bulge yields 3 grips and a finite midpoint grip (1,0), inheriting Item 7; undocumented contract: the bulge_midpoint header does not name a non-finite bulge. Future unit `edit-grip`. | Item 15, verify.md:50, verify.md:60, internal.md:81 |
| ACT-GEOMETRY-069 | DEFECT | nscad/src/snap/SnapEngine.cpp:295-296 | snap on an in-memory NaN or +Inf bulge snaps to the finite midpoint (1,0), inheriting Item 7; undocumented contract: the bulge_midpoint header does not name a non-finite bulge. Future unit `snap-engine`. | Item 15, verify.md:51, verify.md:61, internal.md:82 |
| ACT-GEOMETRY-070 | DEFECT | nscad/src/geometry/Geometry.cpp:630-641 | arc_segment_bounds on a NaN bulge with finite endpoints returns the non-empty chord box min (0,0) max (2,0), while the unit semicircle box has min y=-1; undocumented contract: the declaration states no non-finite bulge rule. Future unit `ga-tessellate-curves`. | Item 16, verify.md:57, internal.md:64 |
| ACT-GEOMETRY-071 | DEFECT | nscad/src/geometry/Entity.cpp:36-42 | CadEntity::bounds on the in-memory NaN-bulge polyline returns a non-empty box with min y=0 and max y=0; the same polyline with bulge 1 has min y=-1; undocumented contract: Entity.cpp states no non-finite bulge rule. Future unit `entity-bounds`. | Item 16, verify.md:58, internal.md:65 |
| ACT-GEOMETRY-072 | DEFECT | nscad/src/geometry/Geometry.cpp:610-621 | tessellate_polyline keeps the 15-point semicircle tessellation when an excess NaN or +Inf bulge is present; undocumented contract: the header at nscad/include/nscad/geometry.hpp:583-585 states that a missing bulge reads as 0 and does not state the excess-span rule. Future unit `ga-tessellate-curves`. | Item 17, verify.md:59, internal.md:73 |
| ACT-GEOMETRY-073 | TEST_GAP | nscad/tests/geometry/bulge_arc_math.cpp:309-322 | no listed test drives bulge_midpoint, bulge_segment_length, bulge_segment_area or bulge_ring_signed_area with a NaN or Inf bulge, a NaN point, a DBL_MAX overflow or an excess NaN bulge, so the fixes of Items 7-14 and Item 20 would not be pinned; BulgeArc_NoArcCases comments the NaN fallback and does not assert it | Item 18, verify.md:31, passes/existing-tests/report.md:23 |
| ACT-GEOMETRY-074 | TEST_GAP | nscad/tests/geometry/bulge.cpp:22-23 | is_arc_bulge has no call in nscad/tests, while bulge_kind is covered on finite Straight and Arc inputs | Item 19, verify.md:31, passes/existing-tests/report.md:31 |
| ACT-GEOMETRY-075 | DEFECT | nscad/src/geometry/Geometry.cpp:587-596 | the two-point ring (0,0)-(2,0) with bulges (DBL_MAX, 1) returns 1.5707963267948966, absorbing the overflow bulge as a zero segment, while the same ring with a MAX_COORDINATE first bulge returns 7853981633974485; undocumented contract: the header at nscad/include/nscad/geometry.hpp:578-581 states that a missing bulge reads as 0 and does not name overflow | Item 20, verify.md:37, internal.md:50 |
