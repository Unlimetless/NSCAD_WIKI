# Fix Plan - ga-tessellate-curves batch 1 (ACT-GEOMETRY-076, ACT-GEOMETRY-077, ACT-GEOMETRY-078, ACT-GEOMETRY-079, ACT-GEOMETRY-083)

- **Plan Format:** `plan-v2-schema`
- **Plan Status:** `COMPLETED (1627967)` (applied to local twin `NSCAD_WIKI/nscad/` by owner push, verified via `ctest` 10/10 + `kernel_tests` 1774/1774 + `build_index.py` + `lint_wiki.py --strict`)
- **Unit:** `ga-tessellate-curves` (`wiki/sources/mod-geometry.md`)
- **Batch:** `1`
- **Base commit:** `6cc6630`
- **Source Archives:** [verdict.md](../audits/ga-tessellate-curves/6cc6630/verdict.md), [verify.md](../audits/ga-tessellate-curves/6cc6630/verify.md)
- **Backlog:** [backlog.md](../actions/backlog.md)
- **Module Card:** [mod-geometry.md](../wiki/sources/mod-geometry.md)
- **Commands:** `python3 scripts/run_probe.py --driver /tmp/nscad-scratch/ga-tessellate-curves-1-pln/gtc_b1_q5.cpp --evidence-dir plan-ga-tessellate-curves-1-history/evidence --name gtc_b1_base`; `python3 scripts/run_probe.py --driver /tmp/nscad-scratch/ga-tessellate-curves-1-pln/gtc_b1_q5.cpp --plan plan-ga-tessellate-curves-1.md --evidence-dir plan-ga-tessellate-curves-1-history/evidence --name gtc_b1_fix`; `python3 scripts/ref_oracle.py --spec /tmp/nscad-scratch/ga-tessellate-curves-1-pln/gtc_b1_oracle.json --evidence-dir plan-ga-tessellate-curves-1-history/evidence --name gtc_b1_oracle`; `python3 scripts/run_red_test.py --overlay nscad/tests/geometry/bulge_polyline_shapes.cpp=/tmp/nscad-scratch/ga-tessellate-curves-1-pln/bulge_polyline_shapes_overlay.cpp --overlay nscad/tests/geometry/intersect_circle_circle.cpp=/tmp/nscad-scratch/ga-tessellate-curves-1-pln/intersect_circle_circle_overlay.cpp --evidence-dir plan-ga-tessellate-curves-1-history/evidence --test Bulge_TessellateBulgeDegenerateInputReturnsTwoPoints --test TessellatePolyline_InvalidInputsReturnEmpty --test IntersectCircleCircle_PreserveOutputsOnFailure --name gtc_b1_red2`. `-O0` and `-O2` probe bodies are IDENTICAL (`evidence/gtc_b1_base.compare.txt`, `evidence/gtc_b1_fix.compare.txt`).

## Files Permitted to Edit in Phase 4

- `nscad/src/geometry/Geometry.cpp`
- `nscad/include/nscad/geometry.hpp`
- `nscad/tests/geometry/bulge_polyline_shapes.cpp`
- `nscad/tests/geometry/intersect_circle_circle.cpp`

## 1. Scope

