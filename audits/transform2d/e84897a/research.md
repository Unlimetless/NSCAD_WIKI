# Blind web research: transform2d

Unit: transform2d (Transform2D and related 2D affine APIs named in the audit brief).

Method: Official documentation only for copyleft CAD products (no GPL/LGPL/AGPL source reads). Permissive-licensed kernel API docs where listed. No reads of NSCAD_WIKI `nscad/`, `audits/`, or `lessons.md`.

Access date for all URLs below: 2026-12-13.

---

## 1. Homogeneous 3x3 layout and identity

### Skia (SkMatrix)

- URL: https://api.skia.org/classSkMatrix.html
- Quote: "SkMatrix holds a 3x3 matrix for transforming coordinates."
- Quote: "SkMatrix constexpr default constructs to identity."

### Cairo (cairo_matrix_t)

- URL: https://cairographics.org/manual/cairo-cairo-matrix-t.html
- Quote: "A cairo_matrix_t holds an affine transformation, such as a scale, rotation, shear, or a combination of those. The transformation of a point (x, y) is given by: x_new = xx * x + xy * y + x0; y_new = yx * x + yy * y + y0;"

### Direct2D (Matrix3x2F / D2D1_MATRIX_3X2_F)

- URL: https://learn.microsoft.com/en-us/windows/win32/direct2d/direct2d-transforms-overview
- Quote: "For affine transformations, the values in the third column are always 0.0, 0.0, and 1.0."
- Quote: "Because Direct2D supports only affine (linear) transformations, its transformation matrix is defined as a 3-by-2 matrix, omitting the third column from the previous transformation matrix."

### JTS (AffineTransformation)

- URL: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/util/AffineTransformation.html
- Quote: "An affine transformation can be represented by a 3x3 matrix in the following form: T = | m00 m01 m02 | | m10 m11 m12 | | 0 0 1 |"

### Imath (Matrix33)

- URL: https://imath.readthedocs.io/en/stable/classes/Matrix33.html
- Quote: "Default constructor: initialize to identity 1 0 0 0 1 0 0 0 1."

### Open CASCADE (gp_Trsf2d)

- URL: https://occt3d.com/dev/doc/refman/html/classgp___trsf2d.html
- Quote: "The transformations can be represented as follow : | a11 a12 a13 | | x | | x'| | a21 a22 a23 | | y | | y'| | 0 0 1 | | 1 | | 1 |"
- Quote: "gp_Trsf2d () ... Returns identity transformation."

---

## 2. Elementary transforms: translation, rotation, scaling (uniform and non-uniform), shear

### Skia

- URL: https://api.skia.org/classSkMatrix.html
- Quote (affine layout): "Sets affine to: | scale-x skew-x translate-x | | skew-y scale-y translate-y |"
- Quote (skew): "With mapPoints(), skews SkPoint along the x-axis. Skewing both axes can rotate SkPoint."

### Cairo

- URL: https://cairographics.org/manual/cairo-cairo-matrix-t.html
- Quote: "Initializes matrix to a transformation that translates by tx and ty in the X and Y dimensions, respectively."
- Quote: "Initializes matrix to a transformation that scales by sx and sy in the X and Y dimensions, respectively."
- Quote: "Initialized matrix to a transformation that rotates by radians."

### Direct2D

- URL: https://learn.microsoft.com/en-us/windows/win32/direct2d/direct2d-transforms-overview
- Quote: "The Matrix3x2F class provides the static methods" including "matrix3x2f::rotate", "matrix3x2f::scale", "matrix3x2f::skew", and "matrix3x2f::translation".

### Imath (Matrix33)

- URL: https://imath.readthedocs.io/en/stable/classes/Matrix33.html
- Quote: "Set matrix to scale by given vector."
- Quote: "Translate the matrix by t."
- Quote: "Set matrix to shear x for each y coord. by given factor h.x and to shear y for each x coord. by given factor h.y"

### JTS

- URL: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/util/AffineTransformation.html
- Quote: "An affine transformation is a mapping of the 2D plane into itself via a series of transformations of the following basic types: reflection (through a line); rotation (around the origin); scaling (relative to the origin); shearing (in both the X and Y directions); translation"

