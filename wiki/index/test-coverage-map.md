---
type: index
title: "AST Tabanlı Test ve Fuzz Kapsam Haritası"
description: "Public/çekirdek C++ sembollerinin AST çağrı grafiği üzerinden doğrudan ve dolaylı test eşlemesi."
resource: "nscad/tests/"
tags: [index, tests, fuzz, ast]
authored_by: "build_index.py"
created: "2026-12-06"
updated: "2026-12-06"
source_commit: "8b747d5"
human_approved: false
---

# AST Tabanlı Test, Fuzz ve Benchmark Kapsam Haritası

Üst dizin: [Ana İndeks](../../index.md) | Envanter: [codebase-inventory.md](codebase-inventory.md)

> Bu harita dosya adına göre değil, `clang++` AST çağrı grafiğinde test ve fuzz dosyalarının gerçekten çağırdığı çekirdek sembollere göre üretilmiştir (`python3 scripts/query_index.py --tests <sembol>`).

## En Çok Test Edilen Çekirdek Sembolleri (Doğrudan AST Çağrısı — İlk 60)

| Sembol | Modül | Doğrudan Test | Toplam Test (Dolaylı Dahil) | Örnek Testler |
|---|---|---|---|---|
| `nscad::kernel::get_entity` | [database](../sources/mod-database.md) | 98 | 144 | `tests/alloc_probe.h`, `tests/atomicity/alloc_commit_undo_journal.cpp`, `tests/atomicity/alloc_register_entity_order.cpp` *(+95)* |
| `nscad::kernel::CadDatabase::last_error` | [database](../sources/mod-database.md) | 93 | 114 | `tests/atomicity/constraint_solve_all_or_nothing.cpp`, `tests/atomicity/edit_all_or_nothing.cpp`, `tests/atomicity/edit_guards_stretch_grip.cpp` *(+90)* |
| `nscad::kernel::CadEntity::become` | [database](../sources/mod-database.md) | 84 | 146 | `tests/atomicity/alloc_copy_selection.cpp`, `tests/atomicity/alloc_redo_draw_order.cpp`, `tests/atomicity/alloc_register_entity_order.cpp` *(+81)* |
| `nscad::kernel::add_line` | [database](../sources/mod-database.md) | 84 | 84 | `tests/atomicity/alloc_commit_undo_journal.cpp`, `tests/atomicity/alloc_copy_selection.cpp`, `tests/atomicity/alloc_redo_draw_order.cpp` *(+81)* |
| `nscad::kernel::add_block` | [block](../sources/mod-block.md) | 68 | 69 | `tests/atomicity/alloc_copy_selection.cpp`, `tests/atomicity/alloc_redo_draw_order.cpp`, `tests/atomicity/alloc_register_entity_order.cpp` *(+65)* |
| `nscad::kernel::CadEntity::end_pt` | [database](../sources/mod-database.md) | 62 | 135 | `tests/atomicity/alloc_copy_selection.cpp`, `tests/atomicity/alloc_redo_draw_order.cpp`, `tests/atomicity/alloc_register_entity_order.cpp` *(+59)* |
| `nscad::kernel::add_layer` | [database](../sources/mod-database.md) | 62 | 63 | `tests/atomicity/alloc_redo_draw_order.cpp`, `tests/atomicity/alloc_register_entity_order.cpp`, `tests/atomicity/alloc_rollback_clear.cpp` *(+59)* |
| `nscad::kernel::begin_transaction` | [undo](../sources/mod-undo.md) | 62 | 62 | `tests/atomicity/alloc_commit_undo_journal.cpp`, `tests/atomicity/alloc_copy_selection.cpp`, `tests/atomicity/alloc_redo_draw_order.cpp` *(+59)* |
| `nscad::kernel::commit_transaction` | [undo](../sources/mod-undo.md) | 54 | 78 | `tests/atomicity/alloc_commit_undo_journal.cpp`, `tests/atomicity/alloc_redo_draw_order.cpp`, `tests/atomicity/alloc_rollback_clear.cpp` *(+51)* |
| `nscad::kernel::serialize` | [format](../sources/mod-format.md) | 54 | 54 | `tests/alloc_probe.h`, `tests/atomicity/alloc_copy_selection.cpp`, `tests/atomicity/alloc_register_entity_order.cpp` *(+51)* |
| `nscad::kernel::CadDatabase::size` | [database](../sources/mod-database.md) | 53 | 53 | `tests/alloc_probe.h`, `tests/atomicity/alloc_copy_selection.cpp`, `tests/atomicity/alloc_redo_draw_order.cpp` *(+50)* |
| `nscad::kernel::CadEntity::start_pt` | [database](../sources/mod-database.md) | 52 | 133 | `tests/atomicity/alloc_register_entity_order.cpp`, `tests/atomicity/block_undo.cpp`, `tests/atomicity/edit_guards_stretch_grip.cpp` *(+49)* |
| `nscad::kernel::undo` | [undo](../sources/mod-undo.md) | 48 | 48 | `tests/atomicity/alloc_commit_undo_journal.cpp`, `tests/atomicity/alloc_copy_selection.cpp`, `tests/atomicity/alloc_redo_draw_order.cpp` *(+45)* |
| `nscad::kernel::deserialize_database` | [format](../sources/mod-format.md) | 43 | 52 | `tests/atomicity/edit_guards_stretch_grip.cpp`, `tests/atomicity/transaction_characterization.cpp`, `tests/geometry/dimension_entities.cpp` *(+40)* |
| `nscad::kernel::add_entity` | [database](../sources/mod-database.md) | 39 | 52 | `tests/atomicity/alloc_redo_draw_order.cpp`, `tests/atomicity/alloc_register_entity_order.cpp`, `tests/atomicity/edit_all_or_nothing.cpp` *(+36)* |
| `nscad::kernel::add_insert` | [database](../sources/mod-database.md) | 39 | 40 | `tests/atomicity/alloc_copy_selection.cpp`, `tests/atomicity/alloc_redo_draw_order.cpp`, `tests/atomicity/alloc_rollback_clear.cpp` *(+36)* |
| `nscad::kernel::add_polyline` | [database](../sources/mod-database.md) | 39 | 39 | `tests/atomicity/alloc_copy_selection.cpp`, `tests/atomicity/alloc_rollback_clear.cpp`, `tests/atomicity/alloc_undo_redo_apply.cpp` *(+36)* |
| `nscad::kernel::CadEntity::type` | [database](../sources/mod-database.md) | 34 | 155 | `tests/atomicity/edit_all_or_nothing.cpp`, `tests/atomicity/transaction.cpp`, `tests/atomicity/undo_stack.cpp` *(+31)* |
| `nscad::kernel::serialize_database` | [format](../sources/mod-format.md) | 33 | 83 | `tests/atomicity/solve.cpp`, `tests/geometry/dimension_entities.cpp`, `tests/input_gate/associative_hatch_loop_cap.cpp` *(+30)* |
| `nscad::kernel::CadDatabase::transaction_delta_count` | [database](../sources/mod-database.md) | 33 | 33 | `tests/alloc_probe.h`, `tests/atomicity/alloc_copy_selection.cpp`, `tests/atomicity/alloc_register_entity_order.cpp` *(+30)* |
| `nscad::kernel::redo` | [undo](../sources/mod-undo.md) | 33 | 33 | `tests/atomicity/alloc_redo_draw_order.cpp`, `tests/atomicity/alloc_undo_redo_apply.cpp`, `tests/atomicity/block_undo.cpp` *(+30)* |
| `nscad::kernel::CadDatabase::undo_depth` | [database](../sources/mod-database.md) | 32 | 33 | `tests/alloc_probe.h`, `tests/atomicity/alloc_commit_undo_journal.cpp`, `tests/atomicity/alloc_copy_selection.cpp` *(+29)* |
| `nscad::kernel::CadEntity::start_pt` | [database](../sources/mod-database.md) | 31 | 149 | `tests/atomicity/alloc_commit_undo_journal.cpp`, `tests/atomicity/constraint_solve_all_or_nothing.cpp`, `tests/atomicity/edit_all_or_nothing.cpp` *(+28)* |
| `nscad::kernel::update_entity` | [database](../sources/mod-database.md) | 28 | 54 | `tests/atomicity/alloc_register_entity_order.cpp`, `tests/atomicity/edit_all_or_nothing.cpp`, `tests/atomicity/edit_guards_stretch_grip.cpp` *(+25)* |
| `nscad::kernel::add_circle` | [database](../sources/mod-database.md) | 27 | 28 | `tests/atomicity/alloc_register_entity_order.cpp`, `tests/atomicity/alloc_rollback_clear.cpp`, `tests/atomicity/constraint_solve_all_or_nothing.cpp` *(+24)* |
| `nscad::kernel::add` | [selection](../sources/mod-selection.md) | 27 | 27 | `tests/atomicity/alloc_copy_selection.cpp`, `tests/atomicity/alloc_rollback_clear.cpp`, `tests/atomicity/alloc_undo_redo_apply.cpp` *(+24)* |
| `nscad::kernel::CadEntity::points` | [database](../sources/mod-database.md) | 25 | 111 | `tests/atomicity/edit_guards_stretch_grip.cpp`, `tests/atomicity/undo_budget.cpp`, `tests/geometry/block_resolve_semantics.cpp` *(+22)* |
| `nscad::kernel::remove_entity` | [database](../sources/mod-database.md) | 25 | 64 | `tests/atomicity/alloc_redo_draw_order.cpp`, `tests/atomicity/alloc_register_entity_order.cpp`, `tests/atomicity/alloc_rollback_clear.cpp` *(+22)* |
| `nscad::kernel::CadDatabase::entities` | [database](../sources/mod-database.md) | 25 | 25 | `tests/atomicity/alloc_copy_selection.cpp`, `tests/atomicity/alloc_redo_draw_order.cpp`, `tests/atomicity/alloc_register_entity_order.cpp` *(+22)* |
| `nscad::kernel::set_selection` | [selection](../sources/mod-selection.md) | 25 | 25 | `tests/atomicity/alloc_copy_selection.cpp`, `tests/atomicity/alloc_rollback_clear.cpp`, `tests/atomicity/alloc_undo_redo_apply.cpp` *(+22)* |
| `nscad::kernel::CadEntity::end_pt` | [database](../sources/mod-database.md) | 24 | 149 | `tests/atomicity/constraint_solve_all_or_nothing.cpp`, `tests/atomicity/edit_guards_stretch_grip.cpp`, `tests/atomicity/transaction.cpp` *(+21)* |
| `nscad::kernel::CadEntity::insert_pt` | [database](../sources/mod-database.md) | 23 | 101 | `tests/geometry/block_insert_transform.cpp`, `tests/geometry/block_resolve_semantics.cpp`, `tests/geometry/entity_bounds.cpp` *(+20)* |
| `nscad::kernel::rollback_transaction` | [undo](../sources/mod-undo.md) | 23 | 54 | `tests/atomicity/alloc_copy_selection.cpp`, `tests/atomicity/alloc_register_entity_order.cpp`, `tests/atomicity/block_undo.cpp` *(+20)* |
| `nscad::kernel::polygon_boolean` | [boolean](../sources/mod-boolean.md) | 23 | 41 | `tests/boolean/coincidence_predicate_contract.cpp`, `tests/boolean/eps_boundary_contract.cpp`, `tests/boolean/near_collinear_contract.cpp` *(+20)* |
| `nscad::kernel::nearly_equals` | [geometry](../sources/mod-geometry.md) | 22 | 185 | `tests/edit/edit_fillet.cpp`, `tests/edit/edit_trim.cpp`, `tests/geometry/block_resolve_semantics.cpp` *(+19)* |
| `nscad::kernel::to_string` | [geometry](../sources/mod-geometry.md) | 22 | 68 | `tests/atomicity/edit_all_or_nothing.cpp`, `tests/atomicity/journal_before_mutate.cpp`, `tests/atomicity/measure_style_conflict_refusal.cpp` *(+19)* |
| `nscad::kernel::set_layer_locked` | [database](../sources/mod-database.md) | 22 | 22 | `tests/atomicity/alloc_register_entity_order.cpp`, `tests/atomicity/constraint_solve_all_or_nothing.cpp`, `tests/atomicity/edit_all_or_nothing.cpp` *(+19)* |
| `nscad::kernel::CadEntity::points` | [database](../sources/mod-database.md) | 21 | 151 | `tests/atomicity/edit_guards_stretch_grip.cpp`, `tests/edit/edit_offset.cpp`, `tests/edit/edit_trim.cpp` *(+18)* |
| `nscad::kernel::CadEntity::block_name` | [database](../sources/mod-database.md) | 21 | 85 | `tests/geometry/block_resolve_semantics.cpp`, `tests/geometry/selection_insert_contract.cpp`, `tests/input_gate/entity_type_fields.cpp` *(+18)* |
| `nscad::kernel::area` | [polygon](../sources/mod-polygon.md) | 21 | 38 | `tests/geometry/boolean_basics.cpp`, `tests/geometry/boolean_holes.cpp`, `tests/geometry/boolean_pinch.cpp` *(+18)* |
| `nscad::kernel::add_hatch_associative` | [database](../sources/mod-database.md) | 21 | 21 | `tests/atomicity/alloc_copy_selection.cpp`, `tests/atomicity/solve.cpp`, `tests/geometry/bulge_arc_math.cpp` *(+18)* |
| `nscad::kernel::move_entity` | [edit](../sources/mod-edit.md) | 20 | 24 | `tests/atomicity/alloc_commit_undo_journal.cpp`, `tests/atomicity/alloc_copy_selection.cpp`, `tests/atomicity/alloc_register_entity_order.cpp` *(+17)* |
| `nscad::kernel::CadEntity::hatch` | [database](../sources/mod-database.md) | 19 | 151 | `tests/geometry/bulge_arc_math.cpp`, `tests/geometry/grip_points_stretch.cpp`, `tests/geometry/hatch.cpp` *(+16)* |
| `nscad::kernel::get_layer` | [database](../sources/mod-database.md) | 19 | 146 | `tests/atomicity/edit_all_or_nothing.cpp`, `tests/atomicity/journal_before_mutate.cpp`, `tests/atomicity/nested_transaction.cpp` *(+16)* |
| `nscad::kernel::CadDatabase::can_redo` | [database](../sources/mod-database.md) | 19 | 20 | `tests/alloc_probe.h`, `tests/atomicity/alloc_commit_undo_journal.cpp`, `tests/atomicity/alloc_rollback_clear.cpp` *(+16)* |
| `nscad::kernel::Bounds2D::is_empty` | [geometry](../sources/mod-geometry.md) | 18 | 146 | `tests/geometry/bulge_arc_math.cpp`, `tests/geometry/bulge_polyline_shapes.cpp`, `tests/geometry/entity_bounds.cpp` *(+15)* |
| `nscad::kernel::get_block` | [block](../sources/mod-block.md) | 18 | 144 | `tests/atomicity/nested_transaction.cpp`, `tests/atomicity/transaction.cpp`, `tests/input_gate/attdef_rule.cpp` *(+15)* |
| `nscad::kernel::Point2D::exact_equal` | [geometry](../sources/mod-geometry.md) | 18 | 57 | `tests/atomicity/block_undo.cpp`, `tests/boolean/eps_boundary_contract.cpp`, `tests/boolean/near_collinear_contract.cpp` *(+15)* |
| `nscad::kernel::bounds` | [geometry](../sources/mod-geometry.md) | 18 | 34 | `tests/geometry/block_transform_parity.cpp`, `tests/geometry/block_transform_shapes.cpp`, `tests/geometry/bulge.cpp` *(+15)* |
| `nscad::kernel::add_dim_style` | [tables](../sources/mod-tables.md) | 17 | 59 | `tests/atomicity/alloc_register_entity_order.cpp`, `tests/atomicity/measure_style_conflict_refusal.cpp`, `tests/atomicity/nested_transaction.cpp` *(+14)* |
| `nscad::kernel::explode_insert` | [block](../sources/mod-block.md) | 17 | 17 | `tests/geometry/attribute_explode_to_text.cpp`, `tests/geometry/block_resolve_semantics.cpp`, `tests/geometry/block_transform_parity.cpp` *(+14)* |
| `nscad::kernel::add_linetype` | [tables](../sources/mod-tables.md) | 16 | 59 | `tests/atomicity/alloc_register_entity_order.cpp`, `tests/atomicity/nested_transaction.cpp`, `tests/atomicity/rollback_and_clear.cpp` *(+13)* |
| `nscad::kernel::add_arc` | [database](../sources/mod-database.md) | 16 | 17 | `tests/atomicity/edit_guards_stretch_grip.cpp`, `tests/atomicity/register_entity_ids.cpp`, `tests/edit/edit_offset.cpp` *(+13)* |
| `nscad::kernel::add_attribute_def` | [block](../sources/mod-block.md) | 16 | 16 | `tests/geometry/attribute_explode_to_text.cpp`, `tests/input_gate/attdef_rule.cpp`, `tests/input_gate/entity_type_fields.cpp` *(+13)* |
| `nscad::kernel::has_dim_style` | [tables](../sources/mod-tables.md) | 15 | 60 | `tests/atomicity/edit_all_or_nothing.cpp`, `tests/atomicity/measure_chain_all_or_nothing.cpp`, `tests/atomicity/measure_refusal.cpp` *(+12)* |
| `nscad::kernel::Polygon2D::size` | [geometry](../sources/mod-geometry.md) | 15 | 24 | `tests/boolean/eps_boundary_contract.cpp`, `tests/geometry/concave_ortho_offset.cpp`, `tests/geometry/concave_ortho_offset_closure.cpp` *(+12)* |
| `nscad::kernel::PolyBoolResult::total_shape_area` | [boolean](../sources/mod-boolean.md) | 15 | 20 | `tests/boolean/coincidence_predicate_contract.cpp`, `tests/boolean/eps_boundary_contract.cpp`, `tests/boolean/near_collinear_contract.cpp` *(+12)* |
| `nscad::kernel::Dimension::measure_segment` | [dimension](../sources/mod-dimension.md) | 15 | 15 | `tests/atomicity/measure_refusal.cpp`, `tests/atomicity/measure_style_conflict_refusal.cpp`, `tests/edit/edit_offset.cpp` *(+12)* |
| `nscad::kernel::transform_selection` | [selection](../sources/mod-selection.md) | 15 | 15 | `tests/atomicity/edit_all_or_nothing.cpp`, `tests/atomicity/operation_scope.cpp`, `tests/atomicity/selection_edit_step.cpp` *(+12)* |
| `nscad::kernel::CadEntity::radius` | [database](../sources/mod-database.md) | 14 | 101 | `tests/atomicity/edit_all_or_nothing.cpp`, `tests/atomicity/edit_guards_stretch_grip.cpp`, `tests/geometry/block_transform_shapes.cpp` *(+11)* |