| ID | Kind | Target | Included? | Edit |
|---|---|---|---|---|
| `ACT-GEOMETRY-076` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:662-690` | Yes | Scan every vertex, the full bulges span, and a finite positive `max_chord_error` before early returns; invalid input, overflowing chord, or Arc overflow returns empty; finite Straight and finite short-chord Degenerate keep their vertices; document on `geometry.hpp:597-604`. |
| `ACT-GEOMETRY-077` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:726-782` | Yes | Reject a non-finite endpoint with empty; finite Straight and finite short-chord Degenerate keep `{p1, p2}`; document on `geometry.hpp:611-620`. |
| `ACT-GEOMETRY-078` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:726-782` | Yes | Align tessellation with ga-bulge-arc: valid Arc tessellates; finite Straight and finite short-chord Degenerate keep the chord; invalid or overflowing input returns empty; rewrite `Bulge_TessellateBulgeDegenerateInputReturnsTwoPoints`. |
| `ACT-GEOMETRY-079` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:662-690` | Yes | Scan the full bulges span, including entries past `pts.size()`, and return empty on any non-finite bulge. |
| `ACT-GEOMETRY-083` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:838-887` | Yes | Compute hits in local temporaries and write `out_i1`/`out_i2` only on success; document out-parameter preservation on `geometry.hpp:544-548`. |
| `ACT-GEOMETRY-072` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:672-683` | Yes | Carry-over OPEN row closed with ACT-GEOMETRY-079: the same full-span bulge scan returns empty on an excess NaN or Inf bulge. |
| `ACT-GEOMETRY-043` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:867`, `nscad/src/geometry/Geometry.cpp:878-879` | Yes | Carry-over OPEN row closed with ACT-GEOMETRY-083: hits stay in local temporaries until `finite_pt` succeeds. |
| `ACT-GEOMETRY-080` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:692-704` | No | `APPROVED (batch 2)` |
| `ACT-GEOMETRY-081` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:692-704` | No | `APPROVED (batch 2)` |
| `ACT-GEOMETRY-082` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:820-836` | No | `APPROVED (batch 2)` |
| `ACT-GEOMETRY-084` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:828-830` | No | `APPROVED (batch 2)` |
| `ACT-GEOMETRY-085` | `DEFECT` | `nscad/src/geometry/Geometry.cpp:815` | No | `APPROVED (batch 2)` |
| `ACT-GEOMETRY-089` | `TEST_GAP` | `nscad/tests/input_gate/geometry_non_finite.cpp:119-124` | No | `APPROVED (batch 3)` |

### Later Batches (APPROVED, not deferred)

- `ACT-GEOMETRY-080`: `APPROVED (batch 2)`
- `ACT-GEOMETRY-081`: `APPROVED (batch 2)`
- `ACT-GEOMETRY-082`: `APPROVED (batch 2)`
- `ACT-GEOMETRY-084`: `APPROVED (batch 2)`
- `ACT-GEOMETRY-085`: `APPROVED (batch 2)`
- `ACT-GEOMETRY-089`: `APPROVED (batch 3)`

### Existing OPEN Rows in This Unit

- `ACT-GEOMETRY-042` (`DEFECT`) `nscad/src/geometry/Geometry.cpp:820`, `nscad/src/geometry/Geometry.cpp:828-829` (`OPEN`)
- `ACT-GEOMETRY-070` (`DEFECT`) `nscad/src/geometry/Geometry.cpp:692-704` (`OPEN`)
- `ACT-GEOMETRY-087` (`DEFECT`) `nscad/src/hatch/HatchLoops.cpp:80-83` (`OPEN`)
- `ACT-GEOMETRY-088` (`DEFECT`) `nscad/src/geometry/Entity.cpp:31-43` (`OPEN`)

### Policy Constants Summary

- This batch names 0 policy constants (`tolerance_refs_count` is 0).

## 2. Batch Callers and Existing Tests

### Q1. Impact map

- Changed functions: `tessellate_polyline` (`nscad/src/geometry/Geometry.cpp:662-690`), `tessellate_bulge` (`nscad/src/geometry/Geometry.cpp:726-782`), `intersect_circle_circle` (`nscad/src/geometry/Geometry.cpp:838-887`). EV:SOURCE nscad/src/geometry/Geometry.cpp:662-690 EV:SOURCE nscad/src/geometry/Geometry.cpp:726-782 EV:SOURCE nscad/src/geometry/Geometry.cpp:838-887
- `nscad/include/nscad/geometry.hpp`: declarations stay; comments on lines 544-548, 597-604 and 611-620 are rewritten to the empty-on-invalid tessellation contract and the preserved circle-circle out-parameters. EV:SOURCE nscad/include/nscad/geometry.hpp:544-548 EV:SOURCE nscad/include/nscad/geometry.hpp:597-604 EV:SOURCE nscad/include/nscad/geometry.hpp:611-620
- Caller files: `nscad/src/hatch/HatchLoops.cpp`, `nscad/src/geometry/Geometry.cpp`, `nscad/src/edit/EditTrim.cpp`, `nscad/src/snap/SnapEngine.cpp`, `nscad/include/nscad/geometry.hpp`. EV:SOURCE nscad/src/hatch/HatchLoops.cpp:82 EV:SOURCE nscad/src/geometry/Geometry.cpp:684 EV:SOURCE nscad/src/edit/EditTrim.cpp:246 EV:SOURCE nscad/src/snap/SnapEngine.cpp:497
- `hatch_loops` (`nscad/src/hatch/HatchLoops.cpp:75`): call site `nscad/src/hatch/HatchLoops.cpp:82` builds a ring from `tessellate_polyline`. After the rewrite a non-finite vertex or bulge yields empty, and `Polygon2D::validate` then returns an error instead of a poisoned or silent-chord loop. A finite Straight or finite Arc boundary still tessellates. The call is not dropped. Hatch-specific handling of that empty ring stays OPEN as ACT-GEOMETRY-087. Base open NaN vertex polyline returns n=2 with p0x=nan; after the fix the same input returns n=0. EV:SOURCE nscad/src/hatch/HatchLoops.cpp:82 EV:MEASURED evidence/gtc_b1_base-O0.txt:45 EV:MEASURED evidence/gtc_b1_fix-O0.txt:47
- `tessellate_polyline` (`nscad/src/geometry/Geometry.cpp:662`): call site `nscad/src/geometry/Geometry.cpp:684` inserts `tessellate_bulge` points. After the rewrite an empty `tessellate_bulge` result returns empty from the polyline instead of inserting from `arc.begin()+1`. A finite Straight or finite short-chord Degenerate segment still contributes its two endpoints. The call is reached only after the polyline finite-span gates. Base NaN bulge tessellate_bulge returns n=2 with a finite chord; after the fix that call returns n=0 and the polyline returns n=0. EV:SOURCE nscad/src/geometry/Geometry.cpp:684 EV:MEASURED evidence/gtc_b1_base-O0.txt:21 EV:MEASURED evidence/gtc_b1_fix-O0.txt:23 EV:MEASURED evidence/gtc_b1_fix-O0.txt:51
- `cut_by_round` (`nscad/src/edit/EditTrim.cpp:229`): call site `nscad/src/edit/EditTrim.cpp:246` drops the round cut when `intersect_circle_circle` returns false. Success still records one or two hits. Failure now leaves the seeded out points untouched; the caller already ignores those seeds on the false branch. Base DBL_MAX radii return ok=0 count=0 with i1=(nan,nan); after the fix the same call returns ok=0 count=0 with i1=(7,7) and i2=(8,8). EV:SOURCE nscad/src/edit/EditTrim.cpp:246 EV:MEASURED evidence/gtc_b1_base-O0.txt:70 EV:MEASURED evidence/gtc_b1_fix-O0.txt:72
- `snap` (`nscad/src/snap/SnapEngine.cpp:225`): call sites `nscad/src/snap/SnapEngine.cpp:497`, `nscad/src/snap/SnapEngine.cpp:506`, `nscad/src/snap/SnapEngine.cpp:514` and `nscad/src/snap/SnapEngine.cpp:523` add intersection points only when the call returns true. A miss or overflow stays on the else path and adds no snap point. Success hits stay the same. Base two-circle hits are (0.5, 0.8660254037844386) and (0.5, -0.8660254037844386); a miss preserves seeds (7,7) and (8,8). After the fix those success and miss results stay the same. EV:SOURCE nscad/src/snap/SnapEngine.cpp:497 EV:SOURCE nscad/src/snap/SnapEngine.cpp:506 EV:SOURCE nscad/src/snap/SnapEngine.cpp:514 EV:SOURCE nscad/src/snap/SnapEngine.cpp:523 EV:MEASURED evidence/gtc_b1_base-O0.txt:73 EV:MEASURED evidence/gtc_b1_base-O0.txt:75 EV:MEASURED evidence/gtc_b1_fix-O0.txt:75 EV:MEASURED evidence/gtc_b1_fix-O0.txt:77 EV:REFERENCE evidence/gtc_b1_oracle.ref.txt:14-17

### Q3. Existing tests

- `nscad/tests/geometry/bulge.cpp`: unaffected. Finite Straight bulge 1e-6 stays a two-point tessellation, and finite Arc bulge 2e-6 still tessellates to 46 points. EV:MEASURED evidence/gtc_b1_fix-O0.txt:35 EV:MEASURED evidence/gtc_b1_fix-O0.txt:36 EV:SOURCE nscad/tests/geometry/bulge.cpp:28
- `nscad/tests/geometry/bulge_arc_math.cpp`: unaffected. Empty input stays empty, a finite closed square stays four vertices, and a missing bulge still reads as 0. EV:MEASURED evidence/gtc_b1_fix-O0.txt:65 EV:MEASURED evidence/gtc_b1_fix-O0.txt:61 EV:MEASURED evidence/gtc_b1_fix-O0.txt:71
- `nscad/tests/geometry/bulge_polyline_shapes.cpp`: rewritten `Bulge_TessellateBulgeDegenerateInputReturnsTwoPoints` and appended polyline invalid-input case. Finite semicircle tessellation stays 13 points. EV:MEASURED evidence/gtc_b1_fix-O0.txt:40 EV:SOURCE nscad/tests/geometry/bulge_polyline_shapes.cpp:209-254
- `nscad/tests/geometry/bulge_tessellation_endpoints.cpp`: unaffected. Finite Arc tessellation still returns the caller endpoints (0,0) and (2,0). EV:MEASURED evidence/gtc_b1_fix-O0.txt:40 EV:SOURCE nscad/tests/geometry/bulge_tessellation_endpoints.cpp:24
- `nscad/tests/geometry/intersect_circle_circle.cpp`: unaffected success and miss cases; appended preservation case. Two hits stay count 2 and a miss stays count 0. EV:MEASURED evidence/gtc_b1_fix-O0.txt:75 EV:MEASURED evidence/gtc_b1_fix-O0.txt:77 EV:REFERENCE evidence/gtc_b1_oracle.ref.txt:14-17
- `nscad/tests/input_gate/associative_hatch_loop_cap.cpp`: unaffected. Finite closed square semicircle still tessellates to 15 points. EV:SOURCE nscad/tests/input_gate/associative_hatch_loop_cap.cpp:109 EV:MEASURED evidence/gtc_b1_fix-O0.txt:57
- `nscad/tests/input_gate/geometry_non_finite.cpp`: unaffected. NaN center still returns false with count 0, and a finite pair still returns two hits. EV:MEASURED evidence/gtc_b1_fix-O0.txt:73 EV:MEASURED evidence/gtc_b1_fix-O0.txt:75
- `nscad/tests/refint/hatch.cpp`: unaffected. Finite semicircle tessellation still returns 13 points. EV:SOURCE nscad/tests/refint/hatch.cpp:242 EV:MEASURED evidence/gtc_b1_fix-O0.txt:40
- `nscad/tests/test_r420_size_conversion.cpp`: unaffected. Finite bulge 1e15 on chord 1 still tessellates to 257 points, so the [2, 257] cap pin stays GREEN. EV:MEASURED evidence/gtc_b1_fix-O0.txt:41 EV:SOURCE nscad/tests/test_r420_size_conversion.cpp:148-156
- `nscad/tests/test_math_migration_edit.cpp`: transitive FrozenBits pin, unaffected. Finite trim, fillet, grip, selection and snap bits do not pin invalid tessellation or overflow circle-circle writes; the finite success path of `intersect_circle_circle` stays the two-hit result. EV:SOURCE nscad/tests/test_math_migration_edit.cpp:24 EV:MEASURED evidence/gtc_b1_fix-O0.txt:75

## 3. ACT-GEOMETRY-076 - DEFECT (`nscad/src/geometry/Geometry.cpp:662-690`)

### Q2. Breakage and contract risk

- Undocumented contract: CHANGE for Item 1 (tessellate_polyline publishes a non-finite vertex instead of rejecting the input). EV:SOURCE nscad/include/nscad/geometry.hpp:597-603
- Base open span `(nan,0)-(2,0)` bulge 1 returns n=2 with p0x=nan. Base `(0,0)-(nan,0)` returns n=2 with pnx=nan. Base `(+inf,0)` returns p0x=inf. Base `(-inf,0)` returns p0x=-inf. After the fix each of those inputs returns n=0. NaN and Inf have no oracle reference. EV:MEASURED evidence/gtc_b1_base-O0.txt:45 EV:MEASURED evidence/gtc_b1_base-O0.txt:46 EV:MEASURED evidence/gtc_b1_base-O0.txt:47 EV:MEASURED evidence/gtc_b1_base-O0.txt:48 EV:MEASURED evidence/gtc_b1_fix-O0.txt:47 EV:MEASURED evidence/gtc_b1_fix-O0.txt:48 EV:MEASURED evidence/gtc_b1_fix-O0.txt:49 EV:MEASURED evidence/gtc_b1_fix-O0.txt:50 EV:SOURCE Tree-2.1 EV:SOURCE Tree-3.1
- Base one-point NaN span returns n=1 with p0x=nan. After the fix that span returns n=0. Finite one-point `(3,4)` stays n=1. Empty input stays n=0. EV:MEASURED evidence/gtc_b1_base-O0.txt:65 EV:MEASURED evidence/gtc_b1_base-O0.txt:64 EV:MEASURED evidence/gtc_b1_base-O0.txt:63 EV:MEASURED evidence/gtc_b1_fix-O0.txt:67 EV:MEASURED evidence/gtc_b1_fix-O0.txt:66 EV:MEASURED evidence/gtc_b1_fix-O0.txt:65
- Base `max_chord_error` 0 and NaN still tessellate the open semicircle to n=2. After the fix both return n=0. EV:MEASURED evidence/gtc_b1_base-O0.txt:61 EV:MEASURED evidence/gtc_b1_base-O0.txt:62 EV:MEASURED evidence/gtc_b1_fix-O0.txt:63 EV:MEASURED evidence/gtc_b1_fix-O0.txt:64
- Base DBL_MAX `p2` bulge 1 and bulge 1e300 return n=2. After the fix both return n=0. EV:MEASURED evidence/gtc_b1_base-O0.txt:66 EV:MEASURED evidence/gtc_b1_base-O0.txt:67 EV:MEASURED evidence/gtc_b1_fix-O0.txt:68 EV:MEASURED evidence/gtc_b1_fix-O0.txt:69
- Finite closed square with no bulges stays n=4. Finite short-chord Degenerate `(0,0)-(1e-6,0)` bulge 3 stays n=2. Finite envelope semicircle stays n=257. EV:MEASURED evidence/gtc_b1_fix-O0.txt:61 EV:MEASURED evidence/gtc_b1_fix-O0.txt:62 EV:MEASURED evidence/gtc_b1_fix-O0.txt:70
- The vertex and full-span scans run before the `n == 0` return, matching `bulge_ring_signed_area`. EV:SOURCE nscad/include/nscad/geometry.hpp:588-596 EV:SOURCE LES-GEOMETRY-021

### Q4. New test requirements

- TEST_CASE(TessellatePolyline_InvalidInputsReturnEmpty) EV:MEASURED evidence/gtc_b1_red2.result.txt:11

### Q5. Edit specification

#### OP: REPLACE
- **FILE:** `nscad/src/geometry/Geometry.cpp`
- **LINES:** `662-690`
- **REPLACEMENT:**
```cpp
std::vector<Point2D> Geometry::tessellate_polyline(std::span<const Point2D> pts,
                                                   std::span<const double> bulges,
                                                   bool closed, double max_chord_error) {
    const std::size_t n = pts.size();
    std::vector<Point2D> out;
    // Scan every vertex, the full bulges span, and max_chord_error before
    // any early return. A NaN or Inf input, or a non-positive chord error,
    // has no tessellation.
    if (!std::isfinite(max_chord_error) || max_chord_error <= 0.0) {
        return out;
    }
    for (const Point2D& p : pts) {
        if (!finite_pt(p)) {
            return out;
        }
    }
    for (const double b : bulges) {
        if (!std::isfinite(b)) {
            return out;
        }
    }
    if (n == 0) {
        return out;
    }
    if (n == 1) {
        out.push_back(pts[0]);
        return out;
    }
    const std::size_t segments = closed ? n : n - 1;
    out.reserve(n);
    out.push_back(pts[0]);
    for (std::size_t i = 0; i < segments; ++i) {
        const Point2D& p2 = pts[(i + 1) % n];
        const double b = (i < bulges.size()) ? bulges[i] : 0.0;
        const std::vector<Point2D> arc = tessellate_bulge(pts[i], p2, b, max_chord_error);
        if (arc.empty()) {
            return {};
        }
        // arc.front() is the point already in out; a closed ring ends at pts[0].
        const std::size_t last = (closed && i + 1 == segments) ? arc.size() - 1 : arc.size();
        out.insert(out.end(), arc.begin() + 1, arc.begin() + static_cast<std::ptrdiff_t>(last));
    }
    return out;
}
```

#### OP: REPLACE
- **FILE:** `nscad/include/nscad/geometry.hpp`
- **LINES:** `598-600`
- **REPLACEMENT:**
```cpp
    /// The vertices of the polyline with every arc segment replaced by its
    /// tessellate_bulge points. A closed result does not repeat the first
    /// point. A missing bulge value reads as 0. Every vertex is scanned
    /// first: any NaN or Inf coordinate returns empty, including a span
    /// shorter than 2. Every bulge in the full span is scanned: any NaN or
    /// Inf bulge returns empty, including entries past the vertex count.
    /// max_chord_error must be finite and positive. An overflowing chord,
    /// Arc overflow, or a failed tessellate_bulge segment returns empty.
    /// A finite Straight or finite short-chord Degenerate polyline keeps
    /// its finite vertices.
