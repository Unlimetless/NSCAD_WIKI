"""
Tests for scripts/build_index.py AST records: class static member merge, file-local
static and anonymous-namespace keys, CXXRecordDecl fields, and the bidirectional OR
merge of is_static_method (declaration before definition and definition before
declaration, inside one TU and across TUs).
"""

from __future__ import annotations

import os
import shutil
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPTS = Path(os.environ.get("NSCAD_SCRIPTS_DIR", str(Path(__file__).resolve().parent.parent))).resolve()
sys.path.insert(0, str(SCRIPTS))

import build_index  # noqa: E402

HEADER_DECL_FIRST = """#include <array>
namespace nscad::kernel {
struct Point2D { double x; double y; };
struct Bounds2D { Point2D min_pt; Point2D max_pt; bool empty; };
class Transform2D { std::array<double, 6> m_; public: double m00() const; };
class Geometry {
public:
    static double signed_area(double a);
    double area() const;
    static double later(double a);
};
inline double Geometry::later(double a) { return a; }
}
"""

SOURCE_DEF = """#include "hdr.hpp"
#include <array>
namespace nscad::kernel {
double Geometry::signed_area(double a) { return a; }
double Geometry::area() const { return 1.0; }
static double file_local(double a) { return a; }
namespace {
double anon_fn(double a) {
    return a;
}
}
double anon_user(double a) { return anon_fn(a); }
double free_fn(double a) { return a + file_local(a) + anon_fn(a); }
}
"""

# Definition appears before the declaration in the same TU (definition in the
# source, declaration pulled in afterwards through an included header is not
# possible, so the header is included first and the definition follows; the
# reverse order is exercised by defining in a header before a later declaration).
DEF_FIRST = """namespace nscad::kernel {
class Geometry {
public:
    static double signed_area(double a) { return a; }
};
}
namespace nscad::kernel {
class Geometry;
}
"""


def write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


class BuildIndexAstCase(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="build-index-ast-"))
        self.old = build_index.NSCAD_DIR
        build_index.NSCAD_DIR = self.tmp
        write(self.tmp / "include" / "nscad" / "hdr.hpp", HEADER_DECL_FIRST)
        write(self.tmp / "src" / "geo.cpp", SOURCE_DEF)

    def tearDown(self):
        build_index.NSCAD_DIR = self.old
        shutil.rmtree(self.tmp, ignore_errors=True)

    def extract(self, rel):
        src = str(self.tmp / rel)
        cmd = f"clang++ -std=c++20 -I{self.tmp}/include/nscad -c {src}"
        return build_index.extract_tu_ast((rel, cmd, src))

    def by_name(self, funcs, name):
        return [f for f in funcs.values() if f["name"] == name]

    def test_static_member_decl_and_def_merge(self):
        tu = self.extract("src/geo.cpp")
        recs = self.by_name(tu["functions"], "signed_area")
        self.assertEqual(len(recs), 1, [r["key"] for r in recs])
        r = recs[0]
        self.assertTrue(r["is_definition"])
        self.assertEqual(r["file"], "src/geo.cpp")
        self.assertTrue(r["is_static_method"])
        self.assertEqual(r["owner_type"], "nscad::kernel::Geometry")
        self.assertFalse(r["key"].startswith(("src/", "include/")))

    def test_inline_static_member_defined_in_header(self):
        tu = self.extract("src/geo.cpp")
        recs = self.by_name(tu["functions"], "later")
        self.assertEqual(len(recs), 1)
        self.assertTrue(recs[0]["is_static_method"])

    def test_instance_method_is_not_static(self):
        tu = self.extract("src/geo.cpp")
        recs = self.by_name(tu["functions"], "area")
        self.assertEqual(len(recs), 1)
        self.assertFalse(recs[0]["is_static_method"])
        self.assertEqual(recs[0]["owner_type"], "nscad::kernel::Geometry")

    def test_file_local_static_and_anon_stay_file_scoped(self):
        tu = self.extract("src/geo.cpp")
        fl = self.by_name(tu["functions"], "file_local")
        an = self.by_name(tu["functions"], "anon_fn")
        fr = self.by_name(tu["functions"], "free_fn")
        self.assertTrue(fl and fl[0]["key"].startswith("src/geo.cpp::"), fl)
        self.assertTrue(an and an[0]["key"].startswith("src/geo.cpp::"), an)
        self.assertTrue(fr and not fr[0]["key"].startswith("src/geo.cpp::"), fr)

    def test_fields_extraction(self):
        tu = self.extract("src/geo.cpp")
        types = {t["name"]: t for t in tu["types"].values()}
        self.assertEqual(types["Bounds2D"]["fields"], [
            {"name": "min_pt", "type": "Point2D"},
            {"name": "max_pt", "type": "Point2D"},
            {"name": "empty", "type": "bool"},
        ])
        self.assertEqual(types["Point2D"]["fields"], [{"name": "x", "type": "double"}, {"name": "y", "type": "double"}])

    def rec(self, definition, static, owner="nscad::kernel::Geometry", kind="CXXMethodDecl"):
        return {"key": "k", "kind": kind, "is_definition": definition, "is_static_method": static,
                "owner_type": owner, "file": "src/geo.cpp" if definition else "include/nscad/hdr.hpp"}

    def test_or_merge_decl_before_def(self):
        m = build_index.merge_function_record(self.rec(False, True), self.rec(True, False, owner=""))
        self.assertTrue(m["is_static_method"])
        self.assertTrue(m["is_definition"])
        self.assertEqual(m["owner_type"], "nscad::kernel::Geometry")

    def test_or_merge_def_before_decl(self):
        m = build_index.merge_function_record(self.rec(True, False), self.rec(False, True))
        self.assertTrue(m["is_static_method"])
        self.assertTrue(m["is_definition"])
        self.assertEqual(m["file"], "src/geo.cpp")

    def test_or_merge_keeps_instance_method_non_static(self):
        m = build_index.merge_function_record(self.rec(True, False), self.rec(False, False))
        self.assertFalse(m["is_static_method"])

    def test_cross_tu_merge_both_orders(self):
        decl = self.rec(False, True)
        defn = self.rec(True, False)
        for order in ([decl, defn], [defn, decl]):
            merged = {}
            for f in order:
                merged["k"] = build_index.merge_function_record(merged.get("k"), f)
            self.assertTrue(merged["k"]["is_static_method"], order)
            self.assertTrue(merged["k"]["is_definition"], order)


if __name__ == "__main__":
    unittest.main()
