#include "test_framework.h"
#include "kernel.h"

#include <clocale>
#include <string>

using namespace nscad::kernel;

TEST_CASE(Dimension_CalculatePureMath) {
    Point2D p1{0.0, 0.0};
    Point2D p2{20.0, 0.0};
    DimStyle style;
    style.text_height = 0.50;
    style.extension_offset = 0.10;
    style.extension_overshoot = 0.25;
    style.tick_size = 0.20;

    DimensionGeometry g = Dimension::calculate(p1, p2, 2.0, style);

    ASSERT_NEAR(g.measured_length, 20.0, 1e-6);
    ASSERT_EQ(g.formatted_text, "20.00");
    ASSERT_NEAR(g.dim_line_start.x, 0.0, 1e-6);
    ASSERT_NEAR(g.dim_line_start.y, 2.0, 1e-6);
    ASSERT_NEAR(g.dim_line_end.x, 20.0, 1e-6);
    ASSERT_NEAR(g.dim_line_end.y, 2.0, 1e-6);
    ASSERT_NEAR(g.text_position.x, 10.0, 1e-6);
    ASSERT_NEAR(g.text_position.y, 2.0, 1e-6); // centered on the dimension line
    ASSERT_NEAR(g.text_rotation, 0.0, 1e-6);

    return true;
}

TEST_CASE(Dimension_MeasureSegment_SingleEntity) {
    CadDatabase db;
    db.add_layer(CadLayer{"A-DIM"});
    Point2D p1{0.0, 0.0};
    Point2D p2{20.0, 0.0};
    DimStyle style;
    style.name = "SINGLE_ENTITY";
    style.text_height = 0.50;

    uint64_t id = Dimension::measure_segment(db, p1, p2, 2.0, style, "A-DIM");
    ASSERT_TRUE(id > 0);

    // Verifies that exactly ONE high-level Dimension entity is stored in db
    ASSERT_EQ(db.size(), std::size_t{1});

    const auto* ent = db.get_entity(id);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_TRUE(ent->type() == EntityType::Dimension);
    ASSERT_EQ(ent->layer, "A-DIM");
    ASSERT_EQ(ent->text_override(), "20.00");
    ASSERT_NEAR(ent->measured_value(), 20.0, 1e-6);

    return true;
}

TEST_CASE(Dimension_MeasurePointsInteractive) {
    CadDatabase db;
    Point2D p1{0.0, 0.0};
    Point2D p2{0.0, 15.0};
    Point2D grip_pt{-3.0, 7.5};

    uint64_t id = Dimension::measure_points(db, p1, p2, grip_pt);
    ASSERT_TRUE(id > 0);

    ASSERT_EQ(db.size(), std::size_t{1});
    const auto* ent = db.get_entity(id);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_TRUE(ent->type() == EntityType::Dimension);
    ASSERT_EQ(ent->text_override(), "15.00");
    ASSERT_NEAR(ent->measured_value(), 15.0, 1e-6);

    return true;
}

TEST_CASE(Dimension_MeasureChainContinuous) {
    CadDatabase db;
    std::vector<Point2D> pts = {
        {0.0, 0.0},
        {10.0, 0.0},
        {30.0, 0.0}
    };

    auto ids = Dimension::measure_chain(db, pts, 1.5);
    ASSERT_EQ(ids.size(), std::size_t{2});
    // 2 segments = exactly 2 high-level Dimension entities
    ASSERT_EQ(db.size(), std::size_t{2});

    const auto* ent1 = db.get_entity(ids[0]);
    const auto* ent2 = db.get_entity(ids[1]);
    ASSERT_TRUE(ent1 != nullptr && ent2 != nullptr);
    ASSERT_EQ(ent1->text_override(), "10.00");
    ASSERT_EQ(ent2->text_override(), "20.00");

    return true;
}