### Open CASCADE (gp_Trsf2d)

- URL: https://occt3d.com/dev/doc/refman/html/classgp___trsf2d.html
- Quote: "The following transformations are implemented : Translation, Rotation, Scale"

---

## 3. Mirror / reflection (mirror, mirror_x, mirror_y analogs)

### Open CASCADE (gp_Trsf2d)

- URL: https://occt3d.com/dev/doc/refman/html/classgp___trsf2d.html
- Quote: "SetMirror (const gp_Pnt2d &theP) ... Changes the transformation into a symmetrical transformation. theP is the center of the symmetry."
- Quote: "SetMirror (const gp_Ax2d &theA) ... Changes the transformation into a symmetrical transformation. theA is the center of the axial symmetry."
- Quote: "Returns true if the determinant of the vectorial part of this transformation is negative.."

### JTS (AffineTransformation)

- URL: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/util/AffineTransformation.html
- Quote: "Creates a transformation for a reflection about the line (0,0) - (x,y)."
- Quote: "Creates a transformation for a reflection about the line (x0,y0) - (x1,y1)."

### AutoCAD (block insert negative scale as mirror)

- URL: https://help.autodesk.com/cloudhelp/2026/ENU/AutoCAD-Core/files/GUID-BC287AD7-2EB9-4BB1-93A9-AED904C6DEAB.htm
- Quote: "Specifies the scale for the inserted block. Specifying negative values for the X, Y, and Z scale factors inserts a mirror image of a block."

- URL: https://help.autodesk.com/cloudhelp/2026/ENU/AutoCAD-Core/files/GUID-E3413A03-8EEF-44D5-B5C7-8B345A9257FE.htm
- Quote: "If you enter a negative value for the X, Y, and Z scale factors, the block is inserted as mirror image around that axis."

---

## 4. Block-insert composition (from_block_insert analog)

No surveyed geometric-kernel API uses the name `from_block_insert`. CAD block-reference insertion is documented as insertion point plus scale and rotation parameters.

### AutoCAD DXF INSERT entity

- URL: https://help.autodesk.com/cloudhelp/2026/ENU/AutoCAD-DXF/files/GUID-28FA4CFB-9D5E-4880-9F11-36C97578252F.htm
- Quote (group codes): "10 ... Insertion point (in OCS)"; "41 | X scale factor (optional; default = 1)"; "42 | Y scale factor (optional; default = 1)"; "50 | Rotation angle (optional; default = 0)"

### AutoCAD user documentation

- URL: https://help.autodesk.com/cloudhelp/2026/ENU/AutoCAD-Core/files/GUID-BC0FD3C1-3BFC-4C5D-AB9A-BF480D5084BE.htm
- Quote: "When you insert a block reference, you specify its location, scale, and rotation."

- URL: https://help.autodesk.com/cloudhelp/2026/ENU/AutoCAD-Core/files/GUID-BB831F94-6385-4490-8DE9-7C565CD1B639.htm
- Quote: "All X and Y dimensions of the block or drawing are multiplied by the X and Y scale factors. The block or drawing is rotated by the specified angle, using the insertion point as the center of rotation."

### JTS (control-vector factory; three-point frame mapping)

- URL: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/util/AffineTransformationFactory.html
- Quote: "Creates a transformation from a set of three control vectors. A control vector consists of a source point and a destination point, which is the image of the source point under the desired transformation. Three control vectors allows defining a fully general affine transformation."

### Open CASCADE (gp_Trsf2d)

- URL: https://occt3d.com/dev/doc/refman/html/classgp___trsf2d.html
- Quote: "SetTransformation (const gp_Ax2d &theFromSystem1, const gp_Ax2d &theToSystem2) ... Changes a transformation allowing passage from the coordinate system \"theFromSystem1\" to the coordinate system \"theToSystem2\"."

---

## 5. Matrix multiplication and composition (including in-place operator*=)

### Cairo

- URL: https://cairographics.org/manual/cairo-cairo-matrix-t.html
- Quote: "The effect of the resulting transformation is to first apply the transformation in a to the coordinates and then apply the transformation in b to the coordinates."

### Skia (preConcat / postConcat)

