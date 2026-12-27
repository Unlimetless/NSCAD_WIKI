# Research Report - ga-tessellate-curves (Tessellation and Curves function family)

Unit: ga-tessellate-curves
Target functions / concepts (as named in the task prompt):
nscad::kernel::(anon)::ChordFrame::at, nscad::kernel::(anon)::chord_frame,
nscad::kernel::tessellate_polyline, nscad::kernel::arc_segment_bounds,
nscad::kernel::tessellate_bulge, nscad::kernel::is_angle_on_arc,
nscad::kernel::intersect_line_circle, nscad::kernel::intersect_circle_circle,
nscad::kernel::intersect_line_arc

Access date for every URL in this report: 2026-12-26.

---

## 0. Method, scope and notation

* This is blind external research. No file inside `nscad/`, no file under `audits/`, and no
  `lessons.md` was read. Only the function and concept names listed above were used as
  research keys, plus the generic 2D CAD vocabulary they belong to (arc, bulge, chord,
  sagitta, deflection, tessellation, flattening, polyline, bounding box, intersection).
* Every item below states what a named external system does, followed by the verbatim quote
  from the cited page, the URL, and the access date.
* Copyleft handling: for CGAL, Open CASCADE, QCAD, Cairo, SolveSpace, KiCad and Anti-Grain
  Geometry only official documentation pages (user manuals, reference manuals, published API
  references, published research articles) were read; no source code of these projects was
  downloaded or read. For ezdxf (MIT), lyon
  (Apache-2.0 / MIT), geo (MIT) and Boost.Geometry (BSL-1.0) documentation and, where the
  algorithmic text is only expressed in code, permissively licensed source files were read.
* ASCII convention: this file is pure ASCII. Where a quoted passage contains a non-ASCII
  character in the original, the character is rendered in ASCII and marked in square
  brackets, for example `[pi]` for the Greek letter pi, `[deg]` for the degree sign,
  `[<=]`, `[>=]`, `[-]` for the minus sign and `[+/-]` for the plus-minus sign. The wording
  around such a character is verbatim.
* No recommendation, evaluation or advice about the audited functions is given in this
  report; only externally documented behaviour is reported.

### 0.1 Systems surveyed

| System | Domain | License class | Access mode used |
|---|---|---|---|
| ezdxf | DXF 2D CAD toolkit (math core, paths, entities) | MIT | official documentation + permissively licensed source files |
| lyon (`lyon_geom`) | 2D path/arc geometry kernel | Apache-2.0 / MIT | official docs.rs API page + permissively licensed source listing |
| SVG 1.1 (W3C) | 2D vector path format and its arc conversion rules | W3C Recommendation | specification text |
| CGAL 2D Circular Geometry Kernel | geometric kernel (circles, circular arcs, line segments) | GPL / commercial | official documentation only |
| Open CASCADE Technology (OCCT) | geometric kernel (2D curves, intersections, point distribution) | LGPL | official reference manual only |
| QCAD | 2D CAD application | GPL | published API reference only |
| Cairo | 2D vector graphics library | LGPL | official manual only |
| Boost.Geometry | 2D geometric library (buffer strategies) | BSL-1.0 | official documentation only |
| SolveSpace | parametric 2D/3D CAD | GPL | official documentation only |
| KiCad | 2D/PCB CAD | GPL | published API reference only |
| geo (Rust crate) | 2D geospatial geometry library | MIT | official docs.rs API page only |
| Anti-Grain Geometry (AGG) | 2D rendering / path geometry library | GPL (2.5 and newer) / modified BSD (2.4 and older) | public documentation article only; no AGG source code was downloaded or read |

---

## 1. Arc representation from a chord (inputs of `chord_frame`, `tessellate_bulge`)

### 1.1 DXF bulge: chord endpoints plus one ratio value (ezdxf)

ezdxf documents the DXF bulge as a sagitta ratio attached to a chord:

> "The bulge value is used to create arc shaped line segments for `Polyline` and `LWPolyline`
> entities. The arc starts at the vertex which includes the bulge value and ends at the
> following vertex. The bulge value defines the ratio of the arc sagitta (versine) to half line
> segment length, a bulge value of 1 defines a semicircle."

Source: https://ezdxf.readthedocs.io/en/stable/dxfentities/lwpolyline.html (accessed 2026-12-26)

The sign convention documented on the same page:

> "The sign of the bulge value defines the side of the bulge:
> * positive value (> 0): bulge is right of line (counter clockwise)
> * negative value (< 0): bulge is left of line (clockwise)
> * 0 = no bulge"

Source: https://ezdxf.readthedocs.io/en/stable/dxfentities/lwpolyline.html (accessed 2026-12-26)

The same repository documents that the arc defined by a bulge starts at the vertex that carries
the bulge value and ends at the following vertex, and that the returned arc parameters are
always counter-clockwise:

> "The arcs defined by bulge values of `LWPolyline` and 2D `Polyline` entities start at the
> vertex which includes the bulge value and ends at the following vertex."

> "The return values always describe a counter-clockwise oriented arc, so for clockwise arcs
> (negative bulge values) the start and end angles are swapped and the arc starts at the
> `end_point` and ends at the `start_point`."

Source: https://ezdxf.readthedocs.io/en/stable/math/core.html (accessed 2026-12-26)

### 1.2 Chord + bulge round trip, with the degenerate cases stated (ezdxf)

From the permissively licensed source file `src/ezdxf/math/bulge.py`:

> "def bulge_to_arc(
>     start_point: UVec,
>     end_point: UVec,
>     bulge: float
> ) -> tuple[Vec2, float, float, float]:
>     \"\"\"Returns arc parameters from bulge parameters.
>     ...
>     .. note::
>         Treat bulge values below the required accuracy (e.g. ``abs(bulge) < 1e-6``) as straight
>         segments, the radius of such arcs is very large. A zero-length chord (equal
>         `start_point` and `end_point`) returns a degenerate arc with radius ``0``.
>     ...
>     Raises:
>         ValueError: `bulge` is ``0``
>     \"\"\""

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/bulge.py (accessed 2026-12-26)

> "def bulge_from_radius_and_chord(radius: float, chord: float) -> float:
>     \"\"\"Returns the bulge value for the given arc radius and chord length.
>     The bulge value depends on the magnitude of the arguments, the sign of `radius` and `chord`
>     is ignored. Returns 0 if the radius is zero or the radius is too small for the given chord
>     length to create an arc.
>     ...
>     if radius == 0.0:
>         return 0.0
>     x = abs(chord) / (2.0 * abs(radius))
>     if x > 1.0:
>         # the chord is too long for the given radius
>         # tolerate floating point inaccuracies at the semicircle boundary:
>         return 1.0 if math.isclose(x, 1.0, rel_tol=_TOLERANCE) else 0.0
>     return x / (1.0 + math.sqrt(1.0 - x * x))"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/bulge.py (accessed 2026-12-26)

> "def bulge_3_points(start_point: UVec, end_point: UVec, point: UVec) -> float:
>     \"\"\"Returns bulge value defined by three points.
>     ...
>     Returns:
>         bulge value, ``0`` if the three points are collinear or if two of them are equal
>     \"\"\"
>     ...
>     if abs(math.cos(a)) < _TOLERANCE:
>         # the three points are collinear
>         return 0.0"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/bulge.py (accessed 2026-12-26)

The tolerance constant used for the semicircle / collinearity boundary, and the statement
about the magnitude at which a bulge stops being distinguishable from a straight segment:

> "# Tolerance to detect collinear points and floating point inaccuracies at the
> # semicircle boundary, bulge values beyond 1e12 describe arcs which are
> # indistinguishable from straight segments
> _TOLERANCE = 1e-12"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/bulge.py (accessed 2026-12-26)

Full-circle and sweep normalisation in the same file:

> "def arc_to_bulge(
>     center: UVec, start_angle: float, end_angle: float, radius: float
> ) -> tuple[Vec2, Vec2, float]:
>     \"\"\"Returns bulge parameters from arc parameters.
>     The arc is always interpreted as counter-clockwise from `start_angle` to `end_angle`,
>     the sweep angle is normalized to the range [0, 2[pi]). A full circle is not representable
>     by a bulge value and returns the bulge value ``0``.
>     \"\"\""

> "def bulge_from_arc_angle(angle: float) -> float:
>     \"\"\"Returns the bulge value for the given arc angle.
>     The `angle` is normalized to the range (-2[pi], 2[pi]), a full circle is not representable
>     by a bulge value and returns ``0``.
>     \"\"\""

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/bulge.py (accessed 2026-12-26)

