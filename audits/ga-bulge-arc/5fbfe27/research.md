# ga-bulge-arc - External Research Report

## Bulge and Arc Handling in 2D CAD Systems and Geometric Kernels

- Unit: ga-bulge-arc
- Function family / concept names researched: nscad::kernel::bulge_kind, nscad::kernel::is_arc_bulge,
  nscad::kernel::bulge_arc, nscad::kernel::bulge_to_arc, nscad::kernel::bulge_midpoint,
  nscad::kernel::bulge_segment_length, nscad::kernel::bulge_segment_area,
  nscad::kernel::bulge_ring_signed_area
- Report path: audits/ga-bulge-arc/5fbfe27/research.md
- Access date for every URL quoted in this report: 2026-12-26
- Research mode: blind external research. No file of nscad/, no file of lessons.md and no file under
  audits/ was read for this report. Nothing outside audits/ga-bulge-arc/5fbfe27/ was written.
- Scope: 2D geometric CAD kernels, 2D CAD file formats and 2D path/vector geometry APIs.
  Only two non-CAD sources are used (SVG 2 and the DXF format reference); both are used only for
  parameters that belong to 2D geometry and not to any vertical-domain application.

---

## 1. Method and licensing compliance

Every statement below is a documented behaviour of another system. Each entry carries the source URL,
a verbatim quote from that page and the access date (2026-12-26). No behaviour of the audited unit is
described, evaluated or judged here.

Licensing rules applied while collecting the material:

- Permissive-licensed source code was read where it is the clearest statement of a contract:
  ezdxf (MIT), Clipper2 (Boost Software License 1.0), Boost.Geometry (Boost Software License 1.0).
- Copyleft software was read through official user or API documentation only, and no copyleft source
  code was downloaded, cloned or read: GEOS (LGPL-2.1 per its own repository metadata, see S7),
  CGAL (GPL or commercial licence), Open CASCADE (LGPL), Qt (LGPL). Shapely and Paper.js were read
  through their published API documentation.
- The Autodesk DXF reference is a published format specification document.

---

## 2. Systems and sources consulted

| # | System / source | Licence | Kind of material read | Role in this report |
|---|---|---|---|---|
| S1 | Autodesk DXF Reference (R12) | Published specification PDF | Format spec | Normative bulge definition |
| S2 | ezdxf 1.4.x ezdxf.math.bulge | MIT | Source (permissive) | Bulge to arc conversion, bulge edge cases |
| S3 | ezdxf docs, LWPolyline "Bulge value" | MIT | Documentation | Bulge sign convention and meaning |
| S4 | ezdxf docs, ezdxf.math core | MIT | Documentation | Bulge/arc utility function list |
| S5 | ezdxf ezdxf.math.arc | MIT | Source (permissive) | Arc object model, angle span, tolerances |
| S6 | GEOS geos::geom::CircularArc | LGPL-2.1 | API documentation only | Arc length, arc area, arc midpoint, degenerate arc |
| S7 | GEOS repository metadata | LGPL-2.1 | Repository metadata | Licence statement used in this report |
| S8 | Clipper2 clipper.core.h | BSL-1.0 | Source (permissive) | Ring signed area, orientation sign, range errors |
| S9 | SVG 2, Chapter 9 "Paths" | W3C specification | Specification | Arc parameter correction, zero length, error handling |
| S10 | Qt QPainterPath | LGPL | API documentation only | Arc angle convention, path length, point at percentage |
| S11 | Open CASCADE GCPnts_AbscissaPoint | LGPL | API documentation only | Arc length, point at given length, failure contract |
| S12 | Open CASCADE Precision | LGPL | API documentation only | Tolerance and infinite-value thresholds |
| S13 | CGAL 2D Circular Geometry Kernel Circular_arc_2 | GPL / commercial | API documentation only | Arc construction contract and preconditions |
| S14 | Boost.Geometry area algorithm | BSL-1.0 | Official documentation source | Area behaviour by geometry dimension and orientation |
| S15 | Shapely user manual | BSD-3-Clause | Documentation | Signed area and ring orientation convention |
| S16 | Paper.js Curve / Path reference | MIT | Documentation | Curve length, curve area, arc construction, point at location |