TEST_CASE(Dimension_MeasureStackedTiers) {
    CadDatabase db;
    Point2D start{0.0, 0.0};
    Point2D end{30.0, 0.0};
    std::vector<Point2D> intermediates = {
        {10.0, 0.0},
        {20.0, 0.0}
    };

    DimStyle style;
    style.tier_spacing = 1.50;
    auto ids = Dimension::measure_stacked_tiers(db, start, end, intermediates, 2.0, style);

    // Inner tier (3 segments) + Outer tier (1 overall) = 4 Dimension entities
    ASSERT_EQ(ids.size(), std::size_t{4});
    ASSERT_EQ(db.size(), std::size_t{4});

    int count_30m = 0;
    for (uint64_t id : ids) {
        const auto* ent = db.get_entity(id);
        ASSERT_TRUE(ent != nullptr);
        ASSERT_TRUE(ent->type() == EntityType::Dimension);
        if (ent->text_override() == "30.00") {
            count_30m++;
        }
    }
    ASSERT_EQ(count_30m, 1);
    return true;
}

TEST_CASE(Dimension_ZeroLengthDegenerate) {
    CadDatabase db;
    Point2D p{10.0, 10.0};
    uint64_t id = Dimension::measure_segment(db, p, p, 2.0);
    ASSERT_EQ(id, 0UL);
    ASSERT_EQ(db.size(), std::size_t{0});
    // The rejection reason is recorded in the database
    ASSERT_TRUE(db.last_error() == KernelError::DegenerateDimension);
    return true;
}

TEST_CASE(Dimension_PrecisionFormatting) {
    Point2D p1{0.0, 0.0};
    Point2D p2{20.0, 0.0};

    DimStyle s3;
    s3.precision = 3;
    ASSERT_EQ(Dimension::calculate(p1, p2, 2.0, s3).formatted_text, "20.000");

    DimStyle s0;
    s0.precision = 0;
    ASSERT_EQ(Dimension::calculate(p1, p2, 2.0, s0).formatted_text, "20");

    // A precision above 6 is refused, no longer clamped.
    DimStyle s9;
    s9.precision = 9;
    ASSERT_TRUE(Dimension::calculate(p1, p2, 2.0, s9).error == KernelError::InvalidDimStyle);

    return true;
}

// ============================================================================
// Negative offset - autoCAD convention for "below" the
// measured segment. The dim line must lie on the OPPOSITE side of the
// segment (sign-flipped normal) and the extension lines must extend AWAY
// from the segment toward the dim line.
// ============================================================================
TEST_CASE(Dimension_CalculateWithNegativeOffset) {
    const Point2D start{0.0, 0.0};
    const Point2D end   {10.0, 0.0};
    DimStyle style;

    const double POS_OFFSET = 2.0;
    const double NEG_OFFSET = -2.0;

    const DimensionGeometry pos = Dimension::calculate(start, end, POS_OFFSET, style);
    const DimensionGeometry neg = Dimension::calculate(start, end, NEG_OFFSET, style);

    // Same measured length regardless of side.
    ASSERT_NEAR(pos.measured_length, neg.measured_length, 1e-9);
    ASSERT_NEAR(pos.measured_length, 10.0, 1e-9);

    // Dim line midpoint differs (positive offset puts dim line above the
    // segment, negative offset puts it below).
    const Point2D pos_mid = {(pos.dim_line_start.x + pos.dim_line_end.x) * 0.5,
                             (pos.dim_line_start.y + pos.dim_line_end.y) * 0.5};
    const Point2D neg_mid = {(neg.dim_line_start.x + neg.dim_line_end.x) * 0.5,
                             (neg.dim_line_start.y + neg.dim_line_end.y) * 0.5};
    ASSERT_TRUE(pos_mid.y > 0.0);
    ASSERT_TRUE(neg_mid.y < 0.0);
    // The two midpoints are symmetric about the segment (y=0).
    ASSERT_NEAR(pos_mid.y, -neg_mid.y, 1e-9);

    // Extension lines start NEAR (not exactly on) the segment endpoints.
    // The exact position depends on style.extension_offset; we just check
    // that the offset direction is consistent with the dim-line sign.
    //
    // For positive offset (dim line above the segment), the extension line
    // starts on the side facing the dim line (above the segment endpoint).
    // For negative offset (dim line below), it starts on the opposite side.
    // Here we just verify that pos.ext1_start and neg.ext1_start are mirror
    // images about the segment's y=0 axis.
    ASSERT_NEAR(pos.ext1_start.y, -neg.ext1_start.y, 1e-9);
    ASSERT_NEAR(pos.ext2_start.y, -neg.ext2_start.y, 1e-9);
    ASSERT_NEAR(pos.ext1_start.x, neg.ext1_start.x, 1e-9);
    ASSERT_NEAR(pos.ext2_start.x, neg.ext2_start.x, 1e-9);

    return true;
}