### 1.3 SVG endpoint parameterization: chord endpoints plus radii plus two flags (W3C SVG 1.1)

The SVG specification defines the arc command by its two endpoints and two radii, with the
centre computed afterwards:

> "Draws an elliptical arc from the current point to (**x**, **y**). The size and orientation of
> the ellipse are defined by two radii (**rx**, **ry**) and an **x-axis-rotation**, which
> indicates how the ellipse as a whole is rotated relative to the current coordinate system. The
> center (**cx**, **cy**) of the ellipse is calculated automatically to satisfy the constraints
> imposed by the other parameters. **large-arc-flag** and **sweep-flag** contribute to the
> calculation."

Source: https://www.w3.org/TR/SVG11/paths.html (accessed 2026-12-26)

The two flags, as defined in the implementation notes:

> "fA is the large arc flag, and is 0 if an arc spanning less than or equal to 180 degrees is
> chosen, or 1 if an arc spanning greater than 180 degrees is chosen."

> "fS is the sweep flag, and is 0 if the line joining center to arc sweeps through decreasing
> angles, or 1 if it sweeps through increasing angles."

Source: https://www.w3.org/TR/SVG11/implnote.html (accessed 2026-12-26)

Out-of-range flag values:

> "Any nonzero value for either of the flags fA or fS is taken to mean the value 1."

Source: https://www.w3.org/TR/SVG11/implnote.html (accessed 2026-12-26)

The endpoint-to-centre conversion procedure of the specification (F.6.5) gives the angle
arithmetic used to recover the centre and the sweep from the chord:

> "In general, the angle between two vectors (u x,u y) and (v x,v y) can be computed as
> [F.6.5.4]
> where the [+/-] sign appearing here is the sign of u x v y[-]u y v x."

> "where [theta] 1 is fixed in the range [-]360[deg]<[delta][theta]<360[deg] such that:
> if fS=0, then [delta][theta]<0,
> else if fS=1, then [delta][theta]>0.
> In other words, if fS=0 and the right side of (F.6.5.6) is greater than 0, then subtract
> 360[deg], whereas if fS=1 and the right side of (F.6.5.6) is less than 0, then add 360[deg].
> In all other cases leave it as is."

Source: https://www.w3.org/TR/SVG11/implnote.html (accessed 2026-12-26)

### 1.4 Centre plus radius plus two angles (QCAD, SolveSpace, ezdxf, KiCad)

QCAD stores an arc as centre, radius, start angle, end angle and a direction flag:

> "RArc(const RVector &center, double radius, double startAngle, double endAngle, bool reversed=false)
> Creates an arc from a center point, radius, start/end angles (in rad) and direction."

Source: http://qcad.org/api/classes/RArc/ (accessed 2026-12-26)

SolveSpace stores an arc as centre plus the two endpoints:

> "This entity is specified by its center point, the two endpoints, and its normal."

> "The arc is drawn counter-clockwise from the first point to the second."

> "The center is also being dragged, in such a way as to form an exact semi-circle."

Source: https://solvespace.readthedocs.io/en/latest/entities/arc.html (accessed 2026-12-26)

ezdxf stores an arc as centre, radius, start angle, end angle and a counter-clockwise flag:

> "class ConstructionArc:
> \"\"\"Construction tool for 2D arcs. The :class:`ConstructionArc` class represents a 2D arc in
> the xy-plane. ...
> Args:
>     center: center point as :class:`Vec2` compatible object
>     radius: arc radius
>     start_angle: start angle in degrees
>     end_angle: end angle in degrees
>     is_counter_clockwise: swaps start- and end angle if ``False``
> \"\"\""

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py (accessed 2026-12-26)

KiCad offers several construction forms for the same object:

> "Construct and arc using center, start, angle."

> "Build a SHAPE_ARC which is tangent to two segments and a given radius."

Source: https://docs.kicad.org/doxygen/classSHAPE__ARC.html (accessed 2026-12-26)

---

## 2. Evaluation of a point on an arc (`ChordFrame::at`, arc sampling)

### 2.1 lyon: parameter-to-point and parameter-to-tangent mapping (Apache-2.0 / MIT)

From the permissively licensed source listing of `lyon_geom/src/arc.rs`:

> "pub fn sample(&self, t: S) -> Point<S> {"

> "pub fn sample_tangent(&self, t: S) -> Vector<S> {"

> "pub fn get_angle(&self, t: S) -> Angle<S> {
>     self.start_angle + Angle::radians(self.sweep_angle.get() * t)
> }"

> "pub fn end_angle(&self) -> Angle<S> {
>     self.start_angle + self.sweep_angle
> }"

> "pub fn split(&self, t: S) -> (Arc<S>, Arc<S>) {"

Source: https://docs.rs/lyon_geom/latest/src/lyon_geom/arc.rs.html (accessed 2026-12-26)

### 2.2 ezdxf: vertex generation from an angle list (MIT)

> "def angles(self, num: int) -> Iterator[float]:
>     \"\"\"Yields `num` angles from the start- to the end angle in degrees.
>     The angles are in counter-clockwise order and are normalized to the range [0, 360).
>     A degenerate arc yields `num` copies of the start angle.
>
>     Args:
>         num: number of angles, must be >= 2
>
>     Raises:
>         ValueError: if `num` is < 2
>     \"\"\"

> "def vertices(self, a: Iterable[float]) -> Iterator[Vec2]:
>     \"\"\"Yields vertices on the arc for the `a` angles in WCS.
>     ...
>     center = self.center
>     radius = self.radius
>     for angle in a:
>         yield center + Vec2.from_deg_angle(angle, radius)"

> "def tangents(self, a: Iterable[float]) -> Iterator[Vec2]:
>     \"\"\"Yields tangents on the arc for the `a` angles in WCS. ...
>     for angle in a:
>         r: float = math.radians(angle)
>         yield Vec2((-math.sin(r), math.cos(r)))"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py (accessed 2026-12-26)

### 2.3 ezdxf: circle point at angle (MIT)

> "def point_at(self, angle: float) -> Vec2:
>     \"\"\"Returns the point on the circle at `angle` as :class:`Vec2` object.
>
>     Args:
>         angle: angle in radians, counter-clockwise from the x-axis
>     \"\"\"
>     return self.center + Vec2.from_angle(angle, self.radius)"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/circle.py (accessed 2026-12-26)

### 2.4 Cairo: sweep direction of an arc call (LGPL, documentation only)

> "Adds a circular arc of the given _radius_ to the current path. The arc is centered at
> (_xc_ , _yc_ ), begins at _angle1_ and proceeds in the direction of increasing angles to end at
> _angle2_ . If _angle2_ is less than _angle1_ it will be progressively increased by
> `2*M_PI` until it is greater than _angle1_ . If there is a current point, an initial line
> segment will be added to the path to connect the current point to the beginning of the arc. ...
> Angles are measured in radians. An angle of 0.0 is in the direction of the positive X axis (in
> user space)."

Source: https://www.cairographics.org/manual/cairo-Paths.html (accessed 2026-12-26)

---

## 3. Tessellating an arc into a polyline (`tessellate_bulge`)

### 3.1 Sagitta-driven segment count (ezdxf, MIT)

> "def arc_segment_count(radius: float, angle: float, sagitta: float) -> int:
>     \"\"\"Returns the number of segments required to approximate an arc.
>     The approximation uses the maximum `sagitta` as the tolerance.
>
>     Args:
>         radius: arc radius
>         angle: angle span of the arc in radians
>         sagitta: maximum distance from the center of an arc segment to the center of its chord,
>                   in the range (0, 2 * radius]
>
>     Returns:
>         The number of segments, at least 1.
>         Returns 1 if `radius`, `angle` or `sagitta` is not positive, or if `sagitta` is greater
>         than 2 * radius.
>     \"\"\"
>     if radius <= 0.0 or sagitta <= 0.0 or angle <= 0.0:
>         return 1
>     radicand = sagitta * (2.0 * radius - sagitta)
>     if radicand < 0.0:
>         return 1
>     half_chord = math.sqrt(radicand)
>     alpha = 2.0 * math.atan2(half_chord, radius - sagitta)
>     return max(1, math.ceil(angle / alpha))"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py (accessed 2026-12-26)