```

#### OP: APPEND
- **FILE:** `nscad/tests/geometry/bulge_polyline_shapes.cpp`
- **CONTENT:**
```cpp

// tessellate_polyline rejects non-finite vertices, a non-finite bulge in the
// full span, an invalid chord error, overflowing chords and Arc overflow.
TEST_CASE(TessellatePolyline_InvalidInputsReturnEmpty) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const double dmax = std::numeric_limits<double>::max();
    const std::vector<Point2D> open{{0.0, 0.0}, {2.0, 0.0}};
    const std::vector<Point2D> square{{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}, {0.0, 2.0}};

    ASSERT_TRUE(Geometry::tessellate_polyline(std::vector<Point2D>{{nan, 0.0}, {2.0, 0.0}},
                                              std::vector<double>{1.0}, false, 0.01).empty());
    ASSERT_TRUE(Geometry::tessellate_polyline(std::vector<Point2D>{{0.0, 0.0}, {nan, 0.0}},
                                              std::vector<double>{1.0}, false, 0.01).empty());
    ASSERT_TRUE(Geometry::tessellate_polyline(std::vector<Point2D>{{inf, 0.0}, {2.0, 0.0}},
                                              std::vector<double>{1.0}, false, 0.01).empty());
    ASSERT_TRUE(Geometry::tessellate_polyline(std::vector<Point2D>{{-inf, 0.0}, {2.0, 0.0}},
                                              std::vector<double>{1.0}, false, 0.01).empty());
    ASSERT_TRUE(Geometry::tessellate_polyline(open, std::vector<double>{nan}, false, 0.01).empty());
    ASSERT_TRUE(Geometry::tessellate_polyline(open, std::vector<double>{inf}, false, 0.01).empty());
    ASSERT_TRUE(Geometry::tessellate_polyline(open, std::vector<double>{-inf}, false, 0.01).empty());
    ASSERT_TRUE(Geometry::tessellate_polyline(open, std::vector<double>{1.0, 0.0, nan}, false, 0.01).empty());
    ASSERT_TRUE(Geometry::tessellate_polyline(open, std::vector<double>{1.0, 0.0, inf}, false, 0.01).empty());
    ASSERT_TRUE(Geometry::tessellate_polyline(open, std::vector<double>{1.0, 0.0, -inf}, false, 0.01).empty());
    ASSERT_TRUE(Geometry::tessellate_polyline(square, std::vector<double>{1.0, 0.0, 0.0, 0.0, nan}, true, 0.01).empty());
    ASSERT_TRUE(Geometry::tessellate_polyline(open, std::vector<double>{1.0}, false, 0.0).empty());
    ASSERT_TRUE(Geometry::tessellate_polyline(open, std::vector<double>{1.0}, false, nan).empty());
    ASSERT_TRUE(Geometry::tessellate_polyline(std::vector<Point2D>{{nan, 4.0}}, std::vector<double>{}, false, 1.0).empty());
    ASSERT_TRUE(Geometry::tessellate_polyline(std::vector<Point2D>{{0.0, 0.0}, {dmax, 0.0}},
                                              std::vector<double>{1.0}, false, 0.01).empty());
    ASSERT_TRUE(Geometry::tessellate_polyline(open, std::vector<double>{1e300}, false, 0.01).empty());

    const auto straight = Geometry::tessellate_polyline(square, std::vector<double>{}, true, 0.01);
    ASSERT_EQ(straight.size(), std::size_t{4});
    const auto short_deg = Geometry::tessellate_polyline(
        std::vector<Point2D>{{0.0, 0.0}, {1e-6, 0.0}}, std::vector<double>{3.0}, false, 0.01);
    ASSERT_EQ(short_deg.size(), std::size_t{2});
    const auto semi = Geometry::tessellate_polyline(square, std::vector<double>{1.0, 0.0, 0.0, 0.0}, true, 0.01);
    ASSERT_EQ(semi.size(), std::size_t{15});
    return true;
}
```

## 4. ACT-GEOMETRY-077 - DEFECT (`nscad/src/geometry/Geometry.cpp:726-782`)

### Q2. Breakage and contract risk

- Undocumented contract: CHANGE for Item 2 (tessellate_bulge returns the chord with a non-finite endpoint inside it). EV:SOURCE nscad/include/nscad/geometry.hpp:611-615
- Base `(nan,0)-(2,0)` bulge 1 returns n=2 with p0x=nan. Base NaN `p1.y`, NaN `p2.x`, NaN `p2.y`, `+Inf` `p1.x`, `-Inf` `p1.x`, `+Inf` `p2.y` and `-Inf` `p2.y` each return n=2 with a non-finite coordinate. After the fix each of those inputs returns n=0. NaN and Inf have no oracle reference. EV:MEASURED evidence/gtc_b1_base-O0.txt:13 EV:MEASURED evidence/gtc_b1_base-O0.txt:14 EV:MEASURED evidence/gtc_b1_base-O0.txt:15 EV:MEASURED evidence/gtc_b1_base-O0.txt:16 EV:MEASURED evidence/gtc_b1_base-O0.txt:17 EV:MEASURED evidence/gtc_b1_base-O0.txt:18 EV:MEASURED evidence/gtc_b1_base-O0.txt:19 EV:MEASURED evidence/gtc_b1_base-O0.txt:20 EV:MEASURED evidence/gtc_b1_fix-O0.txt:15 EV:MEASURED evidence/gtc_b1_fix-O0.txt:16 EV:MEASURED evidence/gtc_b1_fix-O0.txt:17 EV:MEASURED evidence/gtc_b1_fix-O0.txt:18 EV:MEASURED evidence/gtc_b1_fix-O0.txt:19 EV:MEASURED evidence/gtc_b1_fix-O0.txt:20 EV:MEASURED evidence/gtc_b1_fix-O0.txt:21 EV:MEASURED evidence/gtc_b1_fix-O0.txt:22 EV:SOURCE Tree-2.1 EV:SOURCE Tree-3.1
- Finite Straight bulge 0 keeps n=2. Finite short-chord Degenerate `(0,0)-(1e-6,0)` bulge 3 keeps n=2. EV:MEASURED evidence/gtc_b1_fix-O0.txt:34 EV:MEASURED evidence/gtc_b1_fix-O0.txt:37

### Q4. New test requirements

- REWRITE-TEST: Bulge_TessellateBulgeDegenerateInputReturnsTwoPoints EV:MEASURED evidence/gtc_b1_red2.result.txt:10

### Q5. Edit specification

- **NO-OP:** The `tessellate_bulge` body, header rewrite and pinning-test rewrite are specified under ACT-GEOMETRY-078.

## 5. ACT-GEOMETRY-078 - DEFECT (`nscad/src/geometry/Geometry.cpp:726-782`)

### Q2. Breakage and contract risk

- Base NaN, `+Inf` and `-Inf` bulge on `(0,0)-(2,0)` return n=2 with the finite chord. After the fix each returns n=0, matching `bulge_midpoint` quiet NaN. EV:MEASURED evidence/gtc_b1_base-O0.txt:21 EV:MEASURED evidence/gtc_b1_base-O0.txt:22 EV:MEASURED evidence/gtc_b1_base-O0.txt:23 EV:MEASURED evidence/gtc_b1_fix-O0.txt:23 EV:MEASURED evidence/gtc_b1_fix-O0.txt:24 EV:MEASURED evidence/gtc_b1_fix-O0.txt:25 EV:SOURCE LES-GEOMETRY-019 EV:SOURCE Tree-2.2 EV:SOURCE Tree-4.1.4
- Base invalid tolerances 0, -1, NaN, `+Inf` and `-Inf` return n=2. After the fix each returns n=0. EV:MEASURED evidence/gtc_b1_base-O0.txt:24 EV:MEASURED evidence/gtc_b1_base-O0.txt:25 EV:MEASURED evidence/gtc_b1_base-O0.txt:26 EV:MEASURED evidence/gtc_b1_base-O0.txt:27 EV:MEASURED evidence/gtc_b1_base-O0.txt:28 EV:MEASURED evidence/gtc_b1_fix-O0.txt:26 EV:MEASURED evidence/gtc_b1_fix-O0.txt:27 EV:MEASURED evidence/gtc_b1_fix-O0.txt:28 EV:MEASURED evidence/gtc_b1_fix-O0.txt:29 EV:MEASURED evidence/gtc_b1_fix-O0.txt:30
- Base bulge 1e300 and DBL_MAX bulge return n=2 while `bulge_kind` is Arc. Base DBL_MAX `p2` and opposite 1e308 endpoints return n=2. After the fix those overflowing inputs return n=0. EV:MEASURED evidence/gtc_b1_base-O0.txt:29 EV:MEASURED evidence/gtc_b1_base-O0.txt:30 EV:MEASURED evidence/gtc_b1_base-O0.txt:31 EV:MEASURED evidence/gtc_b1_base-O0.txt:42 EV:MEASURED evidence/gtc_b1_base-O0.txt:77 EV:MEASURED evidence/gtc_b1_fix-O0.txt:31 EV:MEASURED evidence/gtc_b1_fix-O0.txt:32 EV:MEASURED evidence/gtc_b1_fix-O0.txt:33 EV:MEASURED evidence/gtc_b1_fix-O0.txt:44 EV:MEASURED evidence/gtc_b1_fix-O0.txt:79
- Finite Straight bulge 0 keeps n=2. Finite sagitta 1e-6 keeps n=2. Finite sagitta 2e-6 tessellates to n=46. Finite short-chord Degenerate keeps n=2. Finite below-eps chord 1e-7 bulge 3 keeps n=2. Finite above-eps chord 1e-5 bulge 3 tessellates to n=27. Finite semicircle stays n=13. Finite same-point 1.5e308 bulge 0 keeps n=2. Finite bulge 1e15 on chord 1 stays n=257. Envelope semicircle stays n=257. EV:MEASURED evidence/gtc_b1_fix-O0.txt:34 EV:MEASURED evidence/gtc_b1_fix-O0.txt:35 EV:MEASURED evidence/gtc_b1_fix-O0.txt:36 EV:MEASURED evidence/gtc_b1_fix-O0.txt:37 EV:MEASURED evidence/gtc_b1_fix-O0.txt:38 EV:MEASURED evidence/gtc_b1_fix-O0.txt:39 EV:MEASURED evidence/gtc_b1_fix-O0.txt:40 EV:MEASURED evidence/gtc_b1_fix-O0.txt:43 EV:MEASURED evidence/gtc_b1_fix-O0.txt:41 EV:MEASURED evidence/gtc_b1_fix-O0.txt:42
- Semicircle `bulge_arc` midpoint is (1, -1) with radius 1 (oracle abs 0). Envelope `bulge_arc` midpoint is (0, -100000000) with radius 100000000 (oracle abs 0). EV:MEASURED evidence/gtc_b1_fix-O0.txt:45 EV:MEASURED evidence/gtc_b1_fix-O0.txt:46 EV:REFERENCE evidence/gtc_b1_oracle.ref.txt:35 EV:REFERENCE evidence/gtc_b1_oracle.ref.txt:38-39 EV:REFERENCE evidence/gtc_b1_oracle.ref.txt:46 EV:REFERENCE evidence/gtc_b1_oracle.ref.txt:49-50

### Q4. New test requirements

- REWRITE-TEST: Bulge_TessellateBulgeDegenerateInputReturnsTwoPoints EV:MEASURED evidence/gtc_b1_red2.result.txt:10

### Q5. Edit specification

#### OP: REPLACE
- **FILE:** `nscad/src/geometry/Geometry.cpp`
- **LINES:** `726-782`
- **REPLACEMENT:**
```cpp
std::vector<Point2D> Geometry::tessellate_bulge(const Point2D& p1, const Point2D& p2,
                                                double bulge,
                                                double max_chord_error) noexcept {
    // Non-finite endpoints, bulge, or chord error, or a non-positive chord
    // error, have no tessellation.
    if (!finite_pt(p1) || !finite_pt(p2) || !std::isfinite(bulge) ||
        !std::isfinite(max_chord_error) || max_chord_error <= 0.0) {
        return {};
    }
    BulgeArc arc;
    if (!bulge_arc(p1, p2, bulge, arc)) {
        const double chord = (p2 - p1).length();
        // Overflowing chord, or an Arc whose formula overflowed: empty.
        // Finite Straight and finite short-chord Degenerate keep {p1, p2}.
        if (!std::isfinite(chord) || bulge_kind(p1, p2, bulge) == BulgeKind::Arc) {
            return {};
        }
        return {p1, p2};
    }
    const double radius = arc.radius;
    const double sweep = arc.sweep;
    const ChordFrame f = chord_frame(p1, p2, bulge, arc);

    double dtheta = PI / 16.0;
    if (radius > max_chord_error) {
        const double cos_half = 1.0 - max_chord_error / radius;
        if (cos_half > -1.0 && cos_half < 1.0) {
            dtheta = 2.0 * math::acos(cos_half);
        }
    }

    // Controlled float -> size conversion: a non-finite or
    // unrepresentable step count must not be cast blindly (UB). The maximum
    // of 256 steps is used as the safe fallback.
    std::size_t steps = 256;
    std::size_t converted = 0;
    if (policy::checked_ceil_to_size(std::abs(sweep) / dtheta, converted)) {
        steps = converted;
    }
    if (steps < 2) steps = 2;
    if (steps > 256) steps = 256;

    std::vector<Point2D> pts;
    pts.reserve(steps + 1);
    for (std::size_t i = 0; i <= steps; ++i) {
        // In the chord frame (see ChordFrame), not from the centre.
        const double t = static_cast<double>(i) / static_cast<double>(steps);
        pts.push_back(f.at(f.half * (2.0 * t - 1.0)));
    }

    // Endpoints are the caller's exact vertices, not recomputed
    // values, so consecutive segments join without a gap.
    pts.front() = p1;
    pts.back() = p2;

    return pts;
}
```

#### OP: REPLACE
- **FILE:** `nscad/include/nscad/geometry.hpp`
- **LINES:** `611-617`
- **REPLACEMENT:**
```cpp
    /// Returns the points along the bulge arc from p1 to p2. The first point is
    /// exactly p1 and the last is exactly p2.
    /// Invalid input (non-finite p1, p2, bulge or max_chord_error, or
    /// max_chord_error <= 0), an overflowing chord, or an Arc whose formula
    /// overflows returns empty. A finite Straight or finite short-chord
    /// Degenerate segment with finite max_chord_error > 0 returns the
    /// chord {p1, p2}.
    /// The step count is clamped to [2, 256]. Below that cap, max_chord_error
    /// is the sagitta bound. At the 256 cap, max_chord_error is not guaranteed.
