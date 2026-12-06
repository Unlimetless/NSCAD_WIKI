#include "test_framework.h"
#include "kernel.h"

using namespace nscad::kernel;

TEST_CASE(LoadStandardLayers_Idempotent) {
    CadDatabase db;
    std::vector<CadLayer> catalog = {
        {"G-TTLB-FRAME", 0xFFFFFF, 0.70, "CONTINUOUS", true, false},
        {"C-PROP",       0xFF0000, 0.70, "PHANTOM",    true, false},
    };
    std::size_t added1 = db.load_standard_layers(catalog);
    std::size_t added2 = db.load_standard_layers(catalog);
    ASSERT_EQ(added1, std::size_t{2});  // Both added to generic kernel (which starts only with Layer "0")
    ASSERT_EQ(added2, std::size_t{0});  // idempotent: both already present
    // 1 default ("0") + 2 standard = 3 total layers
    ASSERT_EQ(db.layers().size(), std::size_t{3});
    return true;
}

TEST_CASE(LoadStandardLayers_RefusesEmptyAndControlChars) {
    // All or nothing: one bad entry refuses the whole list, so the
    // valid OK_NAME entry is not added either (it used to be added while the
    // bad entries were skipped silently).
    CadDatabase db;
    std::vector<CadLayer> catalog = {
        {"",            0xFFFFFF, 0.25, "CONTINUOUS", true, false},  // empty
        {"BAD\nNAME",   0xFFFFFF, 0.25, "CONTINUOUS", true, false},  // \n
        {"BAD\rNAME",   0xFFFFFF, 0.25, "CONTINUOUS", true, false},  // \r
        {"BAD\tNAME",   0xFFFFFF, 0.25, "CONTINUOUS", true, false},  // \t
        {"OK_NAME",     0xFFFFFF, 0.25, "CONTINUOUS", true, false},
    };
    std::size_t added = db.load_standard_layers(catalog);
    ASSERT_EQ(added, std::size_t{0});
    // The first bad entry (the empty name) decides the error code.
    ASSERT_EQ(db.last_error(), KernelError::EmptyLayerName);
    ASSERT_EQ(db.layers().size(), std::size_t{1});
    ASSERT_TRUE(db.get_layer("OK_NAME") == nullptr);
    ASSERT_TRUE(db.get_layer("") == nullptr);
    ASSERT_TRUE(db.get_layer("BAD\nNAME") == nullptr);
    return true;
}

TEST_CASE(LoadStandardLayers_KeepsExisting) {
    // A catalog adds only the layers that are missing. The user's
    // white OUTLN stays white when the catalog says OUTLN red, and the
    // return value counts only the added PROFILE.
    CadDatabase db;
    ASSERT_TRUE(db.add_layer({"OUTLN", 0xFFFFFF, 0.50, "CONTINUOUS", true, false}));
    ASSERT_TRUE(db.begin_transaction());
    const std::vector<CadLayer> catalog = {
        {"OUTLN",   0xFF0000, 0.70, "DASHED",     true, false},
        {"PROFILE", 0x00FF00, 0.25, "CONTINUOUS", true, false},
    };
    ASSERT_EQ(db.load_standard_layers(catalog), std::size_t{1});
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_TRUE(db.commit_transaction());
    const auto* segment = db.get_layer("OUTLN");
    ASSERT_TRUE(segment != nullptr);
    ASSERT_EQ(segment->color_rgb, 0xFFFFFFu);
    ASSERT_NEAR(segment->line_weight, 0.50, 1e-6);
    ASSERT_EQ(segment->line_type, "CONTINUOUS");
    ASSERT_TRUE(db.get_layer("PROFILE") != nullptr);
    // No duplicate: still a single OUTLN entry.
    std::size_t count = 0;
    for (const auto& l : db.layers()) {
        if (l.name == "OUTLN") ++count;
    }
    ASSERT_EQ(count, std::size_t{1});
    ASSERT_EQ(db.layers().size(), std::size_t{3});
    return true;
}

TEST_CASE(LoadStandardLayers_PreservesDefaults) {
    CadDatabase db;
    db.load_standard_layers({
        {"G-TTLB-FRAME", 0xFFFFFF, 0.70, "CONTINUOUS", true, false},
    });
    // System default Layer "0" must still exist with its original constructor values.
    ASSERT_TRUE(db.get_layer(LAYER_DEFAULT) != nullptr);
    const auto* def = db.get_layer(LAYER_DEFAULT);
    ASSERT_EQ(def->color_rgb, 0xFFFFFFu);
    ASSERT_NEAR(def->line_weight, 0.25, 1e-6);
    ASSERT_EQ(def->line_type, "CONTINUOUS");
    return true;
}

