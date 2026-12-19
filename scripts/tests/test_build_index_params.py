"""
Tests for the function parameter list recorded by scripts/build_index.py (schema 1.1).

The script under test is taken from NSCAD_SCRIPTS_DIR (default: the parent of this folder):
  NSCAD_SCRIPTS_DIR=/path/to/scripts python3 -m unittest discover -s scripts/tests -v
"""

from __future__ import annotations

import os
import re
import sys
import unittest
from pathlib import Path

SCRIPTS = Path(os.environ.get("NSCAD_SCRIPTS_DIR", str(Path(__file__).resolve().parent.parent))).resolve()
sys.path.insert(0, str(SCRIPTS))

import build_index  # noqa: E402


def parm(name=None, qual=None, desugared=None):
    node = {"kind": "ParmVarDecl"}
    if name is not None:
        node["name"] = name
    typ = {}
    if qual is not None:
        typ["qualType"] = qual
    if desugared is not None:
        typ["desugaredQualType"] = desugared
    if typ:
        node["type"] = typ
    return node


class ParamListTests(unittest.TestCase):
    def test_named_reference_and_value_params(self):
        node = {"kind": "FunctionDecl", "name": "intersect_segments", "inner": [
            parm("p1", "const Point2D &"),
            parm("p2", "const Point2D &"),
            parm("out", "Point2D &"),
            {"kind": "CompoundStmt", "inner": []},
        ]}
        self.assertEqual(build_index.param_list(node), [
            {"name": "p1", "type": "const Point2D &"},
            {"name": "p2", "type": "const Point2D &"},
            {"name": "out", "type": "Point2D &"},
        ])

    def test_unnamed_param_is_empty_string(self):
        node = {"kind": "CXXMethodDecl", "name": "at", "inner": [parm(None, "double")]}
        self.assertEqual(build_index.param_list(node), [{"name": "", "type": "double"}])

    def test_pointer_param(self):
        node = {"kind": "FunctionDecl", "name": "f", "inner": [
            parm("pts", "const Point2D *"),
            parm("count", "std::size_t"),
        ]}
        self.assertEqual(build_index.param_list(node), [
            {"name": "pts", "type": "const Point2D *"},
            {"name": "count", "type": "std::size_t"},
        ])

    def test_zero_params(self):
        node = {"kind": "CXXMethodDecl", "name": "size", "inner": [{"kind": "CompoundStmt"}]}
        self.assertEqual(build_index.param_list(node), [])
        self.assertEqual(build_index.param_list({"kind": "FunctionDecl", "name": "g"}), [])

    def test_non_param_children_ignored(self):
        node = {"kind": "FunctionDecl", "name": "h", "inner": [
            {"kind": "TemplateArgument"},
            {"kind": "CompoundStmt", "inner": [parm("local", "int")]},
            parm("x", "double"),
            {"kind": "CXXDefaultArgExpr"},
        ]}
        self.assertEqual(build_index.param_list(node), [{"name": "x", "type": "double"}])

    def test_type_falls_back_to_desugared_and_empty(self):
        node = {"kind": "FunctionDecl", "name": "k", "inner": [
            parm("a", None, "Span"),
            parm("b"),
        ]}
        self.assertEqual(build_index.param_list(node), [
            {"name": "a", "type": "Span"},
            {"name": "b", "type": ""},
        ])

    def test_qual_type_preferred_over_desugared(self):
        node = {"kind": "FunctionDecl", "name": "m", "inner": [parm("s", "std::span<const Point2D>", "Span")]}
        self.assertEqual(build_index.param_list(node), [{"name": "s", "type": "std::span<const Point2D>"}])


class SchemaVersionTests(unittest.TestCase):
    def test_schema_version_is_1_1(self):
        src = (SCRIPTS / "build_index.py").read_text(encoding="utf-8")
        self.assertIn('"schema_version": "1.1"', src)
        self.assertNotIn('"schema_version": "1.0"', src)

    def test_no_script_compares_schema_version_to_1_0(self):
        pat = re.compile(r"schema_version.{0,40}(==|!=)\s*[\"']1\.0[\"']|[\"']1\.0[\"']\s*(==|!=).{0,40}schema_version")
        hits = []
        for p in sorted(SCRIPTS.rglob("*.py")):
            for lno, ln in enumerate(p.read_text(encoding="utf-8").splitlines(), start=1):
                if pat.search(ln):
                    hits.append(f"{p.relative_to(SCRIPTS)}:{lno}")
        self.assertEqual(hits, [])


if __name__ == "__main__":
    unittest.main()