> "def arc_chord_length(radius: float, sagitta: float) -> float:
>     \"\"\"Returns the chord length of an arc segment.
>
>     Args:
>         radius: arc radius
>         sagitta: distance from the center of the arc segment to the center of its chord
>
>     Returns:
>         The chord length, or 0.0 if the arguments do not define a chord.
>     \"\"\"
>     radicand = 2.0 * radius * sagitta - sagitta * sagitta
>     if radicand <= 0.0:
>         return 0.0
>     return 2.0 * math.sqrt(radicand)"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py (accessed 2026-12-26)

The generator that uses the segment count:

> "def flattening(self, sagitta: float) -> Iterator[Vec2]:
>     \"\"\"Approximates the arc by vertices in WCS.
>
>     Args:
>         sagitta: maximum distance from the center of an arc segment to the center of its chord
>
>     Yields:
>         Vertices of the arc as :class:`Vec2` objects.
>     \"\"\"
>     radius: float = abs(self.radius)
>     if radius <= 0.0:
>         return
>     span: float = self.angle_span
>     if span == 0.0:
>         return
>     start: float = self.start_angle % 360.0
>     angle_span: float = math.radians(span)
>     count = arc_segment_count(radius, angle_span, sagitta)
>     yield from self.vertices(np.linspace(start, start + span, count + 1))"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py (accessed 2026-12-26)

The same counting function is exposed in the public API documentation:

> "arc_segment_count(radius: float, angle: float, sagitta: float) -> int
> Returns the count of required segments for the approximation of an arc for a given maximum
> sagitta. ...
> * **radius** - arc radius
> * **angle** - angle span of the arc in radians
> * **sagitta** - max. distance from the center of an arc segment to the center of its chord"

> "arc_chord_length(radius: float, sagitta: float) -> float
> Returns the chord length for an arc defined by radius and the sagitta. ...
> * **radius** - arc radius
> * **sagitta** - distance from the center of the arc to the center of its base"

Source: https://ezdxf.readthedocs.io/en/stable/math/core.html (accessed 2026-12-26)

The full circle variant of the same generator:

> "def flattening(self, sagitta: float) -> Iterator[Vec2]:
>     \"\"\"Approximates the circle by vertices.
>
>     Args:
>         sagitta: maximum distance from the center of an arc segment to the center of its chord
>
>     Yields:
>         Vertices of a closed polygon. The first vertex is the same as the last vertex.
>     \"\"\"
>     from .arc import arc_segment_count
>     count = arc_segment_count(self.radius, math.tau, sagitta)
>     yield from self.vertices(np.linspace(0.0, math.tau, count + 1))"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/circle.py (accessed 2026-12-26)

### 3.2 Tolerance-driven flattening step (lyon, Apache-2.0 / MIT)

> "/// Finds the interval of the beginning of the curve that can be approximated with a
> /// line segment.
> fn flattening_step(&self, tolerance: S) -> S {
>     // cos(theta) = (r - tolerance) / r
>     // angle = 2 * theta
>     // s = angle / sweep
>
>     // Here we make the approximation that for small tolerance values we consider
>     // the radius to be constant over each approximated segment.
>     let r = (self.from() - self.center).length();
>     let a = S::TWO * S::acos((r - tolerance) / r);
>     let result = S::min(a / self.sweep_angle.radians.abs(), S::ONE);
>
>     if result < S::EPSILON {
>         return S::ONE;
>     }
>
>     result
> }"