```

#### OP: REPLACE
- **FILE:** `nscad/tests/geometry/bulge_polyline_shapes.cpp`
- **LINES:** `202-254`
- **REPLACEMENT:**
```cpp
// Invalid tessellation input returns empty. Finite Straight and finite
// short-chord Degenerate keep the two-point chord when max_chord_error is
// finite and positive.
TEST_CASE(Bulge_TessellateBulgeDegenerateInputReturnsTwoPoints) {
    const Point2D p1{0.0, 0.0};
    const Point2D p2{10.0, 0.0};
    const double inf = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double dmax = std::numeric_limits<double>::max();

    const double non_finite_bulges[3] = {nan, inf, -inf};
    for (const double bulge : non_finite_bulges) {
        ASSERT_TRUE(Geometry::tessellate_bulge(p1, p2, bulge, 0.01).empty());
    }

    const double bad_tolerances[5] = {0.0, -1.0, nan, inf, -inf};
    for (const double tolerance : bad_tolerances) {
        ASSERT_TRUE(Geometry::tessellate_bulge(p1, p2, 1.0, tolerance).empty());
    }

    ASSERT_TRUE(Geometry::tessellate_bulge(p1, p2, 1e300, 0.01).empty());
    ASSERT_TRUE(Geometry::tessellate_bulge(p1, p2, dmax, 0.01).empty());
    ASSERT_TRUE(Geometry::tessellate_bulge(Point2D{nan, 0.0}, p2, 1.0, 0.01).empty());
    ASSERT_TRUE(Geometry::tessellate_bulge(Point2D{0.0, nan}, p2, 1.0, 0.01).empty());
    ASSERT_TRUE(Geometry::tessellate_bulge(p1, Point2D{nan, 0.0}, 1.0, 0.01).empty());
    ASSERT_TRUE(Geometry::tessellate_bulge(p1, Point2D{10.0, nan}, 1.0, 0.01).empty());
    ASSERT_TRUE(Geometry::tessellate_bulge(Point2D{inf, 0.0}, p2, 1.0, 0.01).empty());
    ASSERT_TRUE(Geometry::tessellate_bulge(Point2D{-inf, 0.0}, p2, 1.0, 0.01).empty());
    ASSERT_TRUE(Geometry::tessellate_bulge(p1, Point2D{10.0, inf}, 1.0, 0.01).empty());
    ASSERT_TRUE(Geometry::tessellate_bulge(p1, Point2D{10.0, -inf}, 1.0, 0.01).empty());
    ASSERT_TRUE(Geometry::tessellate_bulge(p1, Point2D{dmax, 0.0}, 1.0, 0.01).empty());

    const auto straight = Geometry::tessellate_bulge(p1, p2, 0.0, 0.01);
    ASSERT_EQ(straight.size(), std::size_t{2});
    ASSERT_TRUE(straight[0].exact_equal(p1));
    ASSERT_TRUE(straight[1].exact_equal(p2));
    const auto short_deg = Geometry::tessellate_bulge(Point2D{0.0, 0.0}, Point2D{1e-6, 0.0}, 3.0, 0.01);
    ASSERT_EQ(short_deg.size(), std::size_t{2});
    ASSERT_TRUE(short_deg[0].exact_equal(Point2D{0.0, 0.0}));
    ASSERT_TRUE(short_deg[1].exact_equal(Point2D{1e-6, 0.0}));
    const auto arc = Geometry::tessellate_bulge(p1, p2, 1.0, 0.01);
    ASSERT_TRUE(arc.size() >= 3);
    ASSERT_TRUE(arc.front().exact_equal(p1));
    ASSERT_TRUE(arc.back().exact_equal(p2));

    return true;
}
```

## 6. ACT-GEOMETRY-079 - DEFECT (`nscad/src/geometry/Geometry.cpp:662-690`)

### Q2. Breakage and contract risk

- Undocumented contract: CHANGE for Item 4 (tessellate_polyline ignores an excess NaN or Inf bulge past the vertex count). EV:SOURCE nscad/include/nscad/geometry.hpp:597-603
- Base open span with bulges `(1,0,nan)`, `(1,0,+Inf)` and `(1,0,-Inf)` returns n=13. Base closed square with bulges `(1,0,0,0)` plus excess NaN, `+Inf` or `-Inf` returns n=15. After the fix each of those inputs returns n=0, matching `bulge_ring_signed_area`. EV:MEASURED evidence/gtc_b1_base-O0.txt:52 EV:MEASURED evidence/gtc_b1_base-O0.txt:53 EV:MEASURED evidence/gtc_b1_base-O0.txt:54 EV:MEASURED evidence/gtc_b1_base-O0.txt:56 EV:MEASURED evidence/gtc_b1_base-O0.txt:57 EV:MEASURED evidence/gtc_b1_base-O0.txt:58 EV:MEASURED evidence/gtc_b1_fix-O0.txt:54 EV:MEASURED evidence/gtc_b1_fix-O0.txt:55 EV:MEASURED evidence/gtc_b1_fix-O0.txt:56 EV:MEASURED evidence/gtc_b1_fix-O0.txt:58 EV:MEASURED evidence/gtc_b1_fix-O0.txt:59 EV:MEASURED evidence/gtc_b1_fix-O0.txt:60 EV:SOURCE LES-GEOMETRY-017 EV:SOURCE LES-GEOMETRY-021 EV:SOURCE Tree-3.1
- Finite closed square semicircle without an excess bulge stays n=15. EV:MEASURED evidence/gtc_b1_fix-O0.txt:57

### Q4. New test requirements

- TEST_CASE(TessellatePolyline_InvalidInputsReturnEmpty) EV:MEASURED evidence/gtc_b1_red2.result.txt:11

### Q5. Edit specification

- **NO-OP:** The `tessellate_polyline` full-span scan is specified under ACT-GEOMETRY-076.

## 7. ACT-GEOMETRY-083 - DEFECT (`nscad/src/geometry/Geometry.cpp:838-887`)

### Q2. Breakage and contract risk

- Undocumented contract: CHANGE for Item 8 (intersect_circle_circle writes out_i1 on the overflow failure path). EV:SOURCE nscad/include/nscad/geometry.hpp:544-548
- Base DBL_MAX radii at `(0,0)` and `(1,0)` return ok=0 count=0 with i1=(nan,nan) and i2=(8,8). After the fix the same call returns false, count 0, and leaves i1=(7,7) and i2=(8,8). EV:MEASURED evidence/gtc_b1_base-O0.txt:70 EV:MEASURED evidence/gtc_b1_fix-O0.txt:72 EV:SOURCE LES-GEOMETRY-009 EV:SOURCE Tree-2.2 EV:SOURCE Tree-3.1
- Base NaN `c1` and Inf `c1` already return false and preserve seeds (7,7) and (8,8). After the fix those paths stay preserved. EV:MEASURED evidence/gtc_b1_base-O0.txt:71 EV:MEASURED evidence/gtc_b1_base-O0.txt:72 EV:MEASURED evidence/gtc_b1_fix-O0.txt:73 EV:MEASURED evidence/gtc_b1_fix-O0.txt:74
- Finite two-hit circles stay ok=1 count=2 with hits (0.5, 0.8660254037844386) and (0.5, -0.8660254037844386) (oracle abs at most 5.01754e-17). Finite touch stays ok=1 count=1 at (1,0). Finite miss preserves seeds. Envelope touch stays (0,0) (oracle abs 0). EV:MEASURED evidence/gtc_b1_fix-O0.txt:75 EV:MEASURED evidence/gtc_b1_fix-O0.txt:76 EV:MEASURED evidence/gtc_b1_fix-O0.txt:77 EV:MEASURED evidence/gtc_b1_fix-O0.txt:78 EV:REFERENCE evidence/gtc_b1_oracle.ref.txt:14-17 EV:REFERENCE evidence/gtc_b1_oracle.ref.txt:25-26

### Q4. New test requirements

- TEST_CASE(IntersectCircleCircle_PreserveOutputsOnFailure) EV:MEASURED evidence/gtc_b1_red2.result.txt:12

### Q5. Edit specification

#### OP: REPLACE
- **FILE:** `nscad/src/geometry/Geometry.cpp`
- **LINES:** `838-887`
- **REPLACEMENT:**
```cpp
bool Geometry::intersect_circle_circle(const Point2D& c1, double r1,
                                       const Point2D& c2, double r2,
                                       Point2D& out_i1, Point2D& out_i2,
                                       int& out_count) noexcept {
    out_count = 0;
    // non-finite input or overflow -> failure, never a NaN success
    if (!finite_pt(c1) || !finite_pt(c2)) return false;
    if (r1 < 0.0 || r2 < 0.0 || !std::isfinite(r1) || !std::isfinite(r2)) return false;
    const Point2D d = c2 - c1;
    const double dist = d.length();
    if (dist < policy::GEOMETRIC_EPS) {
        return false;
    }
    if (dist > r1 + r2 + policy::GEOMETRIC_EPS) {
        return false;
    }
    if (dist < std::abs(r1 - r2) - policy::GEOMETRIC_EPS) {
        return false;
    }

    const double a = (r1 * r1 - r2 * r2 + dist * dist) / (2.0 * dist);
    const double h2 = r1 * r1 - a * a;
    const Point2D p0 = c1 + d * (a / dist);
    // h is half the distance between the hits: one point when they
    // are within GEOMETRIC_EPS (D7). h2 is a squared length and was compared
    // with GEOMETRIC_EPS, so hits up to 2 mm apart were one point.
    const double h = std::sqrt(std::max(0.0, h2));

    if (2.0 * h <= policy::GEOMETRIC_EPS) {
        const Point2D hit = p0;
        // non-finite output -> failure, never a NaN success
        if (!finite_pt(hit)) {
            return false;
        }
        out_i1 = hit;
        out_count = 1;
        return true;
    }

    const Point2D n{-d.y / dist, d.x / dist};
    const Point2D hit1 = p0 + n * h;
    const Point2D hit2 = p0 - n * h;
    // non-finite output -> failure, never a NaN success
    if (!finite_pt(hit1) || !finite_pt(hit2)) {
        return false;
    }
    out_i1 = hit1;
    out_i2 = hit2;
    out_count = 2;
    return true;
}
```

#### OP: REPLACE
- **FILE:** `nscad/include/nscad/geometry.hpp`
- **LINES:** `544-544`
- **REPLACEMENT:**
```cpp
    /// Returns false (no result) for non-finite input or overflowing output.
    /// Failure leaves out_i1 and out_i2 unchanged and sets out_count to 0.
    /// On success writes the hit or hits.