TEST_CASE(Dimension_Explode_SixPrimitives) {
    CadDatabase db;
    db.add_layer(CadLayer{"A-DIM"});
    DimStyle style;
    style.name = "EXPLODE_SIX";
    style.text_height = 0.60;
    style.extension_offset = 0.10;
    style.extension_overshoot = 0.25;
    style.tick_size = 0.20;

    uint64_t id = Dimension::measure_segment(db, {0.0, 0.0}, {20.0, 0.0}, 2.0, style, "A-DIM");
    ASSERT_TRUE(id > 0);

    const auto* ent = db.get_entity(id);
    ASSERT_TRUE(ent != nullptr);

    auto prims = Dimension::explode(*ent, style);
    // The dimension line is two stubs around the centered text.
    ASSERT_EQ(prims.size(), std::size_t{7});

    int line_count = 0;
    int text_count = 0;
    bool left_stub = false;
    bool right_stub = false;
    for (const auto& p : prims) {
        ASSERT_EQ(p.id, uint64_t{0});
        ASSERT_EQ(p.layer, "A-DIM");
        if (p.type() == EntityType::Line) {
            line_count++;
            if (std::abs(p.start_pt().y - 2.0) < 1e-6 && std::abs(p.end_pt().y - 2.0) < 1e-6) {
                if (std::abs(p.start_pt().x) < 1e-6 && std::abs(p.end_pt().x - 8.95) < 1e-6) left_stub = true;
                if (std::abs(p.start_pt().x - 11.05) < 1e-6 && std::abs(p.end_pt().x - 20.0) < 1e-6) right_stub = true;
            }
        } else if (p.type() == EntityType::Text) {
            text_count++;
            ASSERT_EQ(p.text_value(), "20.00");
            ASSERT_NEAR(p.insert_pt().x, 10.0, 1e-6);
            ASSERT_NEAR(p.insert_pt().y, 2.0, 1e-6);
            ASSERT_EQ(p.text_halign(), TextHAlign::Center);
            ASSERT_EQ(p.text_valign(), TextVAlign::Middle);
            ASSERT_NEAR(p.rotation_rad(), 0.0, 1e-6);
        }
    }
    ASSERT_EQ(line_count, 6);
    ASSERT_EQ(text_count, 1);
    ASSERT_TRUE(left_stub);
    ASSERT_TRUE(right_stub);

    // Negative case: non-dimension entity returns empty
    CadEntity line_ent;
    line_ent.become(EntityType::Line);
    ASSERT_TRUE(Dimension::explode(line_ent).empty());

    return true;
}

TEST_CASE(Dimension_CalculateRadial) {
    Point2D center{0.0, 0.0};
    Point2D pt_on_arc{5.0, 0.0};
    DimStyle style;
    style.unit_suffix = "";

    DimensionGeometry g = Dimension::calculate_radial(center, pt_on_arc, style);
    ASSERT_NEAR(g.measured_length, 5.0, 1e-6);
    ASSERT_EQ(g.formatted_text, "R5.00");
    ASSERT_NEAR(g.dim_line_start.x, 0.0, 1e-6);
    ASSERT_NEAR(g.dim_line_end.x, 5.0, 1e-6);
    return true;
}

TEST_CASE(Dimension_CalculateDiameter) {
    Point2D p1{-5.0, 0.0};
    Point2D p2{5.0, 0.0};
    DimStyle style;
    style.unit_suffix = "";

    DimensionGeometry g = Dimension::calculate_diameter(p1, p2, style);
    ASSERT_NEAR(g.measured_length, 10.0, 1e-6);
    ASSERT_EQ(g.formatted_text, "\u00D810.00");
    ASSERT_NEAR(g.dim_line_start.x, -5.0, 1e-6);
    ASSERT_NEAR(g.dim_line_end.x, 5.0, 1e-6);
    return true;
}