> "/// Returns the flattened representation of the curve as an iterator, starting *after* the
> /// current point.
> pub fn flattened(&self, tolerance: S) -> Flattened<S> {"

Source: https://docs.rs/lyon_geom/latest/src/lyon_geom/arc.rs.html (accessed 2026-12-26)

### 3.3 Maximum-deviation tolerance for curve subdivision (Cairo, LGPL, documentation only)

> "Sets the tolerance used when converting paths into trapezoids. Curved segments of the path
> will be subdivided until the maximum deviation between the original path and the polygonal
> approximation is less than _tolerance_ . The default value is 0.1. A larger ..."

> "tolerance - the tolerance, in device units (typically pixels)"

Source: https://www.cairographics.org/manual/cairo-cairo-t.html (accessed 2026-12-26)

### 3.4 Chordal deflection point distribution (Open CASCADE, LGPL, documentation only)

> "This class computes a distribution of points on a curve. The points may respect the
> deflection. The algorithm is not based on the classical prediction (with second derivative of
> curve), but either on the evaluation of the distance between the mid point and the point of
> mid parameter of the two points, or the distance between the mid point and the point at
> parameter 0.5 on the cubic interpolation of the two points and their tangents."

Source: https://occt3d.com/dev/doc/refman/html/_g_c_pnts___quasi_uniform_deflection_8hxx.html (accessed 2026-12-26)

### 3.5 Fixed point count per circle (Boost.Geometry, BSL-1.0)

> "Let the buffer create rounded corners."

> "It creates a rounded corners around each convex vertex. It can be applied for
> (multi)linestrings and (multi)polygons. This strategy is only applicable for Cartesian
> coordinate systems."

> "| join_round(std::size_t points_per_circle = default_points_per_circle) | Constructs the
> strategy. | **std::size_t**: _points_per_circle_: Number of points (minimum 4) that would be used
> for a full circle |"

Source: https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/strategies/strategy_buffer_join_round.html (accessed 2026-12-26)

The point-circle strategy of the same library:

> "| point_circle(std::size_t count = default_points_per_circle) | Constructs the strategy. |
> **std::size_t**: _count_: Number of points (minimum 3) for the created circle |"

Source: https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/strategies/strategy_buffer_point_circle.html (accessed 2026-12-26)

### 3.6 Segment-length driven approximation (QCAD, GPL, published API reference)

> "RPolyline approximateWithLines(double segmentLength, double angle=0.0) const"

Source: http://qcad.org/api/classes/RArc/ (accessed 2026-12-26)

### 3.7 Arc to Bezier approximation for display (ezdxf, MIT)

> "ARC and ELLIPSE entities are approximated by multiple cubic Bezier-curves, which are close
> enough for display rendering. Non-rational SPLINES of 3rd degree can be represented exact as
> multiple cubic Bezier-curves, other B-splines will be approximated. The XLINE and the RAY
> entities are not supported, because of their infinite nature."

Source: https://ezdxf.readthedocs.io/en/stable/path.html (accessed 2026-12-26)

### 3.8 Adaptive subdivision of a curve into short line segments (Anti-Grain Geometry, public documentation only)

The AGG research article states the general practice and the error criterion used for the
subdivision:

> "It's a common practice that the curves are approximated with a number of short line segments
> and it's the only efficient way to draw them. In this article I will try to explain a method of
> almost perfect approximation keeping the minimal number of points."

> "A better condition would be to calculate the distance between a point and a line. It's
> proportional to the actual error of approximation."

> "But after conducting of many experiments I found out that the sum of 3 distances works much
> better: ... Here we sum three distances: **d123+d1234+d234**. This criterion doesn't require
> forcing the first subdivision."

> "Then, after having even more experiments I discivered that the criterion with two distances
> works even better and it doesn't require forcing the first subdivision either. It's the sum of
> the distances **d2+d3**:"

> "That's it, we have a rather good estimation of the approximation error. Calculation of the
> distance between a point and a line can seem expensive, but it isn't. We don't even have to
> calculate square roots! Remember, all we need is just to estimate and compare the error
> (yes/no)."

Source: https://agg.sourceforge.net/antigrain.com/research/adaptive_bezier/index.html (accessed 2026-12-26)

---

## 4. Polyline-level operations (`tessellate_polyline`)

### 4.1 Vertex-removal simplification with a distance cost (CGAL, GPL / commercial, documentation only)

> "The specific way in which the removal cost is calculated is called the _cost_ function. The
> user can choose different strategies by choosing a cost function object."

> "This package provides the three cost functions formulated in [[1]]. As the cost function is a
> template argument of the simplification function, users can write and use their own. The
> provided cost functions are all based on measuring the Euclidean distance between a subsequence
> of the original polyline and the corresponding subsequence of the simplified polyline with the
> vertex whose cost is calculated being removed."

> "Let vertices `p`, `q`, and `r` be three consecutive vertices of a polyline constraint. If the
> vertex `q` is removed, the edges `(p,q)` and `(q,r)` would be replaced by the edge `(p,r)`."

> "## 2.1 Maximum Squared Distance
> The maximum squared distance is the maximum of the squared Euclidean distances between each
> point on the original polyline between `p` and `r` and the line segment `(p,r)`. Let s
> 0,...,s n be the points strictly between `p` and `r` on the original polyline. The cost of
> removing vertex `q` is: v 1=max{s q u a r e d _ d i s t a n c e((p,r),s i)|i=0,..,n}"

> "## 2.2 Scaled Maximum Squared Distance
> When it is important to preserve the separation of adjacent polylines, a variation of the
> maximum squared distance cost can be used. Here the maximum is divided by the minimum squared
> Euclidean distance between the candidate vertex `q` and all its adjacent vertices (except `p`
> and `r`). ..."

> "## 2.3 Hybrid Maximum Squared Distance
> The scaled maximum works well in areas with close neighboring polylines, while the absolute
> maximum works _better_ in areas where the polylines are far apart. ... The hybrid distance
> measure uses a parameter R to indicate which measure to use: if v 2 , i.e., the minimum
> distance to adjacent vertices, is below R, the scaled maximum is used, otherwise the absolute
> maximum is used."

Source: https://doc.cgal.org/latest/Polyline_simplification_2/index.html (accessed 2026-12-26)

### 4.2 Ramer-Douglas-Peucker simplification (geo, MIT)

> "Simplify `Geometries` using the Ramer-Douglas-Peucker algorithm."

> "Polygon Indices - Per-ring retained-index output for the index-returning simplification
> methods (`simplify_idx`, `simplify_vw_idx`, `simplify_vw_preserve_idx`) when ..."

Source: https://docs.rs/geo/latest/geo/algorithm/simplify/index.html (accessed 2026-12-26)

### 4.3 Path flattening with a maximum distance (ezdxf, MIT)

The `ezdxf.path` module exposes the flattening distance as an explicit parameter of the
path constructors:

> "* **distance** - maximum distance, see [`Path.flattening()`](https://ezdxf.readthedocs.io/en/stable/path.html#ezdxf.path.Path.flattening)"

> "* **segments** - minimum segment count per Bezier curve to flatten polyline paths"

Source: https://ezdxf.readthedocs.io/en/stable/path.html (accessed 2026-12-26)

The polyline construction tool of the same project carries the same flattening concept, and
documents why two different approximation strategies are not interchangeable:

> "The approximation is based on equally spaced parameters from 0 to `max_t` for a given segment
> count. The :meth:`flattening` method can not be used for the curve approximation, because the
> required parameter `t` is not logged by the flattening process."

> "Example to measure or divide a SPLINE entity:
> ...
> polyline = ConstructionPolyline(spline.flattening(0.01))
> print(f\"Entity {spline} has an approximated length of {polyline.length}\")"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/polyline.py (accessed 2026-12-26)

### 4.4 Empty path behaviour of the flattening entry points (ezdxf, MIT)

> "Contains only a start point, the length of the path is 0 and the methods
> [`Path.approximate()`](https://ezdxf.readthedocs.io/en/stable/path.html#ezdxf.path.Path.approximate),
> [`Path.flattening()`](https://ezdxf.readthedocs.io/en/stable/path.html#ezdxf.path.Path.flattening)
> and [`Path.control_vertices()`](https://ezdxf.readthedocs.io/en/stable/path.html#ezdxf.path.Path.control_vertices)
> do not yield any vertices."

Source: https://ezdxf.readthedocs.io/en/stable/path.html (accessed 2026-12-26)

---

## 5. Bounding box of an arc segment (`arc_segment_bounds`)

### 5.1 ezdxf: endpoints plus the main-axis points that fall inside the sweep (MIT)

> "QUARTER_ANGLES = [0, math.pi * 0.5, math.pi, math.pi * 1.5]"

> "@property
> def bounding_box(self) -> BoundingBox2d:
>     \"\"\"Returns the bounding box of the arc as :class:`BoundingBox2d` object.\"\"\"
>     bbox = BoundingBox2d((self.start_point, self.end_point))
>     bbox.extend(self.main_axis_points())
>     return bbox"

> "def main_axis_points(self) -> Iterator[Vec2]:
>     \"\"\"Yields the main axis points of the arc.\"\"\"
>     center: Vec2 = self.center
>     radius: float = self.radius
>     span: float = self.angle_span
>     for angle in QUARTER_ANGLES:
>         if self._is_angle_in_arc_range(math.degrees(angle), span):
>             yield center + Vec2.from_angle(angle, radius)"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py (accessed 2026-12-26)

The full-circle bounding box of the same project:

> "@property
> def bounding_box(self) -> BoundingBox2d:
>     \"\"\"Bounding box of the circle as :class:`BoundingBox2d` object.\"\"\"
>     radius = self.radius
>     center = self.center
>     return BoundingBox2d(
>         (
>             (center.x - radius, center.y - radius),
>             (center.x + radius, center.y + radius),
>         )
>     )"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/circle.py (accessed 2026-12-26)

### 5.2 lyon: exact box from endpoints and local extrema, plus a conservative box (Apache-2.0 / MIT)

> "/// Returns a conservative rectangle that contains the curve.
> pub fn fast_bounding_box(&self) -> Box2D<S> {
>     Transform::rotation(self.x_rotation).outer_transformed_box(&Box2D {
>         min: self.center - self.radii,
>         max: self.center + self.radii,
>     })
> }"

> "/// Returns a conservative rectangle that contains the curve.
> pub fn bounding_box(&self) -> Box2D<S> {
>     let from = self.from();
>     let to = self.to();
>     let mut min = Point::min(from, to);
>     let mut max = Point::max(from, to);
>     self.for_each_local_x_extremum_t(&mut |t| {
>         let p = self.sample(t);
>         min.x = S::min(min.x, p.x);
>         max.x = S::max(max.x, p.x);
>     });
>     self.for_each_local_y_extremum_t(&mut |t| {
>         let p = self.sample(t);
>         min.y = S::min(min.y, p.y);
>         max.y = S::max(max.y, p.y);
>     });
>
>     Box2D { min, max }
> }"

> "pub fn for_each_local_x_extremum_t<F>(&self, cb: &mut F)
> where
>     F: FnMut(S),
> {
>     let rx = self.radii.x;
>     let ry = self.radii.y;
>     let a1 = Angle::radians(-S::atan(ry * Float::tan(self.x_rotation.radians) / rx));
>     let a2 = Angle::pi() + a1;
>
>     self.for_each_extremum_inner(a1, a2, cb);
> }"

Source: https://docs.rs/lyon_geom/latest/src/lyon_geom/arc.rs.html (accessed 2026-12-26)

---

## 6. Angle containment on an arc (`is_angle_on_arc`)

### 6.1 ezdxf: modulo offset test with an angular tolerance and a full-circle case (MIT)

> "# Distance tolerance for lengths:
> DIST_TOL = 1e-12
> # Angle tolerance in degrees for validation and range tests. This value is
> # close to the 1e-13 degree internal tolerance of arc_angle_span_deg() and
> # avoids classifying near-full arcs as full circles:
> ANGLE_TOL_DEG = 1e-12"

> "def _is_angle_in_arc_range(self, angle: float, span: float | None = None) -> bool:
>     if span is None:
>         span = self.angle_span
>     if span >= 360.0 - ANGLE_TOL_DEG:
>         return True
>     start: float = self.start_angle % 360.0
>     offset: float = (angle - start) % 360.0
>     if offset <= span + ANGLE_TOL_DEG:
>         return True
>     return offset >= 360.0 - ANGLE_TOL_DEG"

> "def _is_point_in_arc_range(self, point: Vec2, span: float | None = None) -> bool:
>     # The point has to be on the circle defined by the arc, this is not
>     # tested here! Helper tool to check intersections.
>     angle: float = (point - self.center).angle_deg
>     return self._is_angle_in_arc_range(angle, span)"

> "@property
> def angle_span(self) -> float:
>     \"\"\"Returns the counter-clockwise angle span in degrees. The angle span is in the range
>     [0, 360]. A full circle returns 360.
>     \"\"\"
>     return arc_angle_span_deg(self.start_angle, self.end_angle)"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py (accessed 2026-12-26)

The related "passes the zero angle" test of the same class:

> "@property
> def is_passing_zero(self) -> bool:
>     \"\"\"Returns ``True`` if the arc passes the x-axis (0 degree). A full circle always passes
>     the x-axis. \"\"\"
>     span: float = self.angle_span
>     if span >= 360.0 - ANGLE_TOL_DEG:
>         return True
>     start: float = self.start_angle % 360.0
>     return start + span >= 360.0 - ANGLE_TOL_DEG"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py (accessed 2026-12-26)

### 6.2 SVG 1.1: sweep sign and angle range rules (W3C Recommendation)

> "where [theta] 1 is fixed in the range [-]360[deg]<[delta][theta]<360[deg] such that:
> if fS=0, then [delta][theta]<0,
> else if fS=1, then [delta][theta]>0."

Source: https://www.w3.org/TR/SVG11/implnote.html (accessed 2026-12-26)

### 6.3 lyon: sweep normalisation and the large-arc/sweep flags derived back from the sweep angle (Apache-2.0 / MIT)

> "let two_pi = S::TWO * S::PI();
> let mut sweep_angle = (end_v.angle_from_x_axis() - start_angle).radians % two_pi;
> if arc.flags.sweep && sweep_angle < S::ZERO {
>     sweep_angle += two_pi;
> } else if !arc.flags.sweep && sweep_angle > S::ZERO {
>     sweep_angle -= two_pi;
> }"

> "pub fn to_svg_arc(&self) -> SvgArc<S> {
>     ...
>     sweep: self.sweep_angle.get() >= S::ZERO,
>     large_arc: S::abs(self.sweep_angle.get()) >= S::PI(),
> }"

Source: https://docs.rs/lyon_geom/latest/src/lyon_geom/arc.rs.html (accessed 2026-12-26)

### 6.4 QCAD: angle normalisation and sweep sign handling (GPL, published API reference)

> "void setStartAngle(double startAngle) Sets the start angle, normalizing it to [0, 2[pi])."

> "void setEndAngle(double endAngle) Sets the end angle, normalizing it to [0, 2[pi])."

> "void setSweep(double s) Sets the sweep angle (end = start + s); sets reversed if s < 0."

> "void setReversed(bool reversed) Sets the arc direction: true = clockwise, false =
> counter-clockwise."

> "virtual bool reverse() Reverses the arc direction by swapping start/end angles and toggling
> the reversed flag."

Source: http://qcad.org/api/classes/RArc/ (accessed 2026-12-26)

---

## 7. Line against circle (`intersect_line_circle`)

### 7.1 ezdxf: closest-point projection, tangent tolerance, no-intersection case (MIT)

> "def intersect_ray(
>     self, ray: ConstructionRay, abs_tol: float = 1e-10
> ) -> Sequence[Vec2]:
>     \"\"\"Returns the intersection points of the circle and `ray`.
>
>     Args:
>         ray: intersection ray
>         abs_tol: absolute tolerance for the tangent test
>
>     Returns:
>         Tuple of intersection points as :class:`Vec2` objects:
>
>         =========== ==========================================
>         tuple size Description
>         =========== ==========================================
>         0            no intersection
>         1            ray touches the circle
>         2            ray intersects the circle at two points
>         =========== ==========================================
>     \"\"\"
>     ...
>     if math.isclose(distance, self.radius, rel_tol=0.0, abs_tol=abs_tol):
>         if distance == 0.0:
>             return (self.point_at(ray.angle),)
>         return (self.point_at((closest - self.center).angle),)
>     if distance > self.radius:
>         return ()
>     half_chord = math.sqrt((self.radius - distance) * (self.radius + distance))
>     return (
>         closest - direction * half_chord,
>         closest + direction * half_chord,
>     )"

> "def intersect_line(
>     self, line: ConstructionLine, abs_tol: float = 1e-10
> ) -> Sequence[Vec2]:
>     \"\"\"Returns the intersection points of the circle and `line`.
>
>     Args:
>         line: intersection line
>         abs_tol: absolute tolerance for the tangent and endpoint tests
>
>     Returns:
>         Tuple of intersection points as :class:`Vec2` objects:
>
>         =========== ==========================================
>         tuple size Description
>         =========== ==========================================
>         0            no intersection
>         1            line intersects or touches the circle at one point
>         2            line intersects the circle at two points
>         =========== ==========================================
>     \"\"\"
>     ...
>     return tuple(
>         point
>         for point in self.intersect_ray(line.ray, abs_tol=abs_tol)
>         if is_point_in_line_range(line.start, line.end, point, abs_tol)
>     )"

> "def is_point_in_line_range(
>     start: Vec2, end: Vec2, point: Vec2, abs_tol: float = 0.0
> ) -> bool:
>     \"\"\"Returns ``True`` if `point` is in the range of the line from `start` to `end` or within
>     `abs_tol` of an endpoint.
>     \"\"\"
>     ...
>     # Rounding can move an intersection just past an endpoint.
>     return min(start_dist_sq, end_dist_sq) <= abs_tol * abs_tol"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/circle.py (accessed 2026-12-26)

### 7.2 Open CASCADE: intersection points and tangential intersection segments (LGPL, documentation only)

> "Creates an object and computes the intersections between the curves C1 and C2."

> "Tolerance value Tol, defaulted to 1.0e-6, defines the precision of computing the intersection
> points. In case of a tangential intersection, Tol also defines the size of intersection
> segments (limited portions of the curves) where the distance between all points from two
> curves (or a curve in case of self-intersection) is less than Tol."

> "Warning Use functions NbPoints and NbSegments to obtain the number of solutions. If the
> algorithm finds no intersections NbPoints and NbSegments return 0."

> "int NbPoints() const
> Returns the number of intersection-points in case of cross intersections. NbPoints returns 0 if
> no intersections were found."

> "int NbSegments() const
> Returns the number of tangential intersections. NbSegments returns 0 if no intersections were
> found."

> "void Segment(const int Index, Handle(Geom2d_Curve)& Curve1, Handle(Geom2d_Curve)& Curve2) const
> Use this syntax only to get solutions of tangential intersection between two curves. Output
> values Curve1 and Curve2 are the intersection segments on the first curve and on the second
> curve accordingly. Parameter Index defines a number of computed solution. An intersection
> segment is a portion of an initial curve limited by two points. The distance from each point of
> this segment to the other curve is less or equal to the tolerance value assigned at the time of
> construction or in function Init (this value is defaulted to 1.0e-6)."

Source: https://occt3d.com/dev/doc/refman/html/class_geom2d_a_p_i___inter_curve_curve.html (accessed 2026-12-26)

### 7.3 CGAL: uniform intersection entry point for line/arc/circle objects (GPL / commercial, documentation only)

> "Since both the number of intersections, if any, and types of the intersection results depend
> on the arguments, the function expects an output iterator on `K::Intersect_2(Type1, Type2)` as
> presented below.
>
> * `Line_2<CircularKernel>` or
> * `Line_arc_2<CircularKernel>` or
> * `Circle_2<CircularKernel>` or
> * `Circular_arc_2<CircularKernel>`"

> "Constructs the intersection elements between the two input objects and stores them in the
> OutputIterator in lexicographic order, where both, `Type1` and `Type2`, can be either."

Source: https://doc.cgal.org/latest/Kernel_23/group__intersection__circular__grp.html (accessed 2026-12-26)

---

## 8. Circle against circle (`intersect_circle_circle`)

### 8.1 ezdxf: concentric, external tangent, internal tangent, two-point cases (MIT)

> "def intersect_circle(
>     self, other: ConstructionCircle, abs_tol: float = 1e-10
> ) -> Sequence[Vec2]:
>     \"\"\"Returns the intersection points of the circle and `other`.
>
>     Args:
>         other: intersection circle
>         abs_tol: absolute tolerance for the tangent test
>
>     Returns:
>         Tuple of intersection points as :class:`Vec2` objects:
>
>         =========== ==========================================
>         tuple size Description
>         =========== ==========================================
>         0            no intersection
>         1            the circles touch at one point
>         2            the circles intersect at two points
>         =========== ==========================================
>     \"\"\"
>     ...
>     if distance <= abs_tol:
>         # Concentric circles do not intersect by definition.
>         return ()
>     d_max = r1 + r2
>     d_min = abs(r1 - r2)
>     external_tangent = math.isclose(distance, d_max, rel_tol=0.0, abs_tol=abs_tol)
>     internal_tangent = math.isclose(distance, d_min, rel_tol=0.0, abs_tol=abs_tol)
>     if not (d_min <= distance <= d_max or external_tangent or internal_tangent):
>         return ()
>     angle = offset.angle
>     if external_tangent:
>         return (self.point_at(angle),)
>     if internal_tangent:
>         if r1 >= r2:
>             return (self.point_at(angle),)
>         return (self.point_at(angle + math.pi),)
>     unit = offset / distance
>     # Distance from the circle center to the chord along the center line:
>     base_distance = (distance * distance + (r1 - r2) * (r1 + r2)) / (2.0 * distance)
>     half_chord_squared = (r1 - base_distance) * (r1 + base_distance)
>     base = self.center + unit * base_distance
>     if half_chord_squared <= 0.0:
>         return (self.point_at((base - self.center).angle),)
>     half_chord = math.sqrt(half_chord_squared)
>     normal = unit.orthogonal()
>     return (
>         base + normal * half_chord,
>         base - normal * half_chord,
>     )"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/circle.py (accessed 2026-12-26)