---

## 3. Findings by concept

### 3.1 bulge_kind / is_arc_bulge - how other systems classify an arc-versus-straight segment

**Autodesk DXF Reference (S1)** classifies a bulge of zero as a straight segment and a bulge of one as
a half circle, and encodes the direction of travel in the sign:

> "The bulge is the tangent of 1/4 the included angle for an arc segment, made negative if the arc
> goes clockwise from the start point to the endpoint; a bulge of 0 indicates a straight segment, and
> a bulge of 1 is a semi-circle."

**ezdxf (S2)** refuses to convert a zero bulge instead of returning a straight segment, and defines a
numerical tolerance above which a bulge is still treated as an arc:

> `if bulge == 0.0:` / `raise ValueError("bulge value must not be 0")`

> "Treat bulge values below the required accuracy (e.g. ``abs(bulge) < 1e-6``) as straight segments,
> the radius of such arcs is very large."

ezdxf also documents a tolerance constant used to detect collinear points, and states where the
bulge representation stops being distinguishable from a straight segment (S2):

> `_TOLERANCE = 1e-12`

> "# Tolerance to detect collinear points and floating point inaccuracies at the # semicircle
> boundary, bulge values beyond 1e12 describe arcs which are # indistinguishable from straight segments"

**ezdxf (S2)** returns a zero bulge when three points are collinear:

> "Returns bulge value, ``0`` if the three points are collinear or if two of them are equal"

**GEOS (S6)** classifies a three-point circular arc as linear when the three points are collinear, and
separately as a complete circle:

> "Returns whether this arc forms a straight line (p0, p1, and p2 are collinear)."

> "Returns whether this arc forms a complete circle."

**SVG 2 (S9)** degrades an arc to a straight segment when a radius is zero:

> "If either rx or ry is 0, then this arc is treated as a straight line segment (a "lineto") joining
> the endpoints."

**Qt (S10)** states that the arc start point is connected to the current position if they are not
already connected, which is the path-level counterpart of an implicit straight segment:

> "Note that this function connects the starting point of the arc to the current position if they
> are not already connected. After the arc has been added, the current position is the last point in
> arc. To draw a line back to the first point, use the closeSubpath() function."

### 3.2 bulge_arc / bulge_to_arc - conversion of a bulge into arc parameters

**ezdxf (S2)** derives the arc centre from the chord direction, the bulge and the signed radius:

> `a = _angle(start_point, end_point) + (math.pi / 2.0 - math.atan(bulge) * 2.0)`

> `return start_point + Vec2.from_angle(a, _signed_bulge_radius(start_point, end_point, bulge))`

> `Vec2(start_point).distance(Vec2(end_point)) * (1.0 + (bulge * bulge)) / 4.0 / bulge`

ezdxf returns the centre, the start angle, the end angle and the radius, and swaps the angles for a
negative bulge so that the returned arc is always counter-clockwise:

> "The return values always describe a counter-clockwise oriented arc, so for clockwise arcs (negative
> bulge values) the start and end angles are swapped and the arc starts at the `end_point` and ends
> at the `start_point`."

ezdxf reports a zero-length chord as a degenerate arc of radius zero:

> "A zero-length chord (equal `start_point` and `end_point`) returns a degenerate arc with radius ``0``."

**ezdxf (S2)** normalizes the sweep of the reverse conversion and reports that a full circle has no
bulge representation:

> "The arc is always interpreted as counter-clockwise from `start_angle` to `end_angle`"

> "A full circle is not representable by a bulge value and returns the bulge value ``0``."

ezdxf also documents the chord-to-bulge conversion and its two failure branches (radius zero, and a
chord that is too long for the radius):

> "Returns 0 if the radius is zero or the radius is too small for the given chord length to create
> an arc."

> `if radius == 0.0:` / `return 0.0`

> `if x > 1.0:` / `# the chord is too long for the given radius` / `# tolerate floating point
> inaccuracies at the semicircle boundary:` / `return 1.0 if math.isclose(x, 1.0, rel_tol=_TOLERANCE)
> else 0.0`