```

#### OP: APPEND
- **FILE:** `nscad/tests/geometry/intersect_circle_circle.cpp`
- **CONTENT:**
```cpp

// Failure leaves out_i1 and out_i2 unchanged and sets out_count to 0.
TEST_CASE(IntersectCircleCircle_PreserveOutputsOnFailure) {
    const double dmax = std::numeric_limits<double>::max();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    Point2D i1{7.0, 7.0};
    Point2D i2{8.0, 8.0};
    int count = 9;
    ASSERT_FALSE(Geometry::intersect_circle_circle({0.0, 0.0}, dmax, {1.0, 0.0}, dmax, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_FALSE(Geometry::intersect_circle_circle({nan, 0.0}, 1.0, {1.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 0);
    ASSERT_TRUE(i1.exact_equal(Point2D{7.0, 7.0}));
    ASSERT_TRUE(i2.exact_equal(Point2D{8.0, 8.0}));

    i1 = Point2D{7.0, 7.0};
    i2 = Point2D{8.0, 8.0};
    count = 9;
    ASSERT_TRUE(Geometry::intersect_circle_circle({0.0, 0.0}, 1.0, {1.0, 0.0}, 1.0, i1, i2, count));
    ASSERT_EQ(count, 2);
    ASSERT_NEAR(i1.x, 0.5, 1e-12);
    ASSERT_NEAR(i1.y, 0.8660254037844386, 1e-12);
    ASSERT_NEAR(i2.x, 0.5, 1e-12);
    ASSERT_NEAR(i2.y, -0.8660254037844386, 1e-12);
    return true;
}
```

## 8. ACT-GEOMETRY-072 - DEFECT (`nscad/src/geometry/Geometry.cpp:672-683`)

### Q2. Breakage and contract risk

- Carry-over of the excess-span defect: base closed square with an excess NaN bulge returns n=15. After the ACT-GEOMETRY-076 scan the same input returns n=0. EV:MEASURED evidence/gtc_b1_base-O0.txt:56 EV:MEASURED evidence/gtc_b1_fix-O0.txt:58 EV:SOURCE nscad/src/geometry/Geometry.cpp:672-683

### Q4. New test requirements

- TEST_CASE(TessellatePolyline_InvalidInputsReturnEmpty) EV:MEASURED evidence/gtc_b1_red2.result.txt:11

### Q5. Edit specification

- **NO-OP:** The full-span bulge scan is specified under ACT-GEOMETRY-076.

## 9. ACT-GEOMETRY-043 - DEFECT (`nscad/src/geometry/Geometry.cpp:867`, `nscad/src/geometry/Geometry.cpp:878-879`)

### Q2. Breakage and contract risk

- Carry-over of the write-before-check defect: base DBL_MAX radii write i1=(nan,nan) on the false return. After the ACT-GEOMETRY-083 local-temp rewrite the seeds stay (7,7) and (8,8). EV:MEASURED evidence/gtc_b1_base-O0.txt:70 EV:MEASURED evidence/gtc_b1_fix-O0.txt:72 EV:SOURCE nscad/src/geometry/Geometry.cpp:867 EV:SOURCE nscad/src/geometry/Geometry.cpp:878-879

### Q4. New test requirements

- TEST_CASE(IntersectCircleCircle_PreserveOutputsOnFailure) EV:MEASURED evidence/gtc_b1_red2.result.txt:12

### Q5. Edit specification

- **NO-OP:** The local-temp `intersect_circle_circle` rewrite is specified under ACT-GEOMETRY-083.

## Proposed Backlog Additions

Next free proposed ACT ID: `PROPOSED:ACT-GEOMETRY-090`.

- none

## Plan History

`actions/plan-ga-tessellate-curves-1-history/` is an unchanged copy of the Phase 3 plan folder (plan versions, reviews, evidence); each review binds its plan by PLAN-SHA256.

- [plan-v1.md](plan-ga-tessellate-curves-1-history/plan-v1.md) sha256 `60ca30d8b6dbf7cfd93c47cc7dafaa5a265d64505c2ebbd12455f797eb775e08`, review [plan-review-v1.md](plan-ga-tessellate-curves-1-history/plan-review-v1.md) (`PASS`)
- evidence: `plan-ga-tessellate-curves-1-history/evidence/` (30 file(s))
- prep: [plan-prep.md](plan-ga-tessellate-curves-1-history/plan-prep.md)
- q5-scan: [plan-prep-q5-v1.md](plan-ga-tessellate-curves-1-history/plan-prep-q5-v1.md)
- verdicts: `plan-ga-tessellate-curves-1-history/verdicts-v1.json` (1 file(s))
- dry-run: `plan-ga-tessellate-curves-1-history/dryrun/` (5 file(s))
