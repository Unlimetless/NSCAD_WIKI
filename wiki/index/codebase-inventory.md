---
type: index
title: "Codebase Inventory (nscad/)"
description: "nscad/ dosya envanteri, satır sayıları, SHA-256 özetleri ve derlenme durumları."
resource: "nscad/"
tags: [index, inventory, nscad]
authored_by: "build_index.py"
created: "2026-12-13"
updated: "2026-12-13"
source_commit: "0730f1e"
human_approved: false
---

# Kod Tabanı Envanteri (`nscad/`)

Üst dizin: [Ana İndeks](../../index.md) | Genel Bakış: [overview.md](../../overview.md) | Commit: `0730f1e` (`2026-12-13`)

## Özet Metrikler

| Ölçüm | Değer |
|---|---|
| Toplam dosya (`nscad/`) | 366 |
| `include/` (Public Headers) | 28 |
| `src/` (Implementation) | 74 |
| `tests/` | 232 |
| `tools/` | 18 |
| Çekirdek Satır Sayısı (`include` + `src`) | 28581 |
| Test Satır Sayısı (`tests/`) | 53048 |
| Derlenen `.cpp` (`compiled`) | 271 |
| Yapılandırma dışı `.cpp` (`disabled_by_option`) | 1 |
| Derleme dışı `.cpp` (`uncompiled`) | 8 |

## Modül Özeti

| Modül | Kaynak Kartı | Header | Impl | Çekirdek LOC | Açıklama |
|---|---|---|---|---|---|
| `block` | [mod-block](../sources/mod-block.md) | 1 | 4 | 1246 | Blok tanımları, hiyerarşik çözümleme (`BlockResolve`), dönüşüm ve öznitelikler. |
| `boolean` | [mod-boolean](../sources/mod-boolean.md) | 1 | 1 | 1974 | Düzlemsel düzenleme (planar arrangement) üzerinde `Union`, `Intersection`, `Difference` ve `Xor`. |
| `constraint` | [mod-constraint](../sources/mod-constraint.md) | 1 | 1 | 681 | Kapalı form (closed-form) 2B geometrik kısıt çözücü. |
| `database` | [mod-database](../sources/mod-database.md) | 3 | 6 | 3620 | Ana veritabanı CRUD, katman kuralları, çizim sırası, doğrulama ve semantik alanlar. |
| `dimension` | [mod-dimension](../sources/mod-dimension.md) | 1 | 1 | 1189 | Hizalı, yarıçap, çap, açısal ve ordinat ölçülendirme geometrisi. |
| `edit` | [mod-edit](../sources/mod-edit.md) | 1 | 4 | 2259 | `Line`/`Polyline`/`Arc`/`Circle` üzerinde Trim, Extend, Offset, Fillet, Chamfer ve Grip. |
| `format` | [mod-format](../sources/mod-format.md) | 1 | 3 | 2112 | Akışlı `.nscad` JSON kaydetme/yükleme ve şema doğrulama. |
| `geometry` | [mod-geometry](../sources/mod-geometry.md) | 2 | 5 | 2143 | `Point2D`, `Bounds2D`, analitik geometri yardımcıları, `KernelError` ve `Transform2D`. |
| `hatch` | [mod-hatch](../sources/mod-hatch.md) | 1 | 2 | 719 | Tarama sınır döngüleri ve tarama çizgisi (scanline) dolgu üretimi. |
| `internal` | [mod-internal](../sources/mod-internal.md) | 0 | 24 | 3263 | Shewchuk `exact_orient`/`exact_crossing`, ölçekli toleranslar, `angle_reduce` ve iç yardımcılar. |
| `math` | [mod-math](../sources/mod-math.md) | 1 | 7 | 1188 | Platformdan bağımsız, `<= 1 ULP` deterministik trigonometri ve `hypot` motoru. |
| `policy` | [mod-policy](../sources/mod-policy.md) | 2 | 0 | 296 | Merkezi sayısal tolerans sözleşmesi (`policy.hpp`) ve `kernel.h` şemsiye başlığı. |
| `polygon` | [mod-polygon](../sources/mod-polygon.md) | 5 | 8 | 3441 | `Polygon2D` ölçüm/doğrulama, tek/çoklu halka offset, kesme, `Region` ve `Simplify`. |
| `selection` | [mod-selection](../sources/mod-selection.md) | 2 | 2 | 1552 | Seçim kümeleri, toplu dönüşümler ve Guttman kuadratik R-Tree indeksi. |
| `snap` | [mod-snap](../sources/mod-snap.md) | 1 | 1 | 848 | Nesne yakalama (`SnapEngine`), dik/polar/grid ve kesişim çift limiti. |
| `tables` | [mod-tables](../sources/mod-tables.md) | 1 | 1 | 302 | Çizgi tipleri, metin stilleri ve ölçülendirme stilleri sembol tabloları. |
| `text` | [mod-text](../sources/mod-text.md) | 2 | 2 | 285 | Ok/çizgi/not (`Leader`) ve çok satırlı metin sarmalama (`MText`). |
| `undo` | [mod-undo](../sources/mod-undo.md) | 2 | 2 | 1463 | Ters-delta işlem günlüğü ve sınırlı geri alma yığını (`UndoStack`). |