TEST_CASE(Dimension_CalculateAngular) {
    Point2D apex{0.0, 0.0};
    Point2D p1{10.0, 0.0};
    Point2D p2{0.0, 10.0}; // 90 degrees
    DimStyle style;

    DimensionGeometry g = Dimension::calculate_angular(apex, p1, p2, 5.0, style);
    ASSERT_NEAR(g.measured_length, 90.0, 1e-6);
    ASSERT_EQ(g.formatted_text, "90.00\u00B0");
    return true;
}

TEST_CASE(Dimension_Explode_ExplicitZeroTextPt) {
    CadEntity dim;
    dim.become(EntityType::Dimension);
    dim.dim_p1() = {10.0, 10.0};
    dim.dim_p2() = {20.0, 10.0};
    dim.origin1() = {10.0, 10.0};
    dim.origin2() = {20.0, 10.0};
    dim.dim_type() = DimensionType::Aligned;

    // Case A: Explicit (0, 0) text position
    dim.text_pt() = Point2D{0.0, 0.0};
    const auto exploded_explicit = Dimension::explode(dim);
    ASSERT_TRUE(!exploded_explicit.empty());

    bool found_text = false;
    for (const auto& ent : exploded_explicit) {
        if (ent.type() == EntityType::Text) {
            found_text = true;
            ASSERT_NEAR(ent.insert_pt().x, 0.0, 1e-6);
            ASSERT_NEAR(ent.insert_pt().y, 0.0, 1e-6);
        }
    }
    ASSERT_TRUE(found_text);

    // Case B: Unset text_pt (std::nullopt) falls back to calculated text position
    dim.text_pt() = std::nullopt;
    const auto exploded_auto = Dimension::explode(dim);
    ASSERT_TRUE(!exploded_auto.empty());

    found_text = false;
    for (const auto& ent : exploded_auto) {
        if (ent.type() == EntityType::Text) {
            found_text = true;
            ASSERT_NEAR(ent.insert_pt().x, 15.0, 1e-6);
        }
    }
    ASSERT_TRUE(found_text);

    return true;
}

TEST_CASE(Dimension_Explode_CustomZeroRotation) {
    CadEntity dim;
    dim.become(EntityType::Dimension);
    // 45-degree angled dimension: (0, 0) to (10, 10)
    dim.dim_p1() = {0.0, 0.0};
    dim.dim_p2() = {10.0, 10.0};
    dim.origin1() = {0.0, 0.0};
    dim.origin2() = {10.0, 10.0};
    dim.dim_type() = DimensionType::Aligned;

    // Case A: Default (no custom rotation) -> inherits dimension line angle (~pi/4 rad)
    dim.has_custom_text_rotation() = false;
    dim.rotation_rad() = 0.0;
    const auto exploded_default = Dimension::explode(dim);
    ASSERT_TRUE(!exploded_default.empty());

    bool found_text = false;
    for (const auto& ent : exploded_default) {
        if (ent.type() == EntityType::Text) {
            found_text = true;
            ASSERT_NEAR(ent.rotation_rad(), PI * 0.25, 1e-4);
        }
    }
    ASSERT_TRUE(found_text);

    // Case B: Explicit custom rotation = 0.0 rad (horizontal text despite sloped dimension line)
    dim.has_custom_text_rotation() = true;
    dim.rotation_rad() = 0.0;
    const auto exploded_custom = Dimension::explode(dim);
    ASSERT_TRUE(!exploded_custom.empty());

    found_text = false;
    for (const auto& ent : exploded_custom) {
        if (ent.type() == EntityType::Text) {
            found_text = true;
            ASSERT_NEAR(ent.rotation_rad(), 0.0, 1e-6);
        }
    }
    ASSERT_TRUE(found_text);

    return true;
}