**ezdxf docs (S3)** state the geometric meaning of the bulge value and its sign convention:

> "The bulge value defines the ratio of the arc sagitta (versine) to half line segment length, a
> bulge value of 1 defines a semicircle. The sign of the bulge value defines the side of the bulge:"

> "positive value (> 0): bulge is right of line (counter clockwise)"

> "negative value ( < 0): bulge is left of line (clockwise)"

> "0 = no bulge"

**Autodesk DXF Reference (S1)** gives the same quantity in two equivalent forms, as a tangent of a
quarter angle and as a sagitta ratio:

> "If the distance between the vertices has length d, and the perpendicular distance from the
> midpoint of that segment to the arc is h, then the magnitude of the Bulge is (2 * h / d). The sign
> is negative if the arc from the first vertex to the second is clockwise. A semi-circle thus has a
> bulge of 1 (or -1)."

**GEOS (S6)** exposes arc construction with an explicit centre, radius and orientation:

> "CircularArc (const CoordinateSequence &, std::size_t pos, const CoordinateXY &center, double
> radius, int orientation)"

**CGAL 2D Circular Geometry Kernel (S13)** builds a circular arc from a circle and two points, and
states the precondition that both points lie on the circle:

> "Constructs the circular arc supported by `c`, whose source is `p` and whose target is `q` when
> traversing the circle in counterclockwise direction. Precondition `p` and `q` lie on `c`."

> "Constructs an arc that is supported by the circle of type `Circle_2` passing through the points
> `p`, `q` and `r`."

**ezdxf (S5)** models an arc as centre, radius, start angle and end angle with an explicit
orientation flag, and exposes the counter-clockwise angle span:

> "is_counter_clockwise: swaps start- and end angle if ``False``"

> "Returns the counter-clockwise angle span in degrees. The angle span is in the range [0, 360]. A
> full circle returns 360."

**Qt (S10)** defines the arc by a bounding rectangle, a start angle and a sweep length, with degrees
as the unit and negative values meaning clockwise:

> "Creates an arc that occupies the given _rectangle_, beginning at the specified _startAngle_ and
> extending _sweepLength_ degrees counter-clockwise. Angles are specified in degrees. Clockwise arcs
> can be specified using negative angles. If _rectangle_ is not square, the angles are eccentric angles
> and do not measure the direction from the center of the rectangle, as described in Arcs and Ellipses."

> "The angle arguments of arcTo(), arcMoveTo(), QPainter::drawArc(), QPainter::drawPie(), and
> QPainter::drawChord() are _eccentric_ angles. An eccentric angle parameterizes the ellipse that
> fits into the bounding rectangle; it does not measure the direction from the center of that
> rectangle to the resulting point. In general the two coincide only when the bounding rectangle is
> square."

### 3.3 bulge_midpoint - midpoint of an arc segment

**GEOS (S6)** documents the midpoint of an arc and distinguishes it from the control point:

> "Calculate the midpoint of the arc. This is not necessarily the same as the control point."

**Open CASCADE (S11)** computes a point on a curve at a given distance measured along the curve, and
uses the same algorithm class to obtain the curve length:

> "Provides an algorithm to compute a point on a curve situated at a given distance from another
> point on the curve, the distance being measured along the curve (curvilinear abscissa on the
> curve). This algorithm is also used to compute the length of a curve."

**Paper.js (S16)** exposes the point at a given location on a curve:

> "getPointAt(location) ... Calculates the point on the curve at the given location."

**Qt (S10)** exposes a point addressed by a fraction of the path, and documents that the fraction is
not a linear measure of length when curves are present:

> "Returns the point at at the percentage _t_ of the current path. The argument _t_ has to be between 0
> and 1. Note that similarly to other percent methods, the percentage measurement is not linear with
> regards to the length, if curves are present in the path. When curves are present the percentage
> argument is mapped to the t parameter of the Bezier equations."

**GEOS (S6)** also publishes the radius and the sagitta of the same arc object, which are the two
quantities from which the arc midpoint position is derived in that model:

> "Return the radius of the circle associated with this arc."