TEST_CASE(LoadStandardLayers_ResolveColorWorks) {
    CadDatabase db;
    db.load_standard_layers({
        {"G-TTLB-FRAME", 0xFFFFFF, 0.70, "CONTINUOUS", true, false},
    });
    CadEntity e;
    e.become(EntityType::Line);
    e.layer = "G-TTLB-FRAME";
    e.color_rgb = COLOR_BYLAYER;
    e.line_weight = LINEWEIGHT_BYLAYER;
    ASSERT_EQ(db.resolve_color(e), 0xFFFFFFu);
    ASSERT_NEAR(db.resolve_line_weight(e), 0.70, 1e-6);
    ASSERT_EQ(db.resolve_line_type(e), "CONTINUOUS");
    return true;
}

TEST_CASE(LayerTable_CaseInsensitiveLookup) {
    CadDatabase db;
    CadLayer lyr = {"OUTLINE", 0xFF0000, 0.50, "CONTINUOUS", true, false};
    db.add_layer(lyr);

    ASSERT_TRUE(db.get_layer("OUTLINE") != nullptr);
    ASSERT_TRUE(db.get_layer("outline") != nullptr);
    ASSERT_TRUE(db.get_layer("Outline") != nullptr);

    // Overwrite with different case should update, not duplicate
    CadLayer lyr_lower = {"outline", 0x00FF00, 0.70, "CONTINUOUS", true, false};
    db.add_layer(lyr_lower);
    const auto* retrieved = db.get_layer("outline");
    ASSERT_TRUE(retrieved != nullptr);
    ASSERT_EQ(retrieved->color_rgb, 0x00FF00u);

    return true;
}

TEST_CASE(Layer_Freeze_SelectableFalse) {
    CadDatabase db;
    CadLayer lyr;
    lyr.name = "DET_01";
    db.add_layer(lyr);

    const uint64_t id = db.add_line({0.0, 0.0}, {10.0, 10.0}, "DET_01");
    ASSERT_TRUE(id > 0);

    // Initial state: selectable and visible
    auto sel1 = db.find_selectable();
    bool found_in_sel1 = false;
    for (uint64_t e_id : sel1) if (e_id == id) found_in_sel1 = true;
    ASSERT_TRUE(found_in_sel1);

    // Freeze layer
    ASSERT_TRUE(db.set_layer_frozen("DET_01", true));
    const auto* l = db.get_layer("DET_01");
    ASSERT_TRUE(l != nullptr);
    ASSERT_TRUE(l->frozen);
    ASSERT_TRUE(l->is_visible());
    ASSERT_FALSE(l->is_selectable());

    // Should not be in selectable
    auto sel2 = db.find_selectable();
    bool found_in_sel2 = false;
    for (uint64_t e_id : sel2) if (e_id == id) found_in_sel2 = true;
    ASSERT_FALSE(found_in_sel2);

    // Should still be in visible (AutoCAD parity: freeze is regen/select suppression)
    auto vis = db.find_visible();
    bool found_in_vis = false;
    for (uint64_t e_id : vis) if (e_id == id) found_in_vis = true;
    ASSERT_TRUE(found_in_vis);

    return true;
}

TEST_CASE(Layer_VisibleFalse_HiddenFromFilter) {
    CadDatabase db;
    CadLayer lyr;
    lyr.name = "ANNOTATION";
    db.add_layer(lyr);

    const uint64_t id = db.add_line({0.0, 0.0}, {5.0, 5.0}, "ANNOTATION");
    ASSERT_TRUE(id > 0);

    ASSERT_TRUE(db.set_layer_visible("ANNOTATION", false));
    const auto* l = db.get_layer("ANNOTATION");
    ASSERT_TRUE(l != nullptr);
    ASSERT_FALSE(l->is_visible());
    ASSERT_FALSE(l->is_selectable());

    auto vis = db.find_visible();
    bool found = false;
    for (uint64_t e_id : vis) if (e_id == id) found = true;
    ASSERT_FALSE(found);

    return true;
}

TEST_CASE(Layer_PlottableFalse_Excluded) {
    CadDatabase db;
    CadLayer lyr;
    lyr.name = "DEFPOINTS";
    db.add_layer(lyr);

    const uint64_t id = db.add_line({0.0, 0.0}, {1.0, 1.0}, "DEFPOINTS");
    ASSERT_TRUE(id > 0);

    ASSERT_TRUE(db.set_layer_plottable("DEFPOINTS", false));
    const auto* l = db.get_layer("DEFPOINTS");
    ASSERT_TRUE(l != nullptr);
    ASSERT_FALSE(l->is_plottable());

    auto plt = db.find_plottable();
    bool found_in_plt = false;
    for (uint64_t e_id : plt) if (e_id == id) found_in_plt = true;
    ASSERT_FALSE(found_in_plt);

    auto vis = db.find_visible();
    bool found_in_vis = false;
    for (uint64_t e_id : vis) if (e_id == id) found_in_vis = true;
    ASSERT_TRUE(found_in_vis);

    return true;
}