TEST_CASE(Dimension_DefaultSuffixIsEmpty) {
    DimStyle style;
    ASSERT_EQ(style.unit_suffix, "");
    CadEntity ent;
    ent.become(EntityType::Dimension);
    ASSERT_EQ(ent.dim_unit_suffix(), "");
    ASSERT_EQ(Dimension::calculate({0.0, 0.0}, {20.0, 0.0}, 2.0, style).formatted_text, "20.00");
    return true;
}

TEST_CASE(Dimension_NamedStyleStoredOnEntityAndTable) {
    CadDatabase db;
    DimStyle style;
    style.name = "MTRS";
    style.unit_suffix = " m";
    const uint64_t id = Dimension::measure_segment(db, {0.0, 0.0}, {20.0, 0.0}, 1.5, style);
    ASSERT_TRUE(id > 0);
    const auto* ent = db.get_entity(id);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_EQ(ent->dim_style_name(), "MTRS");
    ASSERT_EQ(ent->dim_unit_suffix(), " m");
    ASSERT_EQ(ent->text_override(), "20.00 m");
    ASSERT_TRUE(db.has_dim_style("MTRS"));
    const DimStyle* stored = db.get_dim_style("MTRS");
    ASSERT_TRUE(stored != nullptr);
    ASSERT_EQ(stored->unit_suffix, " m");
    return true;
}

// The layer of a dimension is given by the measure call, not by the style:
// two dimensions with the same default style on different layers both
// succeed and the style table keeps one STANDARD row.
TEST_CASE(Dimension_DefaultStyleTwoLayers_BothSucceed) {
    CadDatabase db;
    ASSERT_TRUE(db.add_layer(CadLayer{"C-ANNO-DIMS"}));
    ASSERT_TRUE(db.add_layer(CadLayer{"A-ANNO-DIMS"}));

    const uint64_t id_c = Dimension::measure_segment(db, {0.0, 0.0}, {20.0, 0.0}, 2.0,
                                                      DimStyle{}, "C-ANNO-DIMS");
    const uint64_t id_a = Dimension::measure_segment(db, {0.0, 10.0}, {20.0, 10.0}, 2.0,
                                                      DimStyle{}, "A-ANNO-DIMS");
    ASSERT_TRUE(id_c != 0);
    ASSERT_TRUE(id_a != 0);
    ASSERT_TRUE(id_c != id_a);

    const auto* ent_c = db.get_entity(id_c);
    const auto* ent_a = db.get_entity(id_a);
    ASSERT_TRUE(ent_c != nullptr);
    ASSERT_TRUE(ent_a != nullptr);
    ASSERT_EQ(ent_c->layer, "C-ANNO-DIMS");
    ASSERT_EQ(ent_a->layer, "A-ANNO-DIMS");
    ASSERT_EQ(db.last_error(), KernelError::None);

    // One STANDARD row, unchanged: the layer is not a style field.
    ASSERT_EQ(db.dim_styles().size(), std::size_t{1});
    ASSERT_EQ(db.dim_styles()[0].name, "STANDARD");
    ASSERT_NEAR(db.dim_styles()[0].text_height, DimStyle{}.text_height, 1e-12);
    ASSERT_EQ(db.dim_styles()[0].unit_suffix, DimStyle{}.unit_suffix);
    ASSERT_EQ(db.dim_styles()[0].precision, DimStyle{}.precision);
    return true;
}

TEST_CASE(Dimension_EmptyStyleNameDoesNotAddRow) {
    CadDatabase db;
    DimStyle style;
    style.name = "";
    style.unit_suffix = " m";
    const std::size_t before = db.dim_styles().size();
    const uint64_t id = Dimension::measure_segment(db, {0.0, 0.0}, {20.0, 0.0}, 1.5, style);
    ASSERT_TRUE(id > 0);
    ASSERT_EQ(db.dim_styles().size(), before);
    const auto* ent = db.get_entity(id);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_EQ(ent->dim_style_name(), "");
    ASSERT_EQ(ent->text_override(), "20.00 m");
    return true;
}

