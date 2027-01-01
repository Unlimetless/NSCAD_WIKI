---
type: index
title: "Codebase Inventory (nscad/)"
description: "nscad/ file inventory, line counts, SHA-256 digests and compile statuses."
resource: "nscad/"
tags: [index, inventory, nscad]
authored_by: "build_index.py"
created: "2026-12-30"
updated: "2026-12-30"
source_commit: "002b303"
human_approved: false
---

# Codebase Inventory (`nscad/`)

Parent: [Main Index](../../index.md) | Overview: [overview.md](../../overview.md) | Commit: `002b303` (`2026-12-30`)

## Summary Metrics

| Metric | Value |
|---|---|
| Total files (`nscad/`) | 370 |
| `include/` (Public Headers) | 31 |
| `src/` (Implementation) | 75 |
| `tests/` | 232 |
| `tools/` | 18 |
| Core Line Count (`include` + `src`) | 29325 |
| Test Line Count (`tests/`) | 55177 |
| Compiled `.cpp` (`compiled`) | 271 |
| Build-disabled `.cpp` (`disabled_by_option`) | 1 |
| Uncompiled `.cpp` (`uncompiled`) | 8 |

## Module Summary

| Module | Source Card | Header | Impl | Core LOC | Description |
|---|---|---|---|---|---|
| `block` | [mod-block](../sources/mod-block.md) | 1 | 4 | 1234 | Block definitions, hierarchical resolution (`BlockResolve`), transformation and attributes. |
| `boolean` | [mod-boolean](../sources/mod-boolean.md) | 1 | 1 | 1974 | On a planar arrangement of `Union`, `Intersection`, `Difference` and `Xor`. |
| `constraint` | [mod-constraint](../sources/mod-constraint.md) | 1 | 1 | 683 | Closed-form 2D geometric constraint solver. |
| `database` | [mod-database](../sources/mod-database.md) | 3 | 6 | 3627 | Main database CRUD, layer rules, draw order, validation and semantic fields. |
| `dimension` | [mod-dimension](../sources/mod-dimension.md) | 1 | 1 | 1203 | Aligned, radius, diameter, angular and ordinate dimension geometry. |
| `edit` | [mod-edit](../sources/mod-edit.md) | 1 | 4 | 2264 | `Line`/`Polyline`/`Arc`/`Circle` on Trim, Extend, Offset, Fillet, Chamfer and Grip. |
| `format` | [mod-format](../sources/mod-format.md) | 1 | 3 | 2114 | Streaming `.nscad` JSON save/load and schema validation. |
| `geometry` | [mod-geometry](../sources/mod-geometry.md) | 2 | 5 | 2532 | `Point2D`, `Bounds2D`, analytic geometry helpers, `KernelError` and `Transform2D`. |
| `hatch` | [mod-hatch](../sources/mod-hatch.md) | 1 | 2 | 714 | Hatch boundary loops and scanline fill generation. |
| `internal` | [mod-internal](../sources/mod-internal.md) | 0 | 25 | 3360 | Shewchuk `exact_orient`/`exact_crossing`, scaled tolerances, `angle_reduce` and internal helpers. |
| `math` | [mod-math](../sources/mod-math.md) | 1 | 7 | 1188 | Platform-independent, `<= 1 ULP` deterministic trigonometry and `hypot` engine. |
| `policy` | [mod-policy](../sources/mod-policy.md) | 5 | 0 | 436 | Central numeric tolerances (`precision.hpp`), checked conversions (`checked_cast.hpp`), resource caps (`limits.hpp`), `policy.hpp` umbrella and `kernel.h`. |
| `polygon` | [mod-polygon](../sources/mod-polygon.md) | 5 | 8 | 3459 | `Polygon2D` measurement/validation, single/multi-ring offset, slicing, `Region` and `Simplify`. |
| `selection` | [mod-selection](../sources/mod-selection.md) | 2 | 2 | 1556 | Selection sets, batch transformations and Guttman quadratic R-Tree index. |
| `snap` | [mod-snap](../sources/mod-snap.md) | 1 | 1 | 881 | Object snap (`SnapEngine`), orthogonal/polar/grid and intersection pair limit. |
| `tables` | [mod-tables](../sources/mod-tables.md) | 1 | 1 | 303 | Linetype, text style and dimension style symbol tables. |
| `text` | [mod-text](../sources/mod-text.md) | 2 | 2 | 333 | Arrow/line/note (`Leader`) and multi-line text wrapping (`MText`). |
| `undo` | [mod-undo](../sources/mod-undo.md) | 2 | 2 | 1464 | Inverse-delta transaction journal and bounded undo stack (`UndoStack`). |