TEST_CASE(Layer_Transparency_Clamp) {
    CadDatabase db;
    CadLayer lyr;
    lyr.name = "SHADING";
    db.add_layer(lyr);

    ASSERT_TRUE(db.set_layer_transparency("SHADING", 1.5));
    ASSERT_NEAR(db.get_layer("SHADING")->transparency, 1.0, 1e-6);

    ASSERT_TRUE(db.set_layer_transparency("SHADING", -0.5));
    ASSERT_NEAR(db.get_layer("SHADING")->transparency, 0.0, 1e-6);

    ASSERT_TRUE(db.set_layer_transparency("SHADING", 0.42));
    ASSERT_NEAR(db.get_layer("SHADING")->transparency, 0.42, 1e-6);

    return true;
}

TEST_CASE(Layer_NotFound_SetReturnsFalse) {
    CadDatabase db;
    ASSERT_FALSE(db.has_layer("NONEXISTENT"));
    ASSERT_FALSE(db.set_layer_visible("NONEXISTENT", false));
    ASSERT_FALSE(db.set_layer_locked("NONEXISTENT", true));
    ASSERT_FALSE(db.set_layer_frozen("NONEXISTENT", true));
    ASSERT_FALSE(db.set_layer_plottable("NONEXISTENT", false));
    ASSERT_FALSE(db.set_layer_transparency("NONEXISTENT", 0.5));

    return true;
}

TEST_CASE(Layer_FindByLayer_CaseInsensitive) {
    CadDatabase db;
    CadLayer lyr;
    lyr.name = "MISC_CENTER";
    db.add_layer(lyr);

    const uint64_t id = db.add_line({1.0, 1.0}, {2.0, 2.0}, "MISC_CENTER");
    ASSERT_TRUE(id > 0);

    const auto ids1 = db.find_by_layer("MISC_CENTER");
    const auto ids2 = db.find_by_layer("misc_center");
    const auto ids3 = db.find_by_layer("Misc_Center");

    ASSERT_EQ(ids1.size(), std::size_t{1});
    ASSERT_EQ(ids2.size(), std::size_t{1});
    ASSERT_EQ(ids3.size(), std::size_t{1});
    ASSERT_EQ(ids1[0], id);
    ASSERT_EQ(ids2[0], id);
    ASSERT_EQ(ids3[0], id);

    return true;
}

TEST_CASE(Layer_APlottableLineIsListed) {
    CadDatabase db;
    const uint64_t shown = db.add_line({0.0, 0.0}, {10.0, 0.0});
    ASSERT_TRUE(shown > 0);
    CadLayer hidden;
    hidden.name = "HIDE";
    hidden.plottable = false;
    ASSERT_TRUE(db.add_layer(hidden));
    const uint64_t skipped = db.add_line({0.0, 1.0}, {10.0, 1.0}, "HIDE");
    ASSERT_TRUE(skipped > 0);
    const auto ids = db.find_plottable();
    bool saw_shown = false;
    bool saw_skipped = false;
    for (uint64_t id : ids) {
        if (id == shown) saw_shown = true;
        if (id == skipped) saw_skipped = true;
    }
    ASSERT_TRUE(saw_shown);
    ASSERT_FALSE(saw_skipped);
    return true;
}

TEST_CASE(Layer_AnEntityLineTypeStaysOnTheEntity) {
    CadDatabase db;
    CadEntity dashed;
    dashed.become(EntityType::Line);
    dashed.start_pt() = {0.0, 0.0};
    dashed.end_pt() = {10.0, 0.0};
    dashed.line_type = "DASHED";
    const uint64_t id = db.add_entity(std::move(dashed));
    ASSERT_TRUE(id > 0);
    ASSERT_EQ(db.resolve_line_type(*db.get_entity(id)), "DASHED");

    CadEntity blank;
    blank.become(EntityType::Line);
    blank.start_pt() = {0.0, 1.0};
    blank.end_pt() = {10.0, 1.0};
    blank.line_type.clear();
    const uint64_t other = db.add_entity(std::move(blank));
    ASSERT_TRUE(other > 0);
    ASSERT_EQ(db.resolve_line_type(*db.get_entity(other)), "CONTINUOUS");
    return true;
}