### 8.2 ezdxf: the same test restricted to an arc (MIT)

> "def intersect_circle(
>     self, circle: ConstructionCircle, abs_tol: float = 1e-10
> ) -> Sequence[Vec2]:
>     \"\"\"Returns the intersection points of the arc and `circle`.
>
>     Args:
>         circle: intersection circle
>         abs_tol: absolute tolerance for the tangent test
>
>     Returns:
>         List of intersection points as :class:`Vec2` objects:
>
>         =========== ==========================================
>         List length Description
>         =========== ==========================================
>         0            no intersection
>         1            circle intersects or touches the arc at one point
>         2            circle intersects the arc at two points
>         =========== ==========================================
>     \"\"\"
>     ...
>     span: float = self.angle_span
>     return [
>         point
>         for point in self.circle.intersect_circle(circle, abs_tol)
>         if self._is_point_in_arc_range(point, span)
>     ]"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py (accessed 2026-12-26)

### 8.3 CGAL: multiplicity-tagged intersection points (GPL / commercial, documentation only)

> "* `std::pair<Circular_arc_point_2<CircularKernel>, unsigned>`, where the unsigned integer is the
> multiplicity of the corresponding intersection point between `obj1` and `obj2`,
> * `Circular_arc_2<CircularKernel>` in case of an overlap of two circular arcs,
> * `Line_arc_2<CircularKernel>` in case of an overlap of two line segments or
> * `Line_2<CircularKernel>` or `Circle_2<CircularKernel>` in case of two equal input lines or
> circles."