- URL: https://api.skia.org/classSkMatrix.html
- Quote (preConcat): "Sets SkMatrix to SkMatrix multiplied by SkMatrix other. This can be thought of mapping by other before applying SkMatrix."
- Quote (postConcat): "Sets SkMatrix to SkMatrix other multiplied by SkMatrix. This can be thought of mapping by other after applying SkMatrix."

### JTS

- URL: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/util/AffineTransformation.html
- Quote: "A.compose(B) = TB x TA"
- Quote: "This produces a transformation whose effect is that of A followed by B."
- Quote (compose method): "Updates this transformation to be the composition of this transformation with the given AffineTransformation."

### Direct2D

- URL: https://learn.microsoft.com/en-us/windows/win32/api/d2d1helper/nf-d2d1helper-matrix3x2f-setproduct
- Quote: "Multiplies the two matrices and stores the result in this matrix."

- URL: https://learn.microsoft.com/en-us/windows/win32/learnwin32/appendix--matrix-transforms
- Quote: "The class also defines operator*() for composing two or more transforms"

### Imath (Matrix33)

- URL: https://imath.readthedocs.io/en/stable/classes/Matrix33.html
- Quote: "inline constexpr const Matrix33 & operator*=(const Matrix33 & v) noexcept ... Matrix-matrix multiplication."

### Open CASCADE (gp_Trsf2d)

- URL: https://occt3d.com/dev/doc/refman/html/classgp___trsf2d.html
- Quote: "Multiply (const gp_Trsf2d &theT) ... Computes the transformation composed from and theT. = * theT."
- Quote: "PreMultiply (const gp_Trsf2d &theT) ... Computes the transformation composed from and theT. = theT *."
- Quote: "operator*= (const gp_Trsf2d &theT)"

---

## 6. Determinant, invertibility threshold, matrix inverse

### JTS

- URL: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/util/AffineTransformation.html
- Quote: "| m00 m01 m02 | | m10 m11 m12 | = m00 * m11 - m01 * m10 | 0 0 1 |"
- Quote: "If the determinant is zero, the transform is singular (not invertible), and operations which attempt to compute an inverse will throw a NoninvertibleTransformationException."

### Cairo

- URL: https://cairographics.org/manual/cairo-cairo-matrix-t.html
- Quote: "Not all transformation matrices have inverses; if the matrix collapses points together (it is degenerate), then it has no inverse and this function will fail."
- Quote: "If matrix has an inverse, modifies matrix to be the inverse matrix and returns CAIRO_STATUS_SUCCESS. Otherwise, returns CAIRO_STATUS_INVALID_MATRIX."

### Skia

- URL: https://api.skia.org/classSkMatrix.html
- Quote: "Sets inverse to reciprocal matrix, returning true if SkMatrix can be inverted."
- Quote: "If SkMatrix can not be inverted, inverse is unchanged."

### Direct2D

- URL: https://learn.microsoft.com/en-us/windows/win32/api/d2d1helper/nf-d2d1helper-matrix3x2f-determinant
- Quote: "Calculates the determinant of the matrix."

- URL: https://learn.microsoft.com/en-us/windows/win32/api/d2d1helper/nf-d2d1helper-matrix3x2f-invert
- Quote: "Inverts the matrix, if it is invertible."
- Quote (return value): "true if the matrix was inverted; otherwise, false."

### Imath (Matrix33)

- URL: https://imath.readthedocs.io/en/stable/classes/Matrix33.html
- Quote: "Invert in place using the determinant."
- Quote: "singExc - If true, throw an exception if the matrix cannot be inverted."

### Open CASCADE (gp_Trsf2d)

- URL: https://occt3d.com/dev/doc/refman/html/classgp___trsf2d.html
- Quote: "Inverted () ... Computes the reverse transformation. Raises an exception if the matrix of the transformation is not inversible, it means that the scale factor is lower or equal to Resolution from package gp."
- Quote (SetValues): "Raises ConstructionError if the determinant of the aij is null."

---

## 7. Point transform vs vector transform (transform vs transform_vector)

### Cairo

