// measure_chain and measure_stacked_tiers are
// all-or-nothing. If any segment cannot be built, NOTHING is added, the
// result is empty, and db.last_error() names the real cause.
#include "test_framework.h"
#include "kernel.h"
#include <limits>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {
const double NaN = std::numeric_limits<double>::quiet_NaN();
} // namespace

// ----- measure_chain ----------------------------------------------------------

TEST_CASE(Chain_ValidFourPoints_ThreeIds) {
    CadDatabase db;
    const std::size_t before = db.size();

    const std::vector<Point2D> pts = {
        {0.0, 0.0},
        {10.0, 0.0},
        {20.0, 0.0},
        {30.0, 0.0}
    };

    const std::vector<uint64_t> ids = Dimension::measure_chain(db, pts, 1.5);
    ASSERT_EQ(ids.size(), std::size_t{3});
    ASSERT_EQ(db.size(), before + 3);
    ASSERT_TRUE(db.last_error() == KernelError::None);

    return true;
}

TEST_CASE(Chain_NaNPointInMiddle_EmptyNoChange) {
    CadDatabase db;
    const std::size_t before = db.size();

    const std::vector<Point2D> pts = {
        {0.0, 0.0},
        {10.0, 0.0},
        {NaN, 0.0},
        {30.0, 0.0}
    };

    const std::vector<uint64_t> ids = Dimension::measure_chain(db, pts, 1.5);
    ASSERT_TRUE(ids.empty());
    ASSERT_EQ(db.size(), before);
    ASSERT_TRUE(db.last_error() != KernelError::None);

    return true;
}

TEST_CASE(Chain_DuplicateConsecutivePoints_DegenerateDimension) {
    CadDatabase db;
    const std::size_t before = db.size();

    const std::vector<Point2D> pts = {
        {0.0, 0.0},
        {10.0, 0.0},
        {10.0, 0.0},
        {30.0, 0.0}
    };

    const std::vector<uint64_t> ids = Dimension::measure_chain(db, pts, 1.5);
    ASSERT_TRUE(ids.empty());
    ASSERT_TRUE(db.last_error() == KernelError::DegenerateDimension);
    ASSERT_EQ(db.size(), before);

    return true;
}

TEST_CASE(Chain_SinglePoint_DegenerateDimension) {
    CadDatabase db;
    const std::size_t before = db.size();

    const std::vector<Point2D> pts = {
        {5.0, 5.0}
    };

    const std::vector<uint64_t> ids = Dimension::measure_chain(db, pts, 1.5);
    ASSERT_TRUE(ids.empty());
    ASSERT_TRUE(db.last_error() == KernelError::DegenerateDimension);
    ASSERT_EQ(db.size(), before);

    return true;
}

TEST_CASE(Chain_InvalidStyle_InvalidDimStyle) {
    CadDatabase db;
    const std::size_t before = db.size();

    DimStyle style;
    style.text_height = 0.0;

    const std::vector<Point2D> pts = {
        {0.0, 0.0},
        {10.0, 0.0},
        {20.0, 0.0}
    };

    const std::vector<uint64_t> ids = Dimension::measure_chain(db, pts, 1.5, style);
    ASSERT_TRUE(ids.empty());
    ASSERT_TRUE(db.last_error() == KernelError::InvalidDimStyle);
    ASSERT_EQ(db.size(), before);

    return true;
}

TEST_CASE(Chain_LockedLayer_EmptyNoChange) {
    CadDatabase db;

    CadLayer layer;
    layer.name = "LOCKED_DIM";
    ASSERT_TRUE(db.add_layer(layer));
    ASSERT_TRUE(db.set_layer_locked("LOCKED_DIM", true));

    DimStyle style;
    style.name = "LOCKED_STYLE";

    const std::size_t before = db.size();

    const std::vector<Point2D> pts = {
        {0.0, 0.0},
        {10.0, 0.0},
        {20.0, 0.0}
    };

    const std::vector<uint64_t> ids = Dimension::measure_chain(db, pts, 1.5, style, "LOCKED_DIM");
    ASSERT_TRUE(ids.empty());
    ASSERT_EQ(db.size(), before);
    ASSERT_TRUE(db.last_error() == KernelError::LayerLocked);
    // The style table is untouched by a rejected dimension.
    ASSERT_FALSE(db.has_dim_style("LOCKED_STYLE"));

    return true;
}

// ----- measure_stacked_tiers --------------------------------------------------

TEST_CASE(Chain_StackedTiersValid_FourIds) {
    CadDatabase db;
    const std::size_t before = db.size();

    const Point2D start{0.0, 0.0};
    const Point2D end{30.0, 0.0};
    const std::vector<Point2D> intermediates = {
        {10.0, 0.0},
        {20.0, 0.0}
    };

    DimStyle style;
    style.tier_spacing = 1.50;

    const std::vector<uint64_t> ids = Dimension::measure_stacked_tiers(db, start, end,
                                                                       intermediates, 2.0, style);
    ASSERT_EQ(ids.size(), std::size_t{4});
    ASSERT_EQ(db.size(), before + 4);
    ASSERT_TRUE(db.last_error() == KernelError::None);

    return true;
}

TEST_CASE(Chain_StackedTiersZeroLength_DegenerateDimension) {
    CadDatabase db;
    const std::size_t before = db.size();

    const Point2D start{5.0, 5.0};
    const Point2D end{5.0, 5.0};
    const std::vector<Point2D> intermediates = {
        {5.0, 5.0}
    };

    const std::vector<uint64_t> ids = Dimension::measure_stacked_tiers(db, start, end,
                                                                       intermediates, 2.0);
    ASSERT_TRUE(ids.empty());
    ASSERT_TRUE(db.last_error() == KernelError::DegenerateDimension);
    ASSERT_EQ(db.size(), before);

    return true;
}

TEST_CASE(Chain_StackedTiersNaNIntermediate_EmptyNoChange) {
    CadDatabase db;
    const std::size_t before = db.size();

    const Point2D start{0.0, 0.0};
    const Point2D end{30.0, 0.0};
    const std::vector<Point2D> intermediates = {
        {NaN, 0.0},
        {20.0, 0.0}
    };

    const std::vector<uint64_t> ids = Dimension::measure_stacked_tiers(db, start, end,
                                                                       intermediates, 2.0);
    ASSERT_TRUE(ids.empty());
    ASSERT_EQ(db.size(), before);
    ASSERT_TRUE(db.last_error() != KernelError::None);

    return true;
}