Source: https://doc.cgal.org/latest/Kernel_23/group__intersection__circular__grp.html (accessed 2026-12-26)

### 8.4 CGAL: the arc and circle object model of the circular kernel (GPL / commercial, documentation only)

> "The goal of the circular kernel is to offer to the user a large set of functionalities on
> circles and circular arcs in the plane. All the choices (interface, robustness, representation,
> and so on) made here are consistent with the choices made in the CGAL kernel, for which we refer
> the user to the 2D kernel manual."

> "Three new main geometric objects are introduced by `Circular_kernel_2`: circular arcs, points
> of circular arcs (used in particular for endpoints of arcs and intersection points between
> arcs) and line segments whose endpoints are points of this new type."

> "The robustness of the package relies on the fact that the algebraic kernel provides exact
> computations on algebraic objects."

Source: https://doc.cgal.org/latest/Circular_kernel_2/index.html (accessed 2026-12-26)

The concept page of the same package states the ordering of the reported results:

> "`intersections` iterates on elements of type `CGAL::Object`, in lexicographic order."

Source: https://doc.cgal.org/latest/Circular_kernel_2/classCircularKernel_1_1Intersect__2.html (accessed 2026-12-26)

### 8.5 Open CASCADE: cross intersections versus tangential intersections (LGPL, documentation only)

See the `Geom2dAPI_InterCurveCurve` quotes in section 7.2; the same page separates "cross
intersections" counted by `NbPoints` from "tangential intersections" counted by `NbSegments`.

Source: https://occt3d.com/dev/doc/refman/html/class_geom2d_a_p_i___inter_curve_curve.html (accessed 2026-12-26)

### 8.6 KiCad: arc against arc intersection (GPL, published API reference)

> "Find intersection points between this arc and another arc."

Source: https://docs.kicad.org/doxygen/classSHAPE__ARC.html (accessed 2026-12-26)

---

## 9. Line against arc (`intersect_line_arc`)

### 9.1 ezdxf: full-circle intersection followed by an arc-range filter (MIT)

> "def intersect_line(
>     self, line: ConstructionLine, abs_tol: float = 1e-10
> ) -> Sequence[Vec2]:
>     \"\"\"Returns the intersection points of the arc and `line`.
>
>     Args:
>         line: intersection line
>         abs_tol: absolute tolerance for the tangent and line endpoint tests
>
>     Returns:
>         List of intersection points as :class:`Vec2` objects:
>
>         =========== ==========================================
>         List length Description
>         =========== ==========================================
>         0            no intersection
>         1            line intersects or touches the arc at one point
>         2            line intersects the arc at two points
>         =========== ==========================================
>     \"\"\"
>     assert isinstance(line, ConstructionLine)
>     span: float = self.angle_span
>     return [
>         point
>         for point in self.circle.intersect_line(line, abs_tol)
>         if self._is_point_in_arc_range(point, span)
>     ]"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py (accessed 2026-12-26)

The ray variant of the same operation on the arc class:

> "def intersect_ray(
>     self, ray: ConstructionRay, abs_tol: float = 1e-10
> ) -> Sequence[Vec2]:
>     \"\"\"Returns the intersection points of the arc and `ray`. ...
>     span: float = self.angle_span
>     return [
>         point for point in self.circle.intersect_ray(ray, abs_tol) if self._is_point_in_arc_range(point, span)
>     ]"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py (accessed 2026-12-26)

Arc against arc of the same class:

> "def intersect_arc(
>     self, other: ConstructionArc, abs_tol: float = 1e-10
> ) -> Sequence[Vec2]:
>     \"\"\"Returns the intersection points of the arc and `other`. ...
>     span: float = self.angle_span
>     other_span: float = other.angle_span
>     return [
>         point
>         for point in self.circle.intersect_circle(other.circle, abs_tol)
>         if self._is_point_in_arc_range(point, span)
>         and other._is_point_in_arc_range(point, other_span)
>     ]"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py (accessed 2026-12-26)

### 9.2 CGAL: the arc is a first-class object with its own point type (GPL / commercial, documentation only)

> "Three new main geometric objects are introduced by `Circular_kernel_2`: circular arcs, points
> of circular arcs (used in particular for endpoints of arcs and intersection points between
> arcs) and line segments whose endpoints are points of this new type."

> "* `Line_2<CircularKernel>` or
> * `Line_arc_2<CircularKernel>` or
> * `Circle_2<CircularKernel>` or
> * `Circular_arc_2<CircularKernel>`"

Sources:
https://doc.cgal.org/latest/Circular_kernel_2/index.html (accessed 2026-12-26)
https://doc.cgal.org/latest/Kernel_23/group__intersection__circular__grp.html (accessed 2026-12-26)

### 9.3 Open CASCADE: the same intersector works on 2D curves (LGPL, documentation only)

> "Geom2dAPI_InterCurveCurve(const Handle(Geom2d_Curve)& C1, const Handle(Geom2d_Curve)& C2, const
> double Tol=1.0e-6)
> Creates an object and computes the intersections between the curves C1 and C2."

Source: https://occt3d.com/dev/doc/refman/html/class_geom2d_a_p_i___inter_curve_curve.html (accessed 2026-12-26)

### 9.4 KiCad: line/segment collision queries on the arc object (GPL, published API reference)

> "bool Collide(const SEG& aSeg, int aClearance=0, int *aActual=nullptr, ...)"

> "bool sliceContainsPoint(const VECTOR2I& aPtA, const VECTOR2I& aPtB, int64_t &aDistSq) const"

Source: https://docs.kicad.org/doxygen/classSHAPE__ARC.html (accessed 2026-12-26)

---

## 10. Edge cases collected from the surveyed systems

### 10.1 NaN and Inf

ezdxf rejects a non-finite radius at construction time:

> "Args: center: center point as :class:`Vec2` compatible object radius: circle radius, must be
> finite and > 0 Raises: ValueError: if `radius` is not finite or <= 0"