## Derlenmeyen veya Yapılandırma Dışı `.cpp` Dosyaları

| Durum | Dosya | Açıklama |
|---|---|---|
| `uncompiled` | `nscad/tests/fixtures/tolerance_literals/clean/x.cpp` | Ana CMake hedeflerine dahil değil (fixture / install consumer) |
| `uncompiled` | `nscad/tests/fixtures/tolerance_literals/dotted_mantissa/x.cpp` | Ana CMake hedeflerine dahil değil (fixture / install consumer) |
| `uncompiled` | `nscad/tests/fixtures/tolerance_literals/hex_float/x.cpp` | Ana CMake hedeflerine dahil değil (fixture / install consumer) |
| `uncompiled` | `nscad/tests/fixtures/tolerance_literals/large_exponent/x.cpp` | Ana CMake hedeflerine dahil değil (fixture / install consumer) |
| `uncompiled` | `nscad/tests/fixtures/tolerance_literals/positive_exponent/x.cpp` | Ana CMake hedeflerine dahil değil (fixture / install consumer) |
| `uncompiled` | `nscad/tests/fixtures/tolerance_literals/small_decimal/x.cpp` | Ana CMake hedeflerine dahil değil (fixture / install consumer) |
| `uncompiled` | `nscad/tests/fixtures/tolerance_literals/upper_e/x.cpp` | Ana CMake hedeflerine dahil değil (fixture / install consumer) |
| `disabled_by_option` | `nscad/tests/fuzz/fuzz_json.cpp` | NSCAD_BUILD_LIBFUZZER=OFF |
| `uncompiled` | `nscad/tests/install_consumer/main.cpp` | Ana CMake hedeflerine dahil değil (fixture / install consumer) |

## Tüm Çekirdek Dosyaları (`include/` ve `src/`)