## Uncompiled or Build-Disabled `.cpp` Files

| Status | File | Description |
|---|---|---|
| `uncompiled` | `nscad/tests/fixtures/tolerance_literals/clean/x.cpp` | Not included in the main CMake targets (fixture / install consumer) |
| `uncompiled` | `nscad/tests/fixtures/tolerance_literals/dotted_mantissa/x.cpp` | Not included in the main CMake targets (fixture / install consumer) |
| `uncompiled` | `nscad/tests/fixtures/tolerance_literals/hex_float/x.cpp` | Not included in the main CMake targets (fixture / install consumer) |
| `uncompiled` | `nscad/tests/fixtures/tolerance_literals/large_exponent/x.cpp` | Not included in the main CMake targets (fixture / install consumer) |
| `uncompiled` | `nscad/tests/fixtures/tolerance_literals/positive_exponent/x.cpp` | Not included in the main CMake targets (fixture / install consumer) |
| `uncompiled` | `nscad/tests/fixtures/tolerance_literals/small_decimal/x.cpp` | Not included in the main CMake targets (fixture / install consumer) |
| `uncompiled` | `nscad/tests/fixtures/tolerance_literals/upper_e/x.cpp` | Not included in the main CMake targets (fixture / install consumer) |
| `disabled_by_option` | `nscad/tests/fuzz/fuzz_json.cpp` | NSCAD_BUILD_LIBFUZZER=OFF |
| `uncompiled` | `nscad/tests/install_consumer/main.cpp` | Not included in the main CMake targets (fixture / install consumer) |

## All Core Files (`include/` and `src/`)