> "Return the distance from the centerpoint of the arc to the line segment formed by the end points of
> the arc."

### 3.4 bulge_segment_length - length of an arc segment

**GEOS (S6)**:

> "Return the length of the arc."

**Open CASCADE (S11)** offers a static length computation for a 2D curve, with and without a
tolerance:

> "Length (const Adaptor2d_Curve2d &theC) ... Computes the length of the 2D Curve."

> "Length (const Adaptor2d_Curve2d &theC, const double theTol) ... Computes the length of the 2D Curve
> with the given tolerance."

**Paper.js (S16)** reports the length of a curve as an approximated quantity:

> "length ... The approximated length of the curve."

**Qt (S10)** reports the length of a path:

> "QPainterPath::length() const ... Returns the length of the current path."

**SVG 2 (S9)** defines which path commands contribute to path length and excludes the move
operation:

> "A "moveto" operation within a ' path ' element is defined to have zero length. Only the various
> "lineto", "curveto" and "arcto" commands contribute to path length calculations."

SVG 2 also documents that the exact arc-length formulas exist but are costly, and offers an author
supplied total length for scaling:

> "Exact mathematics exist for computing distance along a path, but the formulas are highly complex
> and require substantial computation. It is recommended that authoring products and user agents employ
> algorithms that produce as precise results as possible; however, to accommodate implementation
> differences and to help distance calculations produce results that approximate author intent, the
> ' pathLength ' attribute can be used to provide the author's computation of the total length of the
> path so that the user agent can scale distance-along-a-path computations by the ratio of
> ' pathLength ' to the user agent's own computed value for total path length."

**ezdxf (S4)** publishes the arc utility functions that surround length computation, namely the
angular span, the chord length and the number of segments needed for an approximation:

> "`arc_angle_span_deg`"

> "`arc_chord_length` Returns the chord length for an arc defined by radius and the sagitta."

> "`arc_segment_count` Returns the count of required segments for the approximation of an arc for a
> given maximum sagitta."

### 3.5 bulge_segment_area - area enclosed by an arc and its chord

**GEOS (S6)** states the exact region whose area the arc object reports:

> "Return the area enclosed by the arc p0-p1-p2 and the line segment p2-p0."

**Paper.js (S16)** reports the area covered by a curve:

> "area ... The area that the curve's geometry is covering."

**Boost.Geometry (S14)** documents the area result per geometry dimension and per orientation of the
input:

> "[[__0dim__][[qbk_ret 0]]] [[__1dim__][[qbk_ret 0]]] [[__2dim__][[qbk_ret the area]]]
> [[__cart__][[qbk_ret the area] __cs_units__]] [[__sph__][[qbk_ret the area] __sph1__]]
> [[__rev__][[qbk_ret the negative area]]]"

i.e. zero-dimensional and one-dimensional inputs return 0, a two-dimensional input returns the area,
and a reversed input returns the negative area.

**GEOS (S6)** also publishes the inner angle of the sector of the same arc, which is the second
factor of the circular segment area:

> "Return the inner angle of the sector associated with this arc."

### 3.6 bulge_ring_signed_area - signed area of a closed ring

**Clipper2 (S8)** computes the area of a closed path with a shoelace accumulation, returns zero for
paths with fewer than three points, and exposes the sign convention through a separate predicate:

> `inline double Area(const Path& path) { size_t cnt = path.size(); if (cnt < 3) return 0.0;`

> `a += static_cast(it2->y + it1->y) * (it2->x - it1->x);`

> `return (a * 0.5);`

> "// A curve has positive orientation [and area] if a region 'R' // is on the left when traveling
> around the outside of 'R'. //https://mathworld.wolfram.com/CurveOrientation.html //nb: This
> statement is premised on using Cartesian coordinates"

> `return Area(poly) >= 0;`

**Shapely (S15)** ties the signed area of a ring to its orientation, and defines the sign convention
for the exterior ring and for holes:

> "Returns a new Polygon instance with the coordinates of the given polygon in proper orientation. The
> signed area of the result will have the given sign. A sign of 1.0 means that the coordinates of the
> product's exterior ring will be oriented counter-clockwise and the interior rings (holes) will be
> oriented clockwise."