## Yapılandırma Dışı veya Derlenmeyen Test/Fuzz/Fixture Dosyaları

- `uncompiled`: `nscad/tests/fixtures/tolerance_literals/clean/x.cpp` — Ana CMake derlemesi dışında
- `uncompiled`: `nscad/tests/fixtures/tolerance_literals/dotted_mantissa/x.cpp` — Ana CMake derlemesi dışında
- `uncompiled`: `nscad/tests/fixtures/tolerance_literals/hex_float/x.cpp` — Ana CMake derlemesi dışında
- `uncompiled`: `nscad/tests/fixtures/tolerance_literals/large_exponent/x.cpp` — Ana CMake derlemesi dışında
- `uncompiled`: `nscad/tests/fixtures/tolerance_literals/positive_exponent/x.cpp` — Ana CMake derlemesi dışında
- `uncompiled`: `nscad/tests/fixtures/tolerance_literals/small_decimal/x.cpp` — Ana CMake derlemesi dışında
- `uncompiled`: `nscad/tests/fixtures/tolerance_literals/upper_e/x.cpp` — Ana CMake derlemesi dışında
- `disabled_by_option`: `nscad/tests/fuzz/fuzz_json.cpp` — NSCAD_BUILD_LIBFUZZER=OFF
- `uncompiled`: `nscad/tests/install_consumer/main.cpp` — Ana CMake derlemesi dışında