| Module | File Path | Status | Lines | SHA-256 |
|---|---|---|---|---|
| [policy](../sources/mod-policy.md) | `nscad/include/kernel.h` | `n/a` | 50 | `c8815a1cf86d16131ceff9d1cb284cd79768145caa4634357f1dd6e242b17e21` |
| [block](../sources/mod-block.md) | `nscad/include/nscad/attribute.hpp` | `n/a` | 75 | `491306ed9f1ccbdc6ad08eff723fc6331995afb687383bc8754d2fd89be6c2e0` |
| [policy](../sources/mod-policy.md) | `nscad/include/nscad/checked_cast.hpp` | `n/a` | 104 | `ad65ad8e522a939ce21bfdebf5d011b5c953a0e6edd6c292ec2ba8612dababae` |
| [constraint](../sources/mod-constraint.md) | `nscad/include/nscad/constraint.hpp` | `n/a` | 115 | `479c5b06d61f4666d1ca4668d540fb0ed498adca21d43df98a9a26f32a0c0e1a` |
| [database](../sources/mod-database.md) | `nscad/include/nscad/database.hpp` | `n/a` | 962 | `ffd3b5a2e049c902d32311999d1e1ff5b0dacdf7b1278de946bb5995c9a60552` |
| [dimension](../sources/mod-dimension.md) | `nscad/include/nscad/dimensions.hpp` | `n/a` | 227 | `5d6b3e0be102b0d5cbd99e23540cca94b275c41a85758b75c7424df0c6780097` |
| [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp` | `n/a` | 564 | `21d0a2819eea94f66a035ba116fb6195b73f2e261890c2d089d4cf729a9838eb` |
| [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp` | `n/a` | 709 | `cfbc3389db14ea1b40d1c78b386e6c4605b920197628016206dd73da713e0a96` |
| [edit](../sources/mod-edit.md) | `nscad/include/nscad/grip.hpp` | `n/a` | 83 | `3ac8f4e22b62668907b90d7583003d4a05b9a47bc05004e8303c2b5244d62284` |
| [hatch](../sources/mod-hatch.md) | `nscad/include/nscad/hatch.hpp` | `n/a` | 162 | `b40928a853e134fce36b2ffd3935b48745c55a99f0a957d730bbbc741d5f2fa4` |
| [text](../sources/mod-text.md) | `nscad/include/nscad/leader.hpp` | `n/a` | 22 | `5ff9686bc818e0c691dc103f5cad13cbc1d096887d244feec459bf7f8c92736a` |
| [policy](../sources/mod-policy.md) | `nscad/include/nscad/limits.hpp` | `n/a` | 134 | `ca8c8cf31ed5af126e77c7e02f5fcb796cd4058b84e4d5631f32f14274c65a00` |
| [math](../sources/mod-math.md) | `nscad/include/nscad/math.hpp` | `n/a` | 88 | `9c09470e5dff6e0848fa885397bfde6a9d50e58ccf5cbe368cb796ce7869e1e9` |
| [text](../sources/mod-text.md) | `nscad/include/nscad/mtext.hpp` | `n/a` | 36 | `cef308e7a564819a1b75b8ae96966ded8fbfa999c34418f70b7342545f7cb18f` |
| [polygon](../sources/mod-polygon.md) | `nscad/include/nscad/offset_rings.hpp` | `n/a` | 74 | `bbafe8bb84411d962418a63d229be2e25ba49f1060cd58b974b4463a7d1deca2` |
| [format](../sources/mod-format.md) | `nscad/include/nscad/persistence.hpp` | `n/a` | 152 | `1586ab3b39b285b1d2881e0d628c2cb69fa73f2d792fd3a63860ed1e277606e7` |
| [policy](../sources/mod-policy.md) | `nscad/include/nscad/policy.hpp` | `n/a` | 18 | `697f4dc3af04504dfce7de72c5e47cb8d5cfef2030b60a296e70f4159dcf829a` |
| [boolean](../sources/mod-boolean.md) | `nscad/include/nscad/polygon_boolean.hpp` | `n/a` | 89 | `1a7bb1d99c8ef45f7bf6696b1bcf945b1b082522523f7c11726deb61ec6adc4c` |
| [polygon](../sources/mod-polygon.md) | `nscad/include/nscad/polygon_offset.hpp` | `n/a` | 63 | `d4748e921be5dac406c654bc8438d5e9708ba01bd2aa8bcebf1d2732a991836b` |
| [polygon](../sources/mod-polygon.md) | `nscad/include/nscad/polygon_slice.hpp` | `n/a` | 15 | `c43eacdbc07e5ba7a258c63a86afeb9cd1601203b86b379609fa1b678354cd2d` |
| [policy](../sources/mod-policy.md) | `nscad/include/nscad/precision.hpp` | `n/a` | 130 | `e3990f52da8b875feeca0269ff6b64f33c76c60de5d375416c04ee768dff7025` |
| [polygon](../sources/mod-polygon.md) | `nscad/include/nscad/region.hpp` | `n/a` | 87 | `fa3923fdad66b9a860f6dbd4a1434f671066ca75c6e527a49dd8275bc732ba0b` |
| [selection](../sources/mod-selection.md) | `nscad/include/nscad/selection.hpp` | `n/a` | 81 | `ef209960baae7e0b2c503a3d0bcf68dd24feb0da1e32983de878a473bc03a293` |
| [database](../sources/mod-database.md) | `nscad/include/nscad/semantic.hpp` | `n/a` | 52 | `21eee61272e30651e7dcd6325c45d60f1ddd16dcafce2e659d9be5a72e722598` |
| [polygon](../sources/mod-polygon.md) | `nscad/include/nscad/simplify.hpp` | `n/a` | 69 | `7c424662964b3d02fcae7f2866884324d5b248c1e89a975dd1d9f070bdb27f74` |
| [snap](../sources/mod-snap.md) | `nscad/include/nscad/snap_engine.hpp` | `n/a` | 152 | `e3dc96409c796296b7d1e04be1eafec1825f75568de30ad040e0fd705edc5016` |
| [selection](../sources/mod-selection.md) | `nscad/include/nscad/spatial_index.hpp` | `n/a` | 86 | `5d66e5ddb3d606fb25b894f6380521eb3aaf05a7c45a33089cb53f89e130cdd7` |
| [tables](../sources/mod-tables.md) | `nscad/include/nscad/styles.hpp` | `n/a` | 35 | `6d2e6fd7d0bd205180c45e3a1e746caeaf4c51187cec7e5155858b6f92db114b` |
| [undo](../sources/mod-undo.md) | `nscad/include/nscad/transaction.hpp` | `n/a` | 125 | `40f5de80a5427bfca1a3e7456df6a41f8345869a98f9ca7c5285c94f8f941672` |
| [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/transform2d.hpp` | `n/a` | 198 | `5c7bf4afda1689cbb4aa987895e4b30534909b14bc67b71f9789c6708b31f98d` |
| [undo](../sources/mod-undo.md) | `nscad/include/nscad/undo_stack.hpp` | `n/a` | 227 | `d8e9c4ccd657aefdced381ff314ddd04bc59ef88d567af1eb07c13336480c25a` |
| [block](../sources/mod-block.md) | `nscad/src/block/Attribute.cpp` | `compiled` | 240 | `299fce62461c99c84ade2443ec3c67caeeaa4d85d3c294d18eff0ed4b7137f48` |
| [block](../sources/mod-block.md) | `nscad/src/block/BlockApi.cpp` | `compiled` | 410 | `a1847b8e19447ab48f96df4b2d80977cffed7ef6f4af4713fe674cb66111b601` |
| [block](../sources/mod-block.md) | `nscad/src/block/BlockMath.cpp` | `compiled` | 292 | `522555b0d85df7e24d1e6b22ee50d308f3b15e4c4dd510dea6a73dc7d1868b8c` |
| [block](../sources/mod-block.md) | `nscad/src/block/BlockResolve.cpp` | `compiled` | 217 | `69a97c2750b9fdfbc0c5e5320bd0a7bd438b4cf29b3b297c3b7dc7aadb694aaa` |
| [boolean](../sources/mod-boolean.md) | `nscad/src/boolean/PolygonBoolean.cpp` | `compiled` | 1885 | `3488bb761c13d02e09aa89a951941cfb288f2791297755ff293a9512f102e49a` |
| [constraint](../sources/mod-constraint.md) | `nscad/src/constraint/Constraint.cpp` | `compiled` | 568 | `e00cd596df196a0a0e095d6585b5b0331650e17ba10afeef3db673c5c5bd7cb5` |
| [database](../sources/mod-database.md) | `nscad/src/database/CadDatabase.cpp` | `compiled` | 434 | `69336fcdc1420d35e229322e1d3790f3459cc893503550cec552604b4b9b0628` |
| [database](../sources/mod-database.md) | `nscad/src/database/DatabaseBounds.cpp` | `compiled` | 72 | `88b8b2ccf595da0d0ecdb01fb3604ae4b0618c035441e080cfbb7d5cb03236ef` |
| [database](../sources/mod-database.md) | `nscad/src/database/DatabaseCrud.cpp` | `compiled` | 320 | `8024ad5191360beef2c800c7fb4b61bd690a2ef329224b72454164a42be31030` |
| [database](../sources/mod-database.md) | `nscad/src/database/DatabaseDrawOrder.cpp` | `compiled` | 149 | `c3bdebb84fc1e87f4bfc2c238d0db4457d8e96e993c89d80674e721c22905edb` |
| [database](../sources/mod-database.md) | `nscad/src/database/DatabaseLayers.cpp` | `compiled` | 285 | `82bea4afd907ac69940592b6443afd577fe8bc8f1ce0b363c7280bb82c5ee603` |
| [database](../sources/mod-database.md) | `nscad/src/database/DatabaseValidation.cpp` | `compiled` | 789 | `df09df8dc6ea6cde5a6c72cba26908e1397d9a438c0d4f7078b7f8f80f8203fc` |
| [dimension](../sources/mod-dimension.md) | `nscad/src/dimension/Dimension.cpp` | `compiled` | 976 | `8e3e24706f307805385d3dae9071c42f40b0be3c713282570effc7b0c8eb9318` |
| [edit](../sources/mod-edit.md) | `nscad/src/edit/EditFillet.cpp` | `compiled` | 237 | `6f6d622d357bdeb37c3ee4d4ec3768bc2aa86dca85906dfdd40109e97f1e3e1b` |
| [edit](../sources/mod-edit.md) | `nscad/src/edit/EditOffset.cpp` | `compiled` | 393 | `029448b0237e4b48036dcca91efad37c14917e48c585a0e73a17597bdf229005` |
| [edit](../sources/mod-edit.md) | `nscad/src/edit/EditTrim.cpp` | `compiled` | 1009 | `123e913074435728e789cd64a8c508e7cd3339b4c20101314f1dbce9c0ca205a` |
| [edit](../sources/mod-edit.md) | `nscad/src/edit/Grip.cpp` | `compiled` | 542 | `ce7cff60ef66072ff1576fac546cde35d067266d21199069898053e534a6c196` |
| [format](../sources/mod-format.md) | `nscad/src/format/AttributePersistence.cpp` | `compiled` | 205 | `959898175198eabbf9147e1ed38bf5c83dd4bd65b5ea7dcb2204679b763720c8` |
| [format](../sources/mod-format.md) | `nscad/src/format/Persistence.cpp` | `compiled` | 1140 | `350d415826115177c9cb8cb9fedcdfe3e7d76988be413eea630e922bbede36de` |
| [format](../sources/mod-format.md) | `nscad/src/format/PersistenceEntity.cpp` | `compiled` | 617 | `27294f23739a6a5adb5c67985506d5994fbddb292b5bf891f75f03f7cd5bb766` |
| [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Bounds.cpp` | `compiled` | 93 | `1b8213813bed409ee6ae9cd580cddfe3152cd34dfa95fdfff796fcd5ada2d5ba` |
| [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Entity.cpp` | `compiled` | 310 | `0de8366c8abf6012f4886799f96ae19936f22aaac4d5688c111c7db72b29c7c5` |
| [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Geometry.cpp` | `compiled` | 951 | `3e42a21b7cdd52b008fc2c00bf4777ddfc85ad43a811ec182604beb0b8a5554d` |
| [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Point.cpp` | `compiled` | 45 | `4582d6ea6f2071f3d8d06d90c100d10722f0942a63fd8e6e52687d31543f8a33` |
| [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Transform2D.cpp` | `compiled` | 226 | `fc1b48b8671367d3172df8c0e3b3271409431e633d8d304e48ad77bf2153c474` |
| [hatch](../sources/mod-hatch.md) | `nscad/src/hatch/HatchEngine.cpp` | `compiled` | 408 | `37d0e5fb5c1d7b4f6ce8306077c40579cb72c21d86e076c285a8491e09661db1` |
| [hatch](../sources/mod-hatch.md) | `nscad/src/hatch/HatchLoops.cpp` | `compiled` | 144 | `6ba105bf79efae246a0b88cf312c1ab7bb4b856b04158628e59210d9c5374a4f` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/angle_reduce.hpp` | `n/a` | 57 | `c7a266fec84bd113766fe5e124d5dfd18ab9d77ba0e0915b5e37e3001173b67e` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/arc_angle.hpp` | `n/a` | 56 | `4471eddf3e0855c25ee5eff646fdadc212d9fc2abb25ec61203841e27fd8de5e` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/ascii_utils.hpp` | `n/a` | 52 | `c07c412caae48c189fba513120595b98ae93a0775fcead54d9f6cfd209cf7850` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/attribute_ids.hpp` | `n/a` | 37 | `7d8b4226ee467a07f0df741d90508bc2cf847713e0ec6db9edafd297080e127e` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/attribute_persistence.hpp` | `n/a` | 55 | `c85e1db1760f85e373e933015d25904fcbeb4acb99189edd8a7facb9fb4bfeaa` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/block_resolve.hpp` | `n/a` | 67 | `55f766cc7c01ffb5df83ce6a81de8b56e25627054ac7023b47ee87d0810ee0d9` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/edit_guards.hpp` | `n/a` | 54 | `a75ba8cdd6773885612d6c984d1d87c81dc4460b02b605037e35ce6336d5d0e8` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/edit_internal.hpp` | `n/a` | 18 | `4d6d2cd7f02159d1aed7a72449aaa3ee65f326ab48169a6166423e9d19ca1aca` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/exact_crossing.hpp` | `n/a` | 344 | `adc49bcc45eea8f86015076e12954439ff681561916b09286f75da33d43c954d` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/exact_orient.hpp` | `n/a` | 153 | `73297e0b1497528b90959224ed4507c2f29e27ba6c7fd9884c3c30e6f2445565` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/json_dom.hpp` | `n/a` | 975 | `26affa92f5c3b218fd75d932d66203f1a9c9db7087c66af71afc5a23ee3789f2` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/layer_rules.hpp` | `n/a` | 44 | `7290fad30fbf2d5f318e6c75bcb19c331015db674b72ade82cd4aeb835d8f9b5` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/loop_width.hpp` | `n/a` | 69 | `e8188f168c6ba4ced61cb6c6c32ec0a666a79c36bd72e51cd4aedc2f1509a30c` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/name_checks.hpp` | `n/a` | 68 | `6d01c45ea30d430be39aa7a816cb4f85df45bf2ba630f65e664a4c9de5b71eac` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/offset_construction.hpp` | `n/a` | 50 | `fcfeb0a67e4aa4a778b16109b11c7e3dd69ba0dcd1af1c132e5d806ac16eb317` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/partial_bulge.hpp` | `n/a` | 23 | `bdece1675b75fd63fd8a806745ec99bf5c798feaadefb0fbcbf134c7698db9d0` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/persistence_entities.hpp` | `n/a` | 19 | `872d589e7c3a86e7f41fe054c6143cd615e9904ba642334ff9a9055b154f1a2e` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/polygon_boolean_internal.hpp` | `n/a` | 250 | `a48f3a5f773c831b8c3f6820c948df1eab4fca0be51bfffc37f28299171b0b84` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/polygon_internal.hpp` | `n/a` | 34 | `2f1816694ce4d5516abfbec28ced1d74ff18d63663cebe5b50bc05a21c1e2018` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/refint.hpp` | `n/a` | 290 | `29f07a81fea9dd781a438f12643ceb3b6337a70403a27152fdf39e6e20fc5edd` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/reserve.hpp` | `n/a` | 59 | `9e313e37a88bc3f0bfcb697dd4aea017ce6a85cff2be567c80263a10d4f5fa4d` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/semantic_check.hpp` | `n/a` | 159 | `c5fb9f1e6ba576c477552a86ac3be5efcf40100cb50879d16bc8f3167f0d1fca` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/semantic_persistence.hpp` | `n/a` | 282 | `dd8159090c29233162a6280d30ca99da3cb7bbd3cf04d038d0c862b3cf3792db` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/text_angle.hpp` | `n/a` | 46 | `92cd627111f3029ee7959667db340d720b6c2ea385e0699db4e310ce6af36cc6` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/tolerance.hpp` | `n/a` | 99 | `219915759d53e1ae608f1fed76616f497f72153e6868e7cf26137d65134c9e25` |
| [math](../sources/mod-math.md) | `nscad/src/math/Hypot.cpp` | `compiled` | 105 | `1f49405e5696de4547e3542ec3047351863149d224c804e2f2dddae9c2a1dbb4` |
| [math](../sources/mod-math.md) | `nscad/src/math/TrigArc.cpp` | `compiled` | 122 | `65d25ef99a05653fdac3cf825f2adac943406a0c7b49c046b3ac970c8bbc30a9` |
| [math](../sources/mod-math.md) | `nscad/src/math/TrigInverse.cpp` | `compiled` | 198 | `b8465d9da218a644a916a79a0ee5153bd3ac8a1f18382b84141c31dd1dfd5ad4` |
| [math](../sources/mod-math.md) | `nscad/src/math/TrigPayneHanek.hpp` | `n/a` | 231 | `07298a2761ab16321a2fcef3232fd7710081bef25dd433592c90372c66307d3f` |
| [math](../sources/mod-math.md) | `nscad/src/math/TrigReduce.hpp` | `n/a` | 166 | `d7759b8eba8912253ad163270974a2d9884053caba15ca58b8d914599952d3d3` |
| [math](../sources/mod-math.md) | `nscad/src/math/TrigSinCos.cpp` | `compiled` | 159 | `fab5e89cfc0e4aa72a2ed9a0f61de89a3dad1ebe591aa0720185154ed0a89705` |
| [math](../sources/mod-math.md) | `nscad/src/math/TrigTan.cpp` | `compiled` | 119 | `2f722ad2a50a47c2c689f5d2ce78c27f1fb98f6d96576cca1571de0f12b165f7` |
| [polygon](../sources/mod-polygon.md) | `nscad/src/polygon/OffsetRings.cpp` | `compiled` | 755 | `a5b8ca00f762555a79ce816a40e55db3126bf331ec4450374805f8fd1bcfa6a6` |
| [polygon](../sources/mod-polygon.md) | `nscad/src/polygon/OffsetRingsCheck.cpp` | `compiled` | 400 | `6950952b230a406fe45c82923991dad12cccf1d23208703c54ce7c039f0b84fc` |
| [polygon](../sources/mod-polygon.md) | `nscad/src/polygon/Polygon.cpp` | `compiled` | 192 | `bea181e8606f59407d81dda6b1c65e0d4ffcbf59dbbd2915a62a5bd002471663` |
| [polygon](../sources/mod-polygon.md) | `nscad/src/polygon/PolygonOffset.cpp` | `compiled` | 1001 | `3993494c01b9a591ee3b2ed24c603027e9b0871c00c418e451b474ea538091cb` |
| [polygon](../sources/mod-polygon.md) | `nscad/src/polygon/PolygonSlice.cpp` | `compiled` | 124 | `b76420d609be640a53f578040631a79a28fce8f67dc350534de5973878005d58` |
| [polygon](../sources/mod-polygon.md) | `nscad/src/polygon/PolygonValidate.cpp` | `compiled` | 255 | `5096fb37f353869b2680d810fd0bad07f5ece82699b1171577bfe50adad9a5ce` |
| [polygon](../sources/mod-polygon.md) | `nscad/src/polygon/Region.cpp` | `compiled` | 237 | `dd0330656419170a09a336a23ce579c77617055ec6c8c3474a8bb036a2343cf8` |
| [polygon](../sources/mod-polygon.md) | `nscad/src/polygon/Simplify.cpp` | `compiled` | 187 | `61db180208f42d027fd440ebf0cf6a09368c09da1d7ebf3d3392312ef687c8ba` |
| [selection](../sources/mod-selection.md) | `nscad/src/selection/Selection.cpp` | `compiled` | 800 | `9d03c80ef74e01ca1fa94ea615a953a72347f27b4372fb45df8a79e541496098` |
| [selection](../sources/mod-selection.md) | `nscad/src/selection/SpatialIndex.cpp` | `compiled` | 589 | `c86023c1e0a8bce4d5a99ed51b9195c3407b8b8cd62d317dbd11191f693e6a7b` |
| [snap](../sources/mod-snap.md) | `nscad/src/snap/SnapEngine.cpp` | `compiled` | 729 | `ac5f411c192b9f7cad9db8556fa6afdf31038a21bca4a869c9f5e6a804729048` |
| [tables](../sources/mod-tables.md) | `nscad/src/tables/StyleTables.cpp` | `compiled` | 268 | `a11ff8bb1a328579b108378183c95c7d3b463327bdc738e49d8e6e73a072c40e` |
| [text](../sources/mod-text.md) | `nscad/src/text/Leader.cpp` | `compiled` | 88 | `8acf5cf48e59ae1a639ae62f602c3dc192aa15fc04dfef202ae53f5319612e22` |
| [text](../sources/mod-text.md) | `nscad/src/text/MText.cpp` | `compiled` | 187 | `c8749f0680f73ba840222a446ad700452d00f2c67d0d21a4fc963be51ec20b73` |
| [undo](../sources/mod-undo.md) | `nscad/src/undo/Transaction.cpp` | `compiled` | 445 | `0e86183ff9285f2e09b94f6f673142459bec6915ca8e50e606ac65e3381fdbcc` |
| [undo](../sources/mod-undo.md) | `nscad/src/undo/Undo.cpp` | `compiled` | 667 | `fe3073fe136614715c0a33439ebc4af46c4b1bbafd8b5db4ad302ff55a83fd79` |