- URL: https://cairographics.org/manual/cairo-cairo-matrix-t.html
- Quote (point): "Transforms the point (x, y) by matrix."
- Quote (vector / distance): "Transforms the distance vector (dx, dy) by matrix. This is similar to cairo_matrix_transform_point() except that the translation components of the transformation are ignored."
- Quote: "dx_new = xx * dx + xy * dy; dy_new = yx * dx + yy * dy;"

### Skia

- URL: https://api.skia.org/classSkMatrix.html
- Quote: "Vectors are mapped by multiplying each vector by SkMatrix, treating SkMatrix translation as zero."

### Imath (Matrix33)

- URL: https://imath.readthedocs.io/en/stable/classes/Matrix33.html
- Quote (point): "Vector-matrix multiplication: a homogeneous transformation by computing Vec3 (src.x, src.y, 1) * m and dividing by the result's third element."
- Quote (direction): "Vector-matrix multiplication: multiply src by the upper left 2x2 submatrix, ignoring the rest of matrix."

### Direct2D (Microsoft appendix; row-vector convention)

- URL: https://learn.microsoft.com/en-us/windows/win32/learnwin32/appendix--matrix-transforms
- Quote: "To transform a 2D point using an affine transform, the point is represented as a 1 x 3 matrix. P = | x y 1 |"
- Quote: "x' = ax + cy + e  y' = bx + dy + f"

### JTS

- URL: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/util/AffineTransformation.html
- Quote: "Applies this transformation to the src coordinate and places the results in the dest coordinate"
- Note: JTS documents point mapping via the 3x3 matrix; no separate documented `transform_vector` API was found in the AffineTransformation class summary.

---

## 8. transform_bounds and transform_points batch

### Skia (mapRect / mapPoints)

- URL: https://api.skia.org/classSkMatrix.html
- Quote (bounds): "Returns bounds of src corners mapped by SkMatrix."
- Quote (batch points): "Maps src SkPoint array of length count to dst SkPoint array of equal or greater length."

### JTS (batch via CoordinateSequenceFilter)

- URL: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/util/AffineTransformation.html
- Quote: "filter(CoordinateSequence seq, int i) ... Transforms the i'th coordinate in the input sequence"

### Clipper2 (per-path batch via templates; not a single matrix type)

- URL: https://angusj.com/clipper2/Docs/Overview.htm
- Quote: "Given this flexibility in ranges, and because range checking will affect performance, all range checking is left to the discretion of the library user."

Note: Clipper2 documents `TranslatePath`, `ScalePath`, and type-conversion helpers rather than a unified `Transform2D` matrix object (see Section 12).

---

## 9. validate (NaN, Inf, coordinate limits)

### Skia

- URL: https://api.skia.org/classSkMatrix.html
- Quote: "Returns true if all elements of the matrix are finite."

### Cairo

- URL: https://cairographics.org/manual/cairo-cairo-matrix-t.html
- Note: The cairo_matrix_t manual page documents invert failure via `CAIRO_STATUS_INVALID_MATRIX` for degenerate matrices; explicit NaN/Inf matrix validation text was not found on that page.

### Clipper2 (coordinate range)

- URL: https://angusj.com/clipper2/Docs/Overview.htm
- Quote: "all range checking is left to the discretion of the library user."

### JTS

- URL: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/util/AffineTransformation.html
- Note: No documented NaN/Inf validation on matrix coefficients was found in the AffineTransformation API summary.

---

## 10. is_identity

### Skia

- URL: https://api.skia.org/classSkMatrix.html
- Quote (isIdentity): "| 1 0 0 | | 0 1 0 | | 0 0 1 |"

### JTS

- URL: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/util/AffineTransformation.html
- Quote: "Tests if this transformation is the identity transformation."
- Quote (returns): "true if this is the identity transformation"

### Direct2D

- URL: https://learn.microsoft.com/en-us/windows/win32/direct2d/direct2d-transforms-overview
- Quote: "To retrieve an identity matrix, use Matrix3x2F::Identity."
- Quote: "When an identity transform is applied to an object, it does not change the position, shape, or size of the object."

### Imath

- URL: https://imath.readthedocs.io/en/stable/classes/Matrix33.html
- Quote: "Set to the identity matrix." (makeIdentity)

### Cairo