TEST_CASE(Dimension_MeasureDiameterExplodesChord) {
    CadDatabase db;
    DimStyle style;
    style.name = "";
    style.unit_suffix = "";
    const uint64_t id = Dimension::measure_diameter(db, {-5.0, 0.0}, {5.0, 0.0}, style);
    ASSERT_TRUE(id != 0);
    const CadEntity* ent = db.get_entity(id);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_EQ(ent->dim_type(), DimensionType::Diameter);
    ASSERT_EQ(ent->text_override(), std::string{"\u00D810.00"});
    ASSERT_NEAR(ent->measured_value(), 10.0, 1e-6);

    const auto parts = Dimension::explode(*ent);
    bool chord = false;
    bool text = false;
    for (const auto& part : parts) {
        if (part.type() == EntityType::Line &&
            part.start_pt().nearly_equals({-5.0, 0.0}, 1e-6) &&
            part.end_pt().nearly_equals({5.0, 0.0}, 1e-6)) {
            chord = true;
        }
        if (part.type() == EntityType::Text) {
            text = true;
            ASSERT_EQ(part.text_value(), std::string{"\u00D810.00"});
        }
    }
    ASSERT_TRUE(chord);
    ASSERT_TRUE(text);
    ASSERT_EQ(Dimension::measure_diameter(db, {0.0, 0.0}, {0.0, 0.0}, style), std::uint64_t{0});
    return true;
}

TEST_CASE(Dimension_MeasureOrdinateIsCoordinate) {
    CadDatabase db;
    DimStyle style;
    style.name = "";
    style.unit_suffix = "";
    const Point2D datum{100.0, 200.0};
    const Point2D feature{130.0, 250.0};
    const Point2D leader{150.0, 280.0};
    const uint64_t id = Dimension::measure_ordinate(db, datum, feature, leader, OrdinateAxis::X, style);
    ASSERT_TRUE(id != 0);
    const CadEntity* ent = db.get_entity(id);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_EQ(ent->dim_type(), DimensionType::Ordinate);
    ASSERT_EQ(ent->ordinate_axis(), OrdinateAxis::X);
    ASSERT_EQ(ent->text_override(), std::string{"30.00"});
    ASSERT_NEAR(ent->measured_value(), 30.0, 1e-6);

    const auto parts = Dimension::explode(*ent);
    bool rise = false;
    bool landing = false;
    bool text = false;
    for (const auto& part : parts) {
        if (part.type() == EntityType::Line &&
            part.start_pt().nearly_equals({130.0, 250.0}, 1e-6) &&
            part.end_pt().nearly_equals({130.0, 280.0}, 1e-6)) rise = true;
        if (part.type() == EntityType::Line &&
            part.start_pt().nearly_equals({130.0, 280.0}, 1e-6) &&
            part.end_pt().nearly_equals({150.0, 280.0}, 1e-6)) landing = true;
        if (part.type() == EntityType::Text) {
            text = true;
            ASSERT_EQ(part.text_value(), std::string{"30.00"});
        }
    }
    ASSERT_TRUE(rise);
    ASSERT_TRUE(landing);
    ASSERT_TRUE(text);

    const uint64_t yid = Dimension::measure_ordinate(db, datum, feature, leader, OrdinateAxis::Y, style);
    const CadEntity* yent = db.get_entity(yid);
    ASSERT_TRUE(yent != nullptr);
    ASSERT_EQ(yent->text_override(), std::string{"50.00"});
    ASSERT_EQ(Dimension::measure_ordinate(db, datum, feature, feature, OrdinateAxis::X, style), std::uint64_t{0});

    const std::string saved = serialize_database(db);
    CadDatabase loaded;
    ASSERT_TRUE(deserialize_database(loaded, saved).ok);
    const CadEntity* back = nullptr;
    for (const auto& e : loaded.entities()) {
        if (e.id == id) back = &e;
    }
    ASSERT_TRUE(back != nullptr);
    ASSERT_EQ(back->dim_type(), DimensionType::Ordinate);
    ASSERT_EQ(back->ordinate_axis(), OrdinateAxis::X);
    ASSERT_NEAR(back->ordinate_datum().x, 100.0, 1e-6);
    ASSERT_NEAR(back->ordinate_datum().y, 200.0, 1e-6);
    return true;
}

TEST_CASE(Dimension_FormatLength_LocaleIndependent) {
    // Dimension text must not depend on the C numeric
    // locale: a comma decimal separator would corrupt the drawing text.
    const char* const current = std::setlocale(LC_NUMERIC, nullptr);
    const std::string saved = (current != nullptr) ? std::string(current) : std::string();

    const char* german = std::setlocale(LC_NUMERIC, "de_DE.UTF-8");
    const char* turkish = std::setlocale(LC_NUMERIC, "tr_TR.UTF-8");
    if (german == nullptr && turkish == nullptr) {
        // No comma-decimal locale installed: nothing to check.
        (void)std::setlocale(LC_NUMERIC, saved.c_str());
        return true;
    }

    ASSERT_EQ(Dimension::format_length(1.5, 2, " m"), std::string("1.50 m"));

    (void)std::setlocale(LC_NUMERIC, saved.c_str());
    return true;
}

// Center (0, 0) and the point (10, 0). The radius line is that segment.
// The text sits half way, one gap above it. No tick is drawn.
TEST_CASE(Dimension_ARadialExplodeIsTheRadiusLine) {
    CadEntity dim;
    dim.become(EntityType::Dimension);
    dim.dim_type() = DimensionType::Radial;
    dim.origin1() = {0.0, 0.0};
    dim.origin2() = {10.0, 0.0};
    DimStyle style;
    style.tick_size = 0.0;
    style.text_gap = 0.15;
    style.text_height = 0.60;
    const std::vector<CadEntity> parts = Dimension::explode(dim, style);
    ASSERT_EQ(parts.size(), std::size_t{2});
    ASSERT_EQ(parts[0].type(), EntityType::Line);
    ASSERT_NEAR(parts[0].start_pt().x, 0.0, 1e-12);
    ASSERT_NEAR(parts[0].start_pt().y, 0.0, 1e-12);
    ASSERT_NEAR(parts[0].end_pt().x, 10.0, 1e-12);
    ASSERT_NEAR(parts[0].end_pt().y, 0.0, 1e-12);
    ASSERT_EQ(parts[1].type(), EntityType::Text);
    ASSERT_EQ(parts[1].text_value(), "R10.00");
    ASSERT_NEAR(parts[1].insert_pt().x, 5.0, 1e-12);
    ASSERT_NEAR(parts[1].insert_pt().y, 0.15, 1e-12);
    ASSERT_NEAR(parts[1].text_height(), 0.60, 1e-12);
    ASSERT_NEAR(parts[1].rotation_rad(), 0.0, 1e-12);
    return true;
}

// The two ends are the same point, so there is no radius line to draw.
TEST_CASE(Dimension_AZeroRadialExplodeIsEmpty) {
    CadEntity dim;
    dim.become(EntityType::Dimension);
    dim.dim_type() = DimensionType::Radial;
    dim.origin1() = {1.0, 1.0};
    dim.origin2() = {1.0, 1.0};
    ASSERT_TRUE(Dimension::explode(dim).empty());
    return true;
}

// (3, 4) measured to itself has no length. The database records why and
// stores nothing. A chord past 1e8 is outside the coordinate limit.
// An ordinate whose feature is not a number is refused the same way.
TEST_CASE(Dimension_AZeroSpanAndAChordPastTheLimitStoreNothing) {
    CadDatabase flat;
    ASSERT_EQ(Dimension::measure_points(flat, {3.0, 4.0}, {3.0, 4.0}, {3.0, 6.0}), 0u);
    ASSERT_EQ(flat.last_error(), KernelError::DegenerateDimension);
    ASSERT_EQ(flat.size(), std::size_t{0});

    CadDatabase wide;
    const double big = policy::MAX_COORDINATE * 2.0;
    ASSERT_EQ(Dimension::measure_diameter(wide, {0.0, 0.0}, {big, 0.0}), 0u);
    ASSERT_EQ(wide.last_error(), KernelError::CoordinateOutOfRange);
    ASSERT_EQ(wide.size(), std::size_t{0});

    CadDatabase ordinate;
    ASSERT_EQ(Dimension::measure_ordinate(ordinate, {0.0, 0.0}, {big, 0.0}, {5.0, 3.0}, OrdinateAxis::X), 0u);
    ASSERT_EQ(ordinate.last_error(), KernelError::CoordinateOutOfRange);
    ASSERT_EQ(ordinate.size(), std::size_t{0});

    CadDatabase tiers;
    DimStyle style;
    style.text_height = 0.0;
    const std::vector<Point2D> mid{{5.0, 0.0}};
    ASSERT_TRUE(Dimension::measure_stacked_tiers(tiers, {0.0, 0.0}, {10.0, 0.0}, mid, 1.0, style).empty());
    ASSERT_EQ(tiers.last_error(), KernelError::InvalidDimStyle);
    ASSERT_EQ(tiers.size(), std::size_t{0});
    return true;
}

// The measured length is 1. The text "1.00" is wider than that, so the
// dimension line stays one piece from (0, 0) to (1, 0).
TEST_CASE(Dimension_AShortAlignedLineStaysWhole) {
    CadEntity dim;
    dim.become(EntityType::Dimension);
    dim.dim_type() = DimensionType::Aligned;
    dim.origin1() = {0.0, 0.0};
    dim.origin2() = {1.0, 0.0};
    dim.dim_p1() = {0.0, 0.0};
    dim.dim_p2() = {1.0, 0.0};
    DimStyle style;
    style.tick_size = 0.0;
    style.extension_offset = 0.0;
    style.extension_overshoot = 0.0;
    style.text_gap = 0.15;
    style.text_height = 0.60;
    const std::vector<CadEntity> parts = Dimension::explode(dim, style);
    int lines = 0;
    bool text = false;
    for (const CadEntity& part : parts) {
        if (part.type() == EntityType::Line) {
            ++lines;
            ASSERT_NEAR(part.start_pt().x, 0.0, 1e-12);
            ASSERT_NEAR(part.start_pt().y, 0.0, 1e-12);
            ASSERT_NEAR(part.end_pt().x, 1.0, 1e-12);
            ASSERT_NEAR(part.end_pt().y, 0.0, 1e-12);
        }
        if (part.type() == EntityType::Text) {
            text = true;
            ASSERT_EQ(part.text_value(), "1.00");
        }
    }
    ASSERT_EQ(lines, 1);
    ASSERT_TRUE(text);
    return true;
}

// The text sits on the far end of a line of length 20. The gap runs
// past that end, so it shifts back and one stub remains.
TEST_CASE(Dimension_TextOnTheFarEndLeavesOneStub) {
    CadEntity dim;
    dim.become(EntityType::Dimension);
    dim.dim_type() = DimensionType::Aligned;
    dim.origin1() = {0.0, 0.0};
    dim.origin2() = {20.0, 0.0};
    dim.dim_p1() = {0.0, 0.0};
    dim.dim_p2() = {20.0, 0.0};
    dim.text_pt() = Point2D{20.0, 0.0};
    DimStyle style;
    style.tick_size = 0.0;
    style.extension_offset = 0.0;
    style.extension_overshoot = 0.0;
    style.text_gap = 0.15;
    style.text_height = 0.60;
    const double half = 5.0 * style.text_height * policy::TEXT_WIDTH_FACTOR * 0.5 + style.text_gap;
    const std::vector<CadEntity> parts = Dimension::explode(dim, style);
    int lines = 0;
    bool text = false;
    for (const CadEntity& part : parts) {
        if (part.type() == EntityType::Line) {
            ++lines;
            ASSERT_NEAR(part.start_pt().x, 0.0, 1e-9);
            ASSERT_NEAR(part.start_pt().y, 0.0, 1e-12);
            ASSERT_NEAR(part.end_pt().x, 20.0 - 2.0 * half, 1e-9);
            ASSERT_NEAR(part.end_pt().y, 0.0, 1e-12);
        }
        if (part.type() == EntityType::Text) {
            text = true;
            ASSERT_EQ(part.text_value(), "20.00");
            ASSERT_NEAR(part.insert_pt().x, 20.0, 1e-12);
            ASSERT_NEAR(part.insert_pt().y, 0.0, 1e-12);
        }
    }
    ASSERT_EQ(lines, 1);
    ASSERT_TRUE(text);
    return true;
}