| Modül | Dosya Yolu | Durum | Satır | SHA-256 |
|---|---|---|---|---|
| [policy](../sources/mod-policy.md) | `nscad/include/kernel.h` | `n/a` | 46 | `ec02f02ed28405a0aa3d5fabf9798491de40caad714743a934e2fcf165800030` |
| [block](../sources/mod-block.md) | `nscad/include/nscad/attribute.hpp` | `n/a` | 75 | `491306ed9f1ccbdc6ad08eff723fc6331995afb687383bc8754d2fd89be6c2e0` |
| [constraint](../sources/mod-constraint.md) | `nscad/include/nscad/constraint.hpp` | `n/a` | 115 | `479c5b06d61f4666d1ca4668d540fb0ed498adca21d43df98a9a26f32a0c0e1a` |
| [database](../sources/mod-database.md) | `nscad/include/nscad/database.hpp` | `n/a` | 960 | `f5aa2f85d92d37351f73e3d3b8b6ff7c73872d4c2a19ecb7761f1ae80fc8c617` |
| [dimension](../sources/mod-dimension.md) | `nscad/include/nscad/dimensions.hpp` | `n/a` | 214 | `094e49d5cbb15626359a8262e9ed6daca0ea5be2b14a4006a472b638bde47cb5` |
| [database](../sources/mod-database.md) | `nscad/include/nscad/entities.hpp` | `n/a` | 563 | `b409b7c98d9d2e80f91b26227820beb35afd3ac1cc4960903a2be3fa22687ccc` |
| [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/geometry.hpp` | `n/a` | 593 | `e6f1870930c572aff2a0d85b35790205a8dadb786e4ebb0b8c9f48bdb7e05a8b` |
| [edit](../sources/mod-edit.md) | `nscad/include/nscad/grip.hpp` | `n/a` | 83 | `3ac8f4e22b62668907b90d7583003d4a05b9a47bc05004e8303c2b5244d62284` |
| [hatch](../sources/mod-hatch.md) | `nscad/include/nscad/hatch.hpp` | `n/a` | 164 | `b626fc0497fb34fd3c77b7512fdc3dd69ea021f252a95056d9caac4c25ab07f6` |
| [text](../sources/mod-text.md) | `nscad/include/nscad/leader.hpp` | `n/a` | 22 | `5ff9686bc818e0c691dc103f5cad13cbc1d096887d244feec459bf7f8c92736a` |
| [math](../sources/mod-math.md) | `nscad/include/nscad/math.hpp` | `n/a` | 88 | `9c09470e5dff6e0848fa885397bfde6a9d50e58ccf5cbe368cb796ce7869e1e9` |
| [text](../sources/mod-text.md) | `nscad/include/nscad/mtext.hpp` | `n/a` | 27 | `444ca212dea6137717248e4e445bf65c877b37facaa0901be440edbca1d52f3c` |
| [polygon](../sources/mod-polygon.md) | `nscad/include/nscad/offset_rings.hpp` | `n/a` | 74 | `bbafe8bb84411d962418a63d229be2e25ba49f1060cd58b974b4463a7d1deca2` |
| [format](../sources/mod-format.md) | `nscad/include/nscad/persistence.hpp` | `n/a` | 151 | `dd291e56ef95f4ea712fe02bfc8559730053da665f558824cf60624bf6df4a11` |
| [policy](../sources/mod-policy.md) | `nscad/include/nscad/policy.hpp` | `n/a` | 250 | `19be26ba9f9828f81f01e4efb18afbda892f3b22320ea69b8f352b696077c7a9` |
| [boolean](../sources/mod-boolean.md) | `nscad/include/nscad/polygon_boolean.hpp` | `n/a` | 89 | `1a7bb1d99c8ef45f7bf6696b1bcf945b1b082522523f7c11726deb61ec6adc4c` |
| [polygon](../sources/mod-polygon.md) | `nscad/include/nscad/polygon_offset.hpp` | `n/a` | 63 | `d4748e921be5dac406c654bc8438d5e9708ba01bd2aa8bcebf1d2732a991836b` |
| [polygon](../sources/mod-polygon.md) | `nscad/include/nscad/polygon_slice.hpp` | `n/a` | 15 | `c43eacdbc07e5ba7a258c63a86afeb9cd1601203b86b379609fa1b678354cd2d` |
| [polygon](../sources/mod-polygon.md) | `nscad/include/nscad/region.hpp` | `n/a` | 85 | `5a97095227129fa6e5db251c8edc833de51b19ea02137d6caa2d5b2ac34c9825` |
| [selection](../sources/mod-selection.md) | `nscad/include/nscad/selection.hpp` | `n/a` | 81 | `ef209960baae7e0b2c503a3d0bcf68dd24feb0da1e32983de878a473bc03a293` |
| [database](../sources/mod-database.md) | `nscad/include/nscad/semantic.hpp` | `n/a` | 52 | `21eee61272e30651e7dcd6325c45d60f1ddd16dcafce2e659d9be5a72e722598` |
| [polygon](../sources/mod-polygon.md) | `nscad/include/nscad/simplify.hpp` | `n/a` | 69 | `7c424662964b3d02fcae7f2866884324d5b248c1e89a975dd1d9f070bdb27f74` |
| [snap](../sources/mod-snap.md) | `nscad/include/nscad/snap_engine.hpp` | `n/a` | 151 | `7122628247e4dd01ba10154b06fbbc7ada6ccd185ad454f29f8d906d35288216` |
| [selection](../sources/mod-selection.md) | `nscad/include/nscad/spatial_index.hpp` | `n/a` | 83 | `ba8216e1da0648e749084ac9b8a64ccac2c3544533e35730bc8bd31464fc3bb2` |
| [tables](../sources/mod-tables.md) | `nscad/include/nscad/styles.hpp` | `n/a` | 35 | `6d2e6fd7d0bd205180c45e3a1e746caeaf4c51187cec7e5155858b6f92db114b` |
| [undo](../sources/mod-undo.md) | `nscad/include/nscad/transaction.hpp` | `n/a` | 125 | `40f5de80a5427bfca1a3e7456df6a41f8345869a98f9ca7c5285c94f8f941672` |
| [geometry](../sources/mod-geometry.md) | `nscad/include/nscad/transform2d.hpp` | `n/a` | 189 | `5c5371aea2f1e279625942e0ff8debbac3f9691669830aed5ac6840c3e890eb3` |
| [undo](../sources/mod-undo.md) | `nscad/include/nscad/undo_stack.hpp` | `n/a` | 227 | `0d8ad5d815b7ebf7f575a06b0094ae718df3ccbe1c48c4af44477cdc73d378a4` |
| [block](../sources/mod-block.md) | `nscad/src/block/Attribute.cpp` | `compiled` | 240 | `fda6ea63160f303fd6219269bd378f97519f753664ce402e8fee72ed15ea3e28` |
| [block](../sources/mod-block.md) | `nscad/src/block/BlockApi.cpp` | `compiled` | 410 | `a1847b8e19447ab48f96df4b2d80977cffed7ef6f4af4713fe674cb66111b601` |
| [block](../sources/mod-block.md) | `nscad/src/block/BlockMath.cpp` | `compiled` | 306 | `90a83d950c6fe8ae6209d30a2f41d6649d3ee8f4995de39d41db1a9120b676ba` |
| [block](../sources/mod-block.md) | `nscad/src/block/BlockResolve.cpp` | `compiled` | 215 | `62037d30bb98ba088031d0d72190066f5b2f6559fadb3f0bc4d24c98da057349` |
| [boolean](../sources/mod-boolean.md) | `nscad/src/boolean/PolygonBoolean.cpp` | `compiled` | 1885 | `db23e8e647dc4a398dcc95b46502cad9f6d82b2b86a5cdb3af419bffce41bb0d` |
| [constraint](../sources/mod-constraint.md) | `nscad/src/constraint/Constraint.cpp` | `compiled` | 566 | `42c9a3a6c0dde7ac1207f9e57c04dc5d3c67452986a61a6e7a89c067818d3053` |
| [database](../sources/mod-database.md) | `nscad/src/database/CadDatabase.cpp` | `compiled` | 434 | `69336fcdc1420d35e229322e1d3790f3459cc893503550cec552604b4b9b0628` |
| [database](../sources/mod-database.md) | `nscad/src/database/DatabaseBounds.cpp` | `compiled` | 72 | `88b8b2ccf595da0d0ecdb01fb3604ae4b0618c035441e080cfbb7d5cb03236ef` |
| [database](../sources/mod-database.md) | `nscad/src/database/DatabaseCrud.cpp` | `compiled` | 320 | `8024ad5191360beef2c800c7fb4b61bd690a2ef329224b72454164a42be31030` |
| [database](../sources/mod-database.md) | `nscad/src/database/DatabaseDrawOrder.cpp` | `compiled` | 149 | `c3bdebb84fc1e87f4bfc2c238d0db4457d8e96e993c89d80674e721c22905edb` |
| [database](../sources/mod-database.md) | `nscad/src/database/DatabaseLayers.cpp` | `compiled` | 285 | `82bea4afd907ac69940592b6443afd577fe8bc8f1ce0b363c7280bb82c5ee603` |
| [database](../sources/mod-database.md) | `nscad/src/database/DatabaseValidation.cpp` | `compiled` | 785 | `9edb05991c34f8b0ec62e558c4aac41d4972b42935cc8f2f88b8147f3ba646a8` |
| [dimension](../sources/mod-dimension.md) | `nscad/src/dimension/Dimension.cpp` | `compiled` | 975 | `d0bf16ad6e62f1f1f71321debc39aa51b768de9ec0a7044366c79aa6052a18ca` |
| [edit](../sources/mod-edit.md) | `nscad/src/edit/EditFillet.cpp` | `compiled` | 236 | `bab700b9bfb7f63df3d760adf346e8b98cfa962b2237e9e442534386cae7e5c2` |
| [edit](../sources/mod-edit.md) | `nscad/src/edit/EditOffset.cpp` | `compiled` | 396 | `dadf9e54c2fb79cc9b65f79b0985aff94bd6092fba876e4891b1767fcd84b25a` |
| [edit](../sources/mod-edit.md) | `nscad/src/edit/EditTrim.cpp` | `compiled` | 1003 | `9e0a6e328cc6c5b63852778a4bdcc2276fdec3a803d60b1694527bf63a8ac4d7` |
| [edit](../sources/mod-edit.md) | `nscad/src/edit/Grip.cpp` | `compiled` | 541 | `770d8cef77e175c23f35d676a9805e8437f3d20ad887ef1e7c4d0e6540c92834` |
| [format](../sources/mod-format.md) | `nscad/src/format/AttributePersistence.cpp` | `compiled` | 205 | `959898175198eabbf9147e1ed38bf5c83dd4bd65b5ea7dcb2204679b763720c8` |
| [format](../sources/mod-format.md) | `nscad/src/format/Persistence.cpp` | `compiled` | 1139 | `5064d63e330ad97e758a026283b55acbf1b3514e40ca6f63f430d461ffd9b02f` |
| [format](../sources/mod-format.md) | `nscad/src/format/PersistenceEntity.cpp` | `compiled` | 617 | `27294f23739a6a5adb5c67985506d5994fbddb292b5bf891f75f03f7cd5bb766` |
| [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Bounds.cpp` | `compiled` | 92 | `7e76c8d2b749e816222648e6e3d46b1a4512b332ca4ddb420574a400d7631fc5` |
| [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Entity.cpp` | `compiled` | 310 | `7c12509a737d774e168ae4a2540bd1f08156c2fa7be8e99db6176e00cc500295` |
| [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Geometry.cpp` | `compiled` | 686 | `31bf7ee2f0223d6516123c2c31a9009afea28945ea6c4d78b73853903bbfb6a0` |
| [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Point.cpp` | `compiled` | 45 | `fc23a2bd8c667eb4f5cef745476790f8bbd91b2613c16870d3a72d9813ebc83b` |
| [geometry](../sources/mod-geometry.md) | `nscad/src/geometry/Transform2D.cpp` | `compiled` | 228 | `7be1b6718c42bbae859871a2ca5f823753d978daf9c72048e9218939f97858aa` |
| [hatch](../sources/mod-hatch.md) | `nscad/src/hatch/HatchEngine.cpp` | `compiled` | 411 | `b529a2e3e3dd46de5b353ca04061f106de872f4db75e47f8aad4840dbe8a1894` |
| [hatch](../sources/mod-hatch.md) | `nscad/src/hatch/HatchLoops.cpp` | `compiled` | 144 | `94dbd81b56684662cd01669317f767b0263a606a00953623de44b55d5c2b69a3` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/angle_reduce.hpp` | `n/a` | 57 | `c7a266fec84bd113766fe5e124d5dfd18ab9d77ba0e0915b5e37e3001173b67e` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/ascii_utils.hpp` | `n/a` | 52 | `c07c412caae48c189fba513120595b98ae93a0775fcead54d9f6cfd209cf7850` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/attribute_ids.hpp` | `n/a` | 37 | `7d8b4226ee467a07f0df741d90508bc2cf847713e0ec6db9edafd297080e127e` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/attribute_persistence.hpp` | `n/a` | 55 | `c85e1db1760f85e373e933015d25904fcbeb4acb99189edd8a7facb9fb4bfeaa` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/block_resolve.hpp` | `n/a` | 68 | `adf7b6af2be1bb3173773d6a5ed78643662b597b2bf7805d60fb6c89877cf8f4` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/edit_guards.hpp` | `n/a` | 54 | `e8a151733d93cd733df52eaea5a1c28d7e94ff2a630f4ae98d4e232ef2cf34dd` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/edit_internal.hpp` | `n/a` | 18 | `4d6d2cd7f02159d1aed7a72449aaa3ee65f326ab48169a6166423e9d19ca1aca` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/exact_crossing.hpp` | `n/a` | 344 | `adc49bcc45eea8f86015076e12954439ff681561916b09286f75da33d43c954d` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/exact_orient.hpp` | `n/a` | 153 | `1ae207832af432312433ad9fe4137b70c294ee9ca259193a4e709b8d9ecb1b0e` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/json_dom.hpp` | `n/a` | 974 | `48b12806ead709ba48348ba18c95baa6db2e69bf4f416dee1d26211f90ad3536` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/layer_rules.hpp` | `n/a` | 44 | `7290fad30fbf2d5f318e6c75bcb19c331015db674b72ade82cd4aeb835d8f9b5` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/loop_width.hpp` | `n/a` | 69 | `b09e7bff77f44e0d9e83e9dcec6aa4265d7d009b840900596ce812d4f39a73aa` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/name_checks.hpp` | `n/a` | 68 | `6d01c45ea30d430be39aa7a816cb4f85df45bf2ba630f65e664a4c9de5b71eac` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/offset_construction.hpp` | `n/a` | 50 | `fcfeb0a67e4aa4a778b16109b11c7e3dd69ba0dcd1af1c132e5d806ac16eb317` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/partial_bulge.hpp` | `n/a` | 23 | `bdece1675b75fd63fd8a806745ec99bf5c798feaadefb0fbcbf134c7698db9d0` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/persistence_entities.hpp` | `n/a` | 19 | `872d589e7c3a86e7f41fe054c6143cd615e9904ba642334ff9a9055b154f1a2e` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/polygon_boolean_internal.hpp` | `n/a` | 251 | `7242e57c9c4b542f2f4928ccfa4425dc21d8e44e28e3c3b926ba9ce7b5d4d9c7` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/polygon_internal.hpp` | `n/a` | 31 | `b1e98078aa1ee559d312abe0b0bc60637338c9c041458a0338f356db5ab9cf46` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/refint.hpp` | `n/a` | 289 | `6864a7abd8bbd77bd31e16aa135c9c7fc451eb5dbf5a71fe1370a2a42259451a` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/reserve.hpp` | `n/a` | 59 | `9e313e37a88bc3f0bfcb697dd4aea017ce6a85cff2be567c80263a10d4f5fa4d` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/semantic_check.hpp` | `n/a` | 158 | `8c2c15e2cf61a71351c11a4a7dd3fff3547691a233f0d3105f21f0a91d956d7d` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/semantic_persistence.hpp` | `n/a` | 282 | `b885079a6b5b7cb73ba60a523f0f4077109bbf5e41210a53e6768d908b0cb9db` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/text_angle.hpp` | `n/a` | 44 | `fb351da6c7eb251ef6aae72b23fa380be9f6cd6a757b9c5874cb3e71a0a46eb2` |
| [internal](../sources/mod-internal.md) | `nscad/src/internal/tolerance.hpp` | `n/a` | 64 | `0c39208b12853407e8c5f78d118193c811d21bea1458510546bc268399e7ba4f` |
| [math](../sources/mod-math.md) | `nscad/src/math/Hypot.cpp` | `compiled` | 105 | `1f49405e5696de4547e3542ec3047351863149d224c804e2f2dddae9c2a1dbb4` |
| [math](../sources/mod-math.md) | `nscad/src/math/TrigArc.cpp` | `compiled` | 122 | `65d25ef99a05653fdac3cf825f2adac943406a0c7b49c046b3ac970c8bbc30a9` |
| [math](../sources/mod-math.md) | `nscad/src/math/TrigInverse.cpp` | `compiled` | 198 | `b8465d9da218a644a916a79a0ee5153bd3ac8a1f18382b84141c31dd1dfd5ad4` |
| [math](../sources/mod-math.md) | `nscad/src/math/TrigPayneHanek.hpp` | `n/a` | 231 | `07298a2761ab16321a2fcef3232fd7710081bef25dd433592c90372c66307d3f` |
| [math](../sources/mod-math.md) | `nscad/src/math/TrigReduce.hpp` | `n/a` | 166 | `d7759b8eba8912253ad163270974a2d9884053caba15ca58b8d914599952d3d3` |
| [math](../sources/mod-math.md) | `nscad/src/math/TrigSinCos.cpp` | `compiled` | 159 | `fab5e89cfc0e4aa72a2ed9a0f61de89a3dad1ebe591aa0720185154ed0a89705` |
| [math](../sources/mod-math.md) | `nscad/src/math/TrigTan.cpp` | `compiled` | 119 | `2f722ad2a50a47c2c689f5d2ce78c27f1fb98f6d96576cca1571de0f12b165f7` |
| [polygon](../sources/mod-polygon.md) | `nscad/src/polygon/OffsetRings.cpp` | `compiled` | 755 | `6089d482b8f8f64231d64ed5672339d2e1e80291e10f9aa3ade5a00bf329f46b` |
| [polygon](../sources/mod-polygon.md) | `nscad/src/polygon/OffsetRingsCheck.cpp` | `compiled` | 400 | `04b0dbdb9f0dc779d52ef10809fedc5219c84eb5de1ac53a4168d7887d56d904` |
| [polygon](../sources/mod-polygon.md) | `nscad/src/polygon/Polygon.cpp` | `compiled` | 182 | `22b0eea6b2b47d5bae146cd59f55311b9e63b6c3df9663b263e95e5f3f695901` |
| [polygon](../sources/mod-polygon.md) | `nscad/src/polygon/PolygonOffset.cpp` | `compiled` | 1000 | `111e35ca02e5440e51e8f38e333034c4a751442fe00c86b9c3f399b0b774abe9` |
| [polygon](../sources/mod-polygon.md) | `nscad/src/polygon/PolygonSlice.cpp` | `compiled` | 117 | `b3f584e48f251fab69ad12273b30d639c0e11a83ea97165d39392e00a7d17188` |
| [polygon](../sources/mod-polygon.md) | `nscad/src/polygon/PolygonValidate.cpp` | `compiled` | 254 | `9fc48e54c0ad5b412a55d07676a54f0a81fa8e4b08ff4d5b1fe2e40e612b9595` |
| [polygon](../sources/mod-polygon.md) | `nscad/src/polygon/Region.cpp` | `compiled` | 240 | `251d0cebaac80d02bb708b0e5e688270e75750999f1332dc7df7292be5991ba3` |
| [polygon](../sources/mod-polygon.md) | `nscad/src/polygon/Simplify.cpp` | `compiled` | 187 | `61db180208f42d027fd440ebf0cf6a09368c09da1d7ebf3d3392312ef687c8ba` |
| [selection](../sources/mod-selection.md) | `nscad/src/selection/Selection.cpp` | `compiled` | 802 | `793a04b92cf58e9ecb18d871e757cc98ccbb5ceae362b65c9b28c50844b4107f` |
| [selection](../sources/mod-selection.md) | `nscad/src/selection/SpatialIndex.cpp` | `compiled` | 586 | `a34b0c65f5318a779ebc2b2d56f53fd6be4163d41e539b46493e599efe11179b` |
| [snap](../sources/mod-snap.md) | `nscad/src/snap/SnapEngine.cpp` | `compiled` | 697 | `d04e0b48015690279ebe1c12ee95ec1a1a75cc82ecc0ce744f447142e806026f` |
| [tables](../sources/mod-tables.md) | `nscad/src/tables/StyleTables.cpp` | `compiled` | 267 | `fc0a1942652c81a40444d451991d03ad04510c50cdcf2e50626b1a6c4bdd9859` |
| [text](../sources/mod-text.md) | `nscad/src/text/Leader.cpp` | `compiled` | 88 | `144bfe821b30be7e2e5e1f01db65f4f367bcf8bd0775a75ec3cff9f2390b02c8` |
| [text](../sources/mod-text.md) | `nscad/src/text/MText.cpp` | `compiled` | 148 | `0a40396a7812640a0d178e9d40c6cccabffcf390c8cba8a21bb6f59e0054b6d7` |
| [undo](../sources/mod-undo.md) | `nscad/src/undo/Transaction.cpp` | `compiled` | 445 | `0e86183ff9285f2e09b94f6f673142459bec6915ca8e50e606ac65e3381fdbcc` |
| [undo](../sources/mod-undo.md) | `nscad/src/undo/Undo.cpp` | `compiled` | 666 | `daef3aa6f80f4b18741d2e4a3a5f754f19403258d14f2f0f8b0092e4df53c3a2` |