> "object.is_ccw ... Returns `True` if coordinates are in counter-clockwise order (bounding a region
> with positive signed area). This method applies to LinearRing objects only."

**Shapely (S15)** reports the unsigned area and length attributes of an object:

> "object.area ... Returns the area (`float`) of the object."

> "object.length ... Returns the length (`float`) of the object."

**Boost.Geometry (S14)** returns the negative area for a reversed input, as quoted in section 3.5.

**GEOS (S6)** exposes the linearization of an arc into a coordinate sequence, which is the operation
that a polygon model uses before a shoelace accumulation over a mixed line and arc ring:

> "void addLinearizedPoints ( CoordinateSequence &seq, const algorithm::CurveToLineParams &params) const"

**Clipper2 (S8)** applies the range check of a scaling operation against the coordinate limits and
reports the failure with its own error code:

> `if ((r.left * scale_x) < min_coord || (r.right * scale_x) > max_coord || (r.top * scale_y) <
> min_coord || (r.bottom * scale_y) > max_coord)`

> `error_code |= range_error_i; DoError(range_error_i); return result; // empty path`

---

## 4. Edge-case behaviour, system by system

### 4.1 Zero bulge, near-zero bulge, and the straight-segment fallback

| System | Documented behaviour | Source |
|---|---|---|
| Autodesk DXF | "a bulge of 0 indicates a straight segment" | S1 |
| ezdxf | `raise ValueError("bulge value must not be 0")` for a zero bulge | S2 |
| ezdxf | "Treat bulge values below the required accuracy (e.g. ``abs(bulge) < 1e-6``) as straight segments, the radius of such arcs is very large." | S2 |
| ezdxf | "# bulge values beyond 1e12 describe arcs which are # indistinguishable from straight segments" | S2 |
| SVG 2 | "If either rx or ry is 0, then this arc is treated as a straight line segment (a "lineto") joining the endpoints." | S9 |
| GEOS | "Returns whether this arc forms a straight line (p0, p1, and p2 are collinear)." | S6 |
| Clipper2 | `if (cnt < 3) return 0.0;` for the area of a path with fewer than three points | S8 |

### 4.2 Zero-length chord and zero-length path segment

| System | Documented behaviour | Source |
|---|---|---|
| ezdxf | "A zero-length chord (equal `start_point` and `end_point`) returns a degenerate arc with radius ``0``." | S2 |
| ezdxf | "Returns bulge value, ``0`` if the three points are collinear or if two of them are equal" | S2 |
| SVG 2 | "If the endpoint ( x , y ) of the segment is identical to the current point (e.g., the endpoint of the previous segment), then this is equivalent to omitting the elliptical arc segment entirely." | S9 |
| SVG 2 | "Path segments with zero length are not invalid, and will affect rendering in the following cases: If markers are specified, then a marker is drawn on every applicable vertex, even if the given vertex is the end point of a zero-length path segment and even if "moveto" commands follow each other." | S9 |
| SVG 2 | "A "moveto" operation within a ' path ' element is defined to have zero length." | S9 |
| Clipper2 | `if (cnt < 3) return 0.0;` | S8 |

### 4.3 Collinear, tangent and non-solvable inputs

| System | Documented behaviour | Source |
|---|---|---|
| ezdxf | "Returns bulge value, ``0`` if the three points are collinear or if two of them are equal" | S2 |
| ezdxf | `if abs(math.cos(a)) < _TOLERANCE:` / `# the three points are collinear` / `return 0.0` | S2 |
| GEOS | "Returns whether this arc forms a straight line (p0, p1, and p2 are collinear)." | S6 |
| SVG 2 | "If rx , ry and x-axis-rotation are such that there is no solution (basically, the ellipse is not big enough to reach from the current point to the new endpoint) then the ellipse is scaled up uniformly until there is exactly one solution (until the ellipse is just big enough)." | S9 |
| SVG 2 | "If either rx or ry have negative signs, these are dropped; the absolute value is used instead." | S9 |
| SVG 2 | "The inevitable approximations arising from computer arithmetic cannot cause a valid set of values written by one SVG implementation to be treated as invalid when read by another SVG implementation. This would otherwise be a problem for common boundary cases such as a semicircular arc." | S9 |
| Clipper2 | "// GetLineIntersectPt - a 'true' result is non-parallel." | S8 |
| Clipper2 | `if (c == 0 && d == 0) return 0;` in the squared perpendicular distance to a line, for a degenerate line | S8 |
| CGAL | "Precondition `p` and `q` lie on `c`." | S13 |

### 4.4 Full circle and semicircle boundaries

| System | Documented behaviour | Source |
|---|---|---|
| Autodesk DXF | "a bulge of 1 is a semi-circle" | S1 |
| Autodesk DXF | "A semi-circle thus has a bulge of 1 (or -1)." | S1 |
| ezdxf | "A full circle is not representable by a bulge value and returns the bulge value ``0``." | S2 |
| ezdxf | "a full circle is not representable by a bulge value and returns ``0``." | S2 |
| ezdxf | "The angle span is in the range [0, 360]. A full circle returns 360." | S5 |
| ezdxf | "This value is # close to the 1e-13 degree internal tolerance of arc_angle_span_deg() and # avoids classifying near-full arcs as full circles:" / `ANGLE_TOL_DEG = 1e-12` | S5 |
| ezdxf | "# tolerate floating point inaccuracies at the semicircle boundary:" | S2 |
| GEOS | "Returns whether this arc forms a complete circle." | S6 |
| CGAL | "Constructs an arc from a full circle." | S13 |

### 4.5 Orientation and sign conventions

| System | Documented behaviour | Source |
|---|---|---|
| Autodesk DXF | "made negative if the arc goes clockwise from the start point to the endpoint" | S1 |
| Autodesk DXF | "The sign is negative if the arc from the first vertex to the second is clockwise." | S1 |
| ezdxf | "positive value (> 0): bulge is right of line (counter clockwise)" / "negative value ( < 0): bulge is left of line (clockwise)" | S3 |
| ezdxf | "The return values always describe a counter-clockwise oriented arc, so for clockwise arcs (negative bulge values) the start and end angles are swapped and the arc starts at the `end_point` and ends at the `start_point`." | S2 |
| CGAL | "whose source is `p` and whose target is `q` when traversing the circle in counterclockwise direction" | S13 |
| Clipper2 | "// A curve has positive orientation [and area] if a region 'R' // is on the left when traveling around the outside of 'R'." | S8 |
| Shapely | "A sign of 1.0 means that the coordinates of the product's exterior ring will be oriented counter-clockwise and the interior rings (holes) will be oriented clockwise." | S15 |
| Qt | "Clockwise arcs can be specified using negative angles." | S10 |
| SVG 2 | "large-arc-flag and sweep-flag contribute to the automatic calculations and help determine how the arc is drawn." | S9 |

### 4.6 Range overflow and infinite values

| System | Documented behaviour | Source |
|---|---|---|
| Clipper2 | `static const char* range_error =` / `"Values exceed permitted range";` | S8 |
| Clipper2 | `static const char* precision_error =` / `"Precision exceeds the permitted range";` | S8 |
| Clipper2 | `static const char* scale_error =` / `"Invalid scale (either 0 or too large)";` | S8 |
| Clipper2 | "const int precision_error_i   = 1;  // non-fatal" / "const int range_error_i       = 64;" | S8 |
| Clipper2 | `static const int64_t MAX_COORD = INT64_MAX >> 2;` | S8 |
| Clipper2 | `const double MAX_DBL = (std::numeric_limits<double>::max)();` | S8 |
| Clipper2 | `if ((r.left * scale_x) < min_coord || ... )` then "error_code |= range_error_i; DoError(range_error_i); return result; // empty path" | S8 |
| Open CASCADE | "IsInfinite (const double R) ... Returns True if R may be considered as an infinite number. Currently std::abs(R) > 1e100." | S12 |
| Open CASCADE | "IsPositiveInfinite (const double R) ... Returns True if R may be considered as a positive infinite number. Currently R > 1e100." | S12 |
| Open CASCADE | "IsNegativeInfinite (const double R) ... Returns True if R may be considered as a negative infinite number." | S12 |
| Open CASCADE | "Angular () ... Returns the recommended precision value when checking the equality of two angles (given in radians)." | S12 |
| Open CASCADE | "PConfusion (const double T) Returns a precision value in parametric space, which may be used :" | S12 |

### 4.7 Error and failure signalling styles

| System | Documented behaviour | Source |
|---|---|---|
| ezdxf | "Raises: ValueError: `bulge` is ``0``" | S2 |
| Open CASCADE | "IsDone () const ... True if the computation was successful, False otherwise. IsDone is a protection against: * non-convergence of the algorithm * querying the results before computation." | S11 |
| Open CASCADE | "Exceptions StdFail_NotDone if the computation was not successful, or was not done." | S11 |
| Clipper2 | "static void DoError([[maybe_unused]] int error_code)" with the switch on "precision_error_i", "scale_error_i", "non_pair_error_i", "undefined_error_i", "range_error_i" | S8 |
| Clipper2 | "const int undefined_error_i   = 32; // fatal" | S8 |
| SVG 2 | "The general rule for error handling in path data is that the SVG user agent shall render a ' path ' element up to (but not including) the path command containing the first error in the path data specification." | S9 |
| SVG 2 | "If a path data command contains an incorrect set of parameters, then the given path data command is rendered up to and including the last correctly defined path segment , even if that path segment is a sub-component of a compound path data command, such as a "lineto" with several pairs of coordinates." | S9 |
| Shapely | "Returns `True` if a feature is "valid" in the sense of [1]. A valid Polygon may not possess any overlapping exterior or interior rings. ... Operations on invalid features may fail." | S15 |

### 4.8 Arbitrary numeric input

| System | Documented behaviour | Source |
|---|---|---|
| SVG 2 | "Arbitrary numerical values are permitted for all elliptical arc parameters (other than the boolean flags), but user agents must make the following adjustments for invalid values when rendering curves or calculating their geometry:" | S9 |
| ezdxf | `_TOLERANCE = 1e-12` with "# Tolerance to detect collinear points and floating point inaccuracies at the # semicircle boundary" | S2 |

---

## 5. Items with fewer than three, or with no verified precedent

The following points of the researched family have no documented counterpart, or fewer than three
independent systems, in the sources listed in section 2. They are listed as gaps in the external
record, with the systems that were searched.

1. An explicit NaN or Inf input contract for bulge to arc conversion. No verified statement of the
   behaviour of a NaN or Inf bulge, chord coordinate or radius was found in the systems listed in
   section 2. The nearest documented statements are the generic SVG 2 sentence "Arbitrary numerical
   values are permitted for all elliptical arc parameters (other than the boolean flags)" (S9), the
   Shapely statement "Operations on invalid features may fail." (S15) and the Open CASCADE infinite
   value threshold "Currently std::abs(R) > 1e100." (S12). Systems searched: ezdxf (S2, S4, S5),
   GEOS (S6), Clipper2 (S8), SVG 2 (S9), Qt (S10), Open CASCADE (S11, S12), CGAL (S13),
   Boost.Geometry (S14), Shapely (S15), Paper.js (S16), DXF reference (S1).
2. A documented numeric threshold that separates an arc bulge from a straight segment. Only ezdxf
   states one ("Treat bulge values below the required accuracy (e.g. ``abs(bulge) < 1e-6``) as
   straight segments", S2). The DXF reference states only the exact zero case (S1). One source only.
3. A signed area convention for an arc segment on its own. GEOS documents the region of the arc area
   ("Return the area enclosed by the arc p0-p1-p2 and the line segment p2-p0.", S6) and Paper.js
   documents "area ... The area that the curve's geometry is covering." (S16), but no source in
   section 2 states a sign convention for a single arc segment. Two sources, neither with a sign
   rule.
4. An exact analytic area for a closed ring that mixes straight segments and arcs. The signed area
   precedents found are polygon based: Clipper2 (S8) uses a shoelace accumulation over path points,
   Boost.Geometry (S14) and Shapely (S15) describe the sign of a polygon or ring area, and GEOS
   exposes arc linearization through "addLinearizedPoints ( CoordinateSequence &seq, const
   algorithm::CurveToLineParams &params) const" (S6). No source in section 2 states an exact
   analytic formula for a mixed line and arc ring.
5. A documented special case for an arc that is tangent to its chord at an endpoint. No source in
   section 2 documents a tangent-arc branch. The related collinear and no-solution branches are
   documented in ezdxf (S2), GEOS (S6) and SVG 2 (S9).
6. A bulge specific midpoint routine. The midpoints found are arc or curve generic: GEOS
   "Calculate the midpoint of the arc." (S6), Open CASCADE "Provides an algorithm to compute a point
   on a curve situated at a given distance from another point on the curve" (S11), Paper.js
   "getPointAt(location) ... Calculates the point on the curve at the given location." (S16). No
   source in section 2 exposes a midpoint API that takes a bulge value.
7. An explicit enumeration of segment kinds. The classification precedents are binary or local:
   DXF (S1) separates a zero bulge from a non-zero bulge, GEOS (S6) separates linear, circular and
   complete circle, SVG 2 (S9) degrades a zero radius arc to a line segment. No source in section 2
   publishes a named enumeration of arc, straight, circle and other kinds.

---

## 6. Source list

All URLs were accessed on 2026-12-26.

- S1. Autodesk, "DXF Reference" (R12), PDF:
  https://damassets.autodesk.net/content/dam/autodesk/www/developer-network/platform-technologies/autocad-dxf-archive/acad_r12_dxf.pdf
- S2. ezdxf, "src/ezdxf/math/bulge.py" (MIT):
  https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/bulge.py
- S3. ezdxf documentation, "LWPolyline - Bulge value":
  https://ezdxf.readthedocs.io/en/stable/dxfentities/lwpolyline.html
- S4. ezdxf documentation, "Core" (ezdxf.math utility, bulge and arc functions):
  https://ezdxf.readthedocs.io/en/stable/math/core.html
- S5. ezdxf, "src/ezdxf/math/arc.py" (MIT):
  https://raw.githubusercontent.com/mozman/ezdxf/master/src/ezdxf/math/arc.py
- S6. GEOS API documentation, "geos::geom::CircularArc Class Reference":
  https://libgeos.org/doxygen/classgeos_1_1geom_1_1CircularArc.html
- S7. GEOS repository licence metadata (spdx_id LGPL-2.1):
  https://api.github.com/repos/libgeos/geos
- S8. Clipper2, "CPP/Clipper2Lib/include/clipper2/clipper.core.h" (BSL-1.0):
  https://raw.githubusercontent.com/AngusJohnson/Clipper2/main/CPP/Clipper2Lib/include/clipper2/clipper.core.h
- S9. W3C, "Scalable Vector Graphics (SVG) 2", Chapter 9 "Paths":
  https://www.w3.org/TR/SVG/paths.html
- S10. Qt documentation, "QPainterPath Class":
  https://doc.qt.io/qt-6/QPainterPath.html
- S11. Open CASCADE Technology Reference Manual, "GCPnts_AbscissaPoint Class Reference":
  https://occt3d.com/dev/doc/refman/html/class_g_c_pnts___abscissa_point.html
- S12. Open CASCADE Technology Reference Manual, "Precision Class Reference":
  https://occt3d.com/dev/doc/refman/html/class_precision.html
- S13. CGAL, "2D Circular Geometry Kernel: CGAL::Circular_arc_2 Class Template Reference":
  https://doc.cgal.org/latest/Circular_kernel_2/classCGAL_1_1Circular__arc__2.html
- S14. Boost.Geometry documentation source, "doc/reference/algorithms/area.qbk" (BSL-1.0):
  https://raw.githubusercontent.com/boostorg/geometry/develop/doc/reference/algorithms/area.qbk
- S15. Shapely, "The Shapely User Manual":
  https://shapely.readthedocs.io/en/stable/manual.html
- S16. Paper.js, "Curve" and "Path" reference:
  https://paperjs.org/reference/curve/ and https://paperjs.org/reference/path/