- URL: https://cairographics.org/manual/cairo-cairo-matrix-t.html
- Quote: "Modifies matrix to be an identity transformation."

---

## 11. nearly_equals / numeric tolerance comparison

### Imath (Matrix33)

- URL: https://imath.readthedocs.io/en/stable/classes/Matrix33.html
- Quote: "Compare two matrices and test if they are \"approximately equal\": Returns: True if the coefficients of this and m are the same with an absolute error of no more than e, i.e., for all i, j: abs (this[i][j] - m[i][j]) <= e"
- Quote (relative variant): "abs (this[i] - v[i][j]) <= e * abs (this[i][j])"

### Skia (exact operator==, NaN behavior)

- URL: https://api.skia.org/classSkMatrix.html
- Quote (operator==): "Returns false if either SkMatrix contains NaN, even if the other SkMatrix also contains NaN."

### JTS

- URL: https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/util/AffineTransformation.html
- Quote (equals): "Tests if an object is an AffineTransformation and has the same matrix as this transformation."
- Note: No documented tolerance-based `nearly_equals` method was found on AffineTransformation.

---

## 12. Items with fewer or no verified precedents in surveyed docs

| Topic | Surveyed precedents |
|-------|---------------------|
| API name `Transform2D` | Not used as a public type name in Skia, Cairo, Direct2D, JTS, Imath, or Open CASCADE docs (each uses its own type name). |
| API name `from_block_insert` | No match in surveyed kernel docs; closest CAD precedent is DXF INSERT plus AutoCAD block-insert UI/command text (Sections 4 and 3). |
| API names `mirror_x` / `mirror_y` as dedicated methods | Open CASCADE uses `SetMirror` about a point or axis; JTS uses `reflect`; AutoCAD documents axis mirroring via negative scale factors on INSERT. No surveyed doc names methods `mirror_x` / `mirror_y`. |
| Unified `validate()` for NaN, Inf, and coordinate limits on one matrix type | Skia documents `isFinite()` on matrix elements only. Clipper2 defers range checking to the user. No single surveyed `validate()` covering NaN, Inf, and coordinate caps was found. |
| `transform_bounds` as a named method | Skia `mapRect` maps rectangle corners; no surveyed library documents a method literally named `transform_bounds`. |
| `transform_vector` as a named method | Cairo `cairo_matrix_transform_distance`, Skia `mapVectors`, and Imath `multDirMatrix` document vector/direction mapping without that exact name. |
| `nearly_equals` as a named method | Imath `equalWithAbsError` / `equalWithRelError`; Skia uses exact `operator==` with NaN rules; JTS `equals` is exact matrix equality. |
| Invertibility epsilon threshold as a named constant | JTS and Cairo use zero determinant / degenerate matrix. Open CASCADE cites `Resolution` from package `gp` relative to scale factor. Direct2D `Invert()` returns false when not invertible without publishing a tolerance on the Determinant page. |
| Single 3x3 `Transform2D` matrix type in Clipper2 | Clipper2 documents translation, scaling, and coordinate conversion helpers; no general 2D affine matrix class appears in the Clipper2 Overview (https://angusj.com/clipper2/Docs/Overview.htm). |

---

## 13. Source index (systems covered)

1. Skia SkMatrix -- https://api.skia.org/classSkMatrix.html
2. Cairo cairo_matrix_t -- https://cairographics.org/manual/cairo-cairo-matrix-t.html
3. Microsoft Direct2D Matrix3x2F -- https://learn.microsoft.com/en-us/windows/win32/direct2d/direct2d-transforms-overview and related API pages
4. LocationTech JTS AffineTransformation -- https://locationtech.github.io/jts/javadoc/org/locationtech/jts/geom/util/AffineTransformation.html
5. Imath Matrix33 -- https://imath.readthedocs.io/en/stable/classes/Matrix33.html
6. Open CASCADE gp_Trsf2d -- https://occt3d.com/dev/doc/refman/html/classgp___trsf2d.html
7. AutoCAD / DXF block insert -- DXF INSERT reference and AutoCAD Core help pages cited in Sections 3-4
8. Clipper2 -- https://angusj.com/clipper2/Docs/Overview.htm (partial coverage; no full matrix type)