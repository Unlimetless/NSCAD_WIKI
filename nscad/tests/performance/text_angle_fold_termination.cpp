// NSCAD 2D CAD Kernel - Block Text Angle Fold Termination Tests
// The block text transform used to fold the label angle with a loop that
// subtracts TWO_PI. For a huge finite rotation (1e300) the subtraction no
// longer changes the value, so the loop never ended. The fold is now a single
// normalize_angle step, and the half turn rule stays exactly as it was.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/geometry.hpp"
#include <cmath>
#include <cstddef>
#include <string>

using namespace nscad::kernel;

namespace {

// Builds a block named "TXT" with base point (0,0) holding one Text entity
// with the given rotation (in radians).
CadBlock make_text_block(const std::string& name, double rotation_rad) {
    CadBlock blk;
    blk.name = name;
    blk.base_point = {0.0, 0.0};

    CadEntity text;
    text.become(EntityType::Text);
    text.insert_pt() = {0.0, 0.0};
    text.text_value() = "A";
    text.text_height() = 1.0;
    text.rotation_rad() = rotation_rad;
    blk.entities.push_back(text);
    return blk;
}

// Explodes a single INSERT of the given block and stores the exploded text
// rotation in `out`. The block must contain exactly one Text entity.
bool exploded_text_rotation(CadDatabase& db, const std::string& block_name, double& out) {
    const uint64_t id = db.add_insert(block_name, {0.0, 0.0});
    ASSERT_TRUE(id != 0);

    const CadEntity* ins = db.get_entity(id);
    ASSERT_TRUE(ins != nullptr);

    const std::vector<CadEntity> parts = db.explode_insert(*ins);
    ASSERT_TRUE(parts.size() == std::size_t{1});
    ASSERT_TRUE(parts.front().type() == EntityType::Text);
    out = parts.front().rotation_rad();
    return true;
}

} // namespace

// 1. A huge finite rotation must terminate and produce a finite angle inside
// the half turn window.
TEST_CASE(BlockText_HugeRotation_Terminates) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(make_text_block("TXT", 1e300)));

    double r = 0.0;
    ASSERT_TRUE(exploded_text_rotation(db, "TXT", r));

    ASSERT_TRUE(std::isfinite(r));
    ASSERT_TRUE(r >= -PI * 0.5 - 1e-9);
    ASSERT_TRUE(r <= PI * 0.5 + 1e-9);

    return true;
}

// 2. The same for a huge negative rotation.
TEST_CASE(BlockText_NegativeHugeRotation_Terminates) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(make_text_block("TXT", -1e300)));

    double r = 0.0;
    ASSERT_TRUE(exploded_text_rotation(db, "TXT", r));

    ASSERT_TRUE(std::isfinite(r));
    ASSERT_TRUE(r >= -PI * 0.5 - 1e-9);
    ASSERT_TRUE(r <= PI * 0.5 + 1e-9);

    return true;
}

// 3. A normal rotation inside the half turn window is passed through
// unchanged.
TEST_CASE(BlockText_NormalRotation_Unchanged) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(make_text_block("TXT", 0.3)));

    double r = 0.0;
    ASSERT_TRUE(exploded_text_rotation(db, "TXT", r));

    ASSERT_TRUE(std::isfinite(r));
    ASSERT_NEAR(r, 0.3, 1e-12);

    return true;
}

// 4. A rotation past a quarter turn is flipped by the unchanged half turn
// rule: 3.0 rad becomes 3.0 - PI.
TEST_CASE(BlockText_UpsideDownFlipped) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(make_text_block("TXT", 3.0)));

    double r = 0.0;
    ASSERT_TRUE(exploded_text_rotation(db, "TXT", r));

    ASSERT_TRUE(std::isfinite(r));
    ASSERT_NEAR(r, 3.0 - PI, 1e-12);

    return true;
}

// 5. Downward vertical text (-PI/2) folds to upright +PI/2, matching
//    detail::readable_text_angle used by Dimension and Selection.
TEST_CASE(BlockText_DownwardVerticalFlipsToPlusHalfPi) {
    CadDatabase db;
    ASSERT_TRUE(db.add_block(make_text_block("TXT", -PI * 0.5)));

    double r = 0.0;
    ASSERT_TRUE(exploded_text_rotation(db, "TXT", r));

    ASSERT_TRUE(std::isfinite(r));
    ASSERT_NEAR(r, PI * 0.5, 1e-12);

    return true;
}