> "self.radius = float(radius)
> if not math.isfinite(self.radius) or self.radius <= 0.0:
>     raise ValueError(\"Radius has to be finite and > 0.\")"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/circle.py (accessed 2026-12-26)

lyon asserts on NaN input in the SVG arc conversion:

> "debug_assert!(!arc.from.x.is_nan());
> debug_assert!(!arc.from.y.is_nan());
> debug_assert!(!arc.to.x.is_nan());
> debug_assert!(!arc.to.y.is_nan());
> debug_assert!(!arc.radii.x.is_nan());
> debug_assert!(!arc.radii.y.is_nan());
> debug_assert!(!arc.x_rotation.get().is_nan());"

Source: https://docs.rs/lyon_geom/latest/src/lyon_geom/arc.rs.html (accessed 2026-12-26)

### 10.2 Zero length, zero area, zero sweep

ezdxf, zero-length chord:

> "A zero-length chord (equal `start_point` and `end_point`) returns a degenerate arc with radius
> ``0``."

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/bulge.py (accessed 2026-12-26)

ezdxf, degenerate arc angle generation:

> "A degenerate arc yields `num` copies of the start angle."

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py (accessed 2026-12-26)

ezdxf, identical construction points rejected:

> "def validate_start_and_end_point(
>     start_point: UVec, end_point: UVec
> ) -> tuple[Vec2, Vec2]:
>     \"\"\"Validates that `start_point` and `end_point` are different points. ...
>     Raises:
>         ValueError: if the points are identical
>     \"\"\"
>     ...
>     if start_point == end_point:
>         raise ValueError(\"Start- and end point have to be different points.\")"

> "Raises: ValueError: if the points are identical or `angle` is 0 or a multiple of 360"

> "ValueError(\"Angle can not be 0 or a multiple of 360.\")"

> "Raises: ValueError: if the points are identical, `radius` is <= 0, or `radius` is smaller than
> half the distance between the points"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py (accessed 2026-12-26)

ezdxf, collinear points in the three-point construction:

> "Returns: bulge value, ``0`` if the three points are collinear or if two of them are equal"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/bulge.py (accessed 2026-12-26)

ezdxf, circle from three points:

> "Raises: ValueError: if the points are collinear, or if two points are coincident within
> tolerance"

> "if abs(cross) <= ABS_TOL * b.magnitude * c.magnitude:
>     raise ValueError(\"Points are collinear.\")"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/circle.py (accessed 2026-12-26)

lyon, a zero-radius SVG arc is not an arc:

> "assert!(!arc.is_straight_line());"

Source: https://docs.rs/lyon_geom/latest/src/lyon_geom/arc.rs.html (accessed 2026-12-26)

SVG 1.1, zero radius is turned into a straight line:

> "Step 1: Ensure radii are non-zero
> If r x=0 or r y=0, then treat this as a straight line from (x 1,y 1) to (x 2,y 2) and stop.
> Otherwise,"

Source: https://www.w3.org/TR/SVG11/implnote.html (accessed 2026-12-26)

ezdxf, an arc whose sweep collapses produces no vertices:

> "if radius <= 0.0:
>     return
> span: float = self.angle_span
> if span == 0.0:
>     return"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py (accessed 2026-12-26)

### 10.3 Parallel, coincident and tangent inputs

ezdxf, concentric circles:

> "if distance <= abs_tol:
>     # Concentric circles do not intersect by definition.
>     return ()"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/circle.py (accessed 2026-12-26)

ezdxf, tangent detection is done with an absolute tolerance and no relative term:

> "external_tangent = math.isclose(distance, d_max, rel_tol=0.0, abs_tol=abs_tol)
> internal_tangent = math.isclose(distance, d_min, rel_tol=0.0, abs_tol=abs_tol)"

> "if math.isclose(distance, self.radius, rel_tol=0.0, abs_tol=abs_tol):
>     if distance == 0.0:
>         return (self.point_at(ray.angle),)
>     return (self.point_at((closest - self.center).angle),)"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/circle.py (accessed 2026-12-26)

CGAL, equal input objects are reported as an overlap object rather than as points:

> "* `Line_2<CircularKernel>` or `Circle_2<CircularKernel>` in case of two equal input lines or
> circles."

Source: https://doc.cgal.org/latest/Kernel_23/group__intersection__circular__grp.html (accessed 2026-12-26)

Open CASCADE, a tangential intersection is reported as a segment pair sized by the tolerance:

> "In case of a tangential intersection, Tol also defines the size of intersection segments
> (limited portions of the curves) where the distance between all points from two curves (or a
> curve in case of self-intersection) is less than Tol."

Source: https://occt3d.com/dev/doc/refman/html/class_geom2d_a_p_i___inter_curve_curve.html (accessed 2026-12-26)

ezdxf, an intersection point that rounding pushed past a segment endpoint is kept:

> "# Rounding can move an intersection just past an endpoint.
> return min(start_dist_sq, end_dist_sq) <= abs_tol * abs_tol"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/circle.py (accessed 2026-12-26)

### 10.4 Range overflow and out-of-range parameters

SVG 1.1, radii that are too small for the chord are scaled up, which turns the two-solution case
into the single-solution case:

> "Note: As a consequence of the radii corrections in this section, equation (F.6.5.2) for the
> center of the ellipse always has at least one solution (i.e. the radicand is never negative).
> In the case that the radii are scaled up using equation (F.6.6.3), the radicand of (F.6.5.2)
> is zero and there is exactly one solution for the center of the ellipse."

> "Step 2: Ensure radii are positive
> Take the absolute value of r x and r y:"

Source: https://www.w3.org/TR/SVG11/implnote.html (accessed 2026-12-26)

ezdxf, a chord longer than the diameter yields the zero bulge:

> "if x > 1.0:
>     # the chord is too long for the given radius
>     # tolerate floating point inaccuracies at the semicircle boundary:
>     return 1.0 if math.isclose(x, 1.0, rel_tol=_TOLERANCE) else 0.0"

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/bulge.py (accessed 2026-12-26)

ezdxf, a chord length that cannot be formed at the given radius:

> "Returns 0 if the radius is zero or the radius is too small for the given chord length to
> create an arc."

Source: https://ezdxf.readthedocs.io/en/stable/math/core.html (accessed 2026-12-26)

ezdxf, a sagitta outside the valid range reduces the approximation to a single segment:

> "Returns 1 if `radius`, `angle` or `sagitta` is not positive, or if `sagitta` is greater than
> 2 * radius."

Source: https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py (accessed 2026-12-26)

### 10.5 Numerical tolerances observed

| System | Quantity | Documented value | Source |
|---|---|---|---|
| ezdxf | angle tolerance for arc range tests | `ANGLE_TOL_DEG = 1e-12` | https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py (2026-12-26) |
| ezdxf | length tolerance | `DIST_TOL = 1e-12` | https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py (2026-12-26) |
| ezdxf | tangent test tolerance for intersections | `abs_tol: float = 1e-10` | https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/circle.py (2026-12-26) |
| ezdxf | bulge semicircle / collinearity tolerance | `_TOLERANCE = 1e-12` | https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/bulge.py (2026-12-26) |
| ezdxf | circle construction collinearity tolerance | `ABS_TOL = 1e-12` | https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/circle.py (2026-12-26) |
| ezdxf | bulge magnitude beyond which an arc is a straight segment | "bulge values beyond 1e12 describe arcs which are indistinguishable from straight segments" | https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/bulge.py (2026-12-26) |
| ezdxf | bulge magnitude below which an arc is a straight segment | "Treat bulge values below the required accuracy (e.g. ``abs(bulge) < 1e-6``) as straight segments" | https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/bulge.py (2026-12-26) |
| Open CASCADE | default intersection tolerance | "the double Tol=1.0e-6" | https://occt3d.com/dev/doc/refman/html/class_geom2d_a_p_i___inter_curve_curve.html (2026-12-26) |
| Cairo | default path subdivision tolerance | "The default value is 0.1." | https://www.cairographics.org/manual/cairo-cairo-t.html (2026-12-26) |
| Boost.Geometry | minimum points for a full circle | "Number of points (minimum 4) that would be used for a full circle" | https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/strategies/strategy_buffer_join_round.html (2026-12-26) |
| Boost.Geometry | minimum points for a created circle | "Number of points (minimum 3) for the created circle" | https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/strategies/strategy_buffer_point_circle.html (2026-12-26) |
| lyon | flattening step floor | "if result < S::EPSILON { return S::ONE; }" | https://docs.rs/lyon_geom/latest/src/lyon_geom/arc.rs.html (2026-12-26) |

### 10.6 Degenerate control-point configurations during curve subdivision (Anti-Grain Geometry, public documentation only)

> "You can calculate the distance between points **1** and **4** in the simplest case. It's a bad
> criterion because initially points **1** and **4** may coincide. Well, there is a workaround,
> namely that we **force** the subdivision the first time."

> "Initially I thought that the distance between point **1234** and line **(1-4)** is enough. It
> can be zero in a "Z" case, for example, **(100, 100, 200, 100, 100, 200, 200, 200)**."

> "It's simply the distance between point **1234** and the midpoint of **1-4**. It's totally
> different from estimating of the distance between a point and a line. His method also gives us
> quite appropriate result, although it's still generally worse. But it has a very important
> advantage. It handles the collinear case, when the control points have the following order:
> `2--------1---------4----------3`"

> "Any method with the criterion of line-point distance will fail in this case. There will be just
> one line segment **1-4**, which is obviously wrong."

> "The only thing we need to do is to enforce subdivision one time, because There can be a "Z" case
> mentioned above."

Source: https://agg.sourceforge.net/antigrain.com/research/adaptive_bezier/index.html (accessed 2026-12-26)

---

## 11. Side-by-side summary of the algorithms as documented by the surveyed systems

| Operation | ezdxf (MIT) | lyon (Apache-2.0/MIT) | SVG 1.1 (W3C) | Open CASCADE (LGPL) | CGAL (GPL/commercial) | Boost.Geometry (BSL-1.0) | Cairo (LGPL) | QCAD (GPL) | Anti-Grain Geometry (documentation only) |
|---|---|---|---|---|---|---|---|---|---|
| Arc from chord | bulge = sagitta / half-chord; sign selects side; bulge 0 = line | `from_svg_arc` on endpoints + radii + flags | endpoints + radii + large-arc/sweep flags, centre computed | - | `Circular_arc_2` / `Circle_2` objects | - | - | centre + radius + start/end angles | - |
| Arc tessellation | sagitta tolerance -> `arc_segment_count` -> equally spaced angles | `flattening_step` from `2*acos((r-tol)/r)` | - | deflection-based point distribution | - | fixed `points_per_circle` | maximum-deviation subdivision | `approximateWithLines(segmentLength)` | curve subdivided into short line segments; error estimated from point-to-line distances (sum d2+d3) |
| Polyline operation | `Path.flattening(distance)`, `ConstructionPolyline` | `split`, `split_range` | - | - | vertex-removal cost functions | - | - | `approximateWithLines` | curve approximated by a number of short line segments |
| Arc bounds | endpoints + quarter-axis points inside sweep | endpoints + local x/y extrema (exact) / rotated radii box (conservative) | - | - | - | - | - | - |
| Angle on arc | `(angle - start) % 360 <= span + 1e-12` | sweep sign rules, `to_svg_arc` flags | delta-theta fixed to (-360, 360) with sweep sign | - | - | - | `cairo_arc` increasing-angle rule | angles normalised to [0, 2pi) |
| Line vs circle | closest-point projection, `abs_tol=1e-10` tangent test | - | - | `Geom2dAPI_InterCurveCurve`, `Tol=1e-6`, tangential segments | `CGAL::intersection` with `Intersect_2` | - | - | - |
| Circle vs circle | concentric -> none, tangent via `isclose(abs_tol)`, chord formula | - | - | cross vs tangential point counts | multiplicity-tagged points, overlap objects | - | - | - |
| Line vs arc | circle intersection filtered by arc range | - | - | same intersector on 2D curves | `Circular_arc_2` + `Line_arc_2` | - | - | `Collide(SEG, ...)` |

---

## 12. Items with fewer than 2-3 verified precedents

* **"Chord frame" / "chord_frame" (the term itself).** No surveyed system uses the term
  "chord frame". Three or more systems document the underlying representations it maps onto
  (ezdxf bulge on a chord, SVG endpoint parameterization, QCAD / SolveSpace / ezdxf
  centre+radius+angles), but none documents a named "chord frame" construct.
* **`ChordFrame::at` as a single point-evaluation entry point.** The nearest documented
  equivalents are lyon `Arc::sample(t)` / `sample_tangent(t)` / `get_angle(t)`, ezdxf
  `ConstructionArc.vertices(angles)` / `ConstructionCircle.point_at(angle)`, and the
  `arc_chord_length` / `arc_segment_count` helpers. No surveyed system documents a chord-frame
  based evaluator with its own tolerance statement.
* **`arc_segment_bounds`.** Exact arc-specific bounding boxes with a documented rule were found
  in two systems only: ezdxf (`bounding_box` plus `main_axis_points`) and lyon (`bounding_box`
  plus `for_each_local_x_extremum_t` / `for_each_local_y_extremum_t`, and the conservative
  `fast_bounding_box`). QCAD and KiCad expose arc bounding boxes through their parent shape
  classes, but no arc-specific bounding rule text was captured from their documentation in this
  research pass.
* **`tessellate_polyline`.** No surveyed system documents a function with exactly this role.
  The documented neighbours are polyline simplification (CGAL 2D Polyline Simplification, geo
  `simplify`), path/curve flattening (ezdxf `Path.flattening()`, `ConstructionPolyline`) and
  curve subdivision (Cairo `cairo_set_tolerance`).
* **`intersect_line_arc`.** Only ezdxf documents the "intersect with the supporting circle, then
  filter by the arc range" contract explicitly. CGAL and Open CASCADE document arc objects and
  their intersections, but the filtering rule itself was not present in the captured documentation
  text.
* **NaN and Inf policy for angles and coordinates.** Explicit NaN/finiteness handling was
  documented in ezdxf (the circle radius is checked for finiteness) and lyon
  (`debug_assert!(!...is_nan())`). No
  documented NaN or Inf policy was found in the captured pages of SVG 1.1, Cairo, Boost.Geometry,
  Open CASCADE, CGAL, QCAD, SolveSpace or KiCad.
* **Range overflow (very large coordinate or radius values).** The captured pages document
  out-of-range SVG radii (scaled up) and out-of-range DXF bulges (> 1e12 treated as a straight
  segment). No documented coordinate-range limit was captured from a 2D kernel with an explicit
  numeric bound, so this item remains with a single-line precedent per system rather than a
  cross-system table.

---

## 13. Source list (all accessed 2026-12-26)

ezdxf (MIT) - documentation
1. https://ezdxf.readthedocs.io/en/stable/math/core.html
2. https://ezdxf.readthedocs.io/en/stable/dxfentities/lwpolyline.html
3. https://ezdxf.readthedocs.io/en/stable/path.html

ezdxf (MIT) - permissively licensed source files
4. https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/bulge.py
5. https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py
6. https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/circle.py
7. https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/polyline.py

lyon / lyon_geom (Apache-2.0 / MIT)
8. https://docs.rs/lyon_geom/latest/src/lyon_geom/arc.rs.html

W3C SVG 1.1 (Recommendation)
9. https://www.w3.org/TR/SVG11/implnote.html
10. https://www.w3.org/TR/SVG11/paths.html

CGAL (GPL / commercial) - documentation only
11. https://doc.cgal.org/latest/Circular_kernel_2/index.html
12. https://doc.cgal.org/latest/Circular_kernel_2/classCircularKernel_1_1Intersect__2.html
13. https://doc.cgal.org/latest/Kernel_23/group__intersection__circular__grp.html
14. https://doc.cgal.org/latest/Polyline_simplification_2/index.html

Open CASCADE Technology (LGPL) - documentation only
15. https://occt3d.com/dev/doc/refman/html/class_geom2d_a_p_i___inter_curve_curve.html
16. https://occt3d.com/dev/doc/refman/html/_g_c_pnts___quasi_uniform_deflection_8hxx.html

QCAD (GPL) - published API reference only
17. http://qcad.org/api/classes/RArc/

Cairo (LGPL) - official manual only
18. https://www.cairographics.org/manual/cairo-Paths.html
19. https://www.cairographics.org/manual/cairo-cairo-t.html

Boost.Geometry (BSL-1.0) - official documentation only
20. https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/strategies/strategy_buffer_join_round.html
21. https://www.boost.org/doc/libs/latest/libs/geometry/doc/html/geometry/reference/strategies/strategy_buffer_point_circle.html

SolveSpace (GPL) - official documentation only
22. https://solvespace.readthedocs.io/en/latest/entities/arc.html

KiCad (GPL) - published API reference only
23. https://docs.kicad.org/doxygen/classSHAPE__ARC.html

geo (MIT) - official docs.rs API page only
24. https://docs.rs/geo/latest/geo/algorithm/simplify/index.html

Anti-Grain Geometry - public documentation article only, no source code read
25. https://agg.sourceforge.net/antigrain.com/research/adaptive_bezier/index.html