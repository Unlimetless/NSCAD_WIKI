#include "test_framework.h"
#include "kernel.h"
#include <limits>

using namespace nscad::kernel;

TEST_CASE(MText_WrapsOnWidthAndNewline) {
    CadDatabase db;
    const uint64_t id = db.add_mtext({0.0, 10.0}, "AAAA BBBB CCCC", 1.0, 6.0);
    ASSERT_TRUE(id != 0);
    const CadEntity* ent = db.get_entity(id);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_EQ(ent->type(), EntityType::MText);
    ASSERT_EQ(ent->text_valign(), TextVAlign::Top);

    const auto lines = MText::wrap(ent->text_value(), ent->mtext_width(), ent->text_height());
    ASSERT_EQ(lines.size(), std::size_t{2});
    ASSERT_EQ(lines[0], std::string{"AAAA BBBB"});
    ASSERT_EQ(lines[1], std::string{"CCCC"});

    const auto parts = MText::explode(*ent);
    ASSERT_EQ(parts.size(), std::size_t{2});
    ASSERT_EQ(parts[0].text_value(), std::string{"AAAA BBBB"});
    ASSERT_NEAR(parts[0].insert_pt().x, 0.0, 1e-6);
    ASSERT_NEAR(parts[0].insert_pt().y, 9.0, 1e-6);
    ASSERT_EQ(parts[1].text_value(), std::string{"CCCC"});
    ASSERT_NEAR(parts[1].insert_pt().y, 8.0, 1e-6);
    ASSERT_EQ(parts[0].text_valign(), TextVAlign::Baseline);

    const auto broken = MText::wrap("ONE\nTWO", 0.0, 1.0);
    ASSERT_EQ(broken.size(), std::size_t{2});
    ASSERT_EQ(broken[0], std::string{"ONE"});
    ASSERT_EQ(broken[1], std::string{"TWO"});

    const uint64_t fallback = db.add_mtext({0.0, 0.0}, "HI", 0.0, 0.0);
    const CadEntity* fb = db.get_entity(fallback);
    ASSERT_TRUE(fb != nullptr);
    ASSERT_NEAR(fb->text_height(), 0.60, 1e-12);
    ASSERT_NEAR(fb->mtext_width(), 0.0, 1e-12);

    const std::string saved = serialize_database(db);
    CadDatabase loaded;
    ASSERT_TRUE(deserialize_database(loaded, saved).ok);
    const CadEntity* round = nullptr;
    for (const auto& e : loaded.entities()) {
        if (e.id == id) round = &e;
    }
    ASSERT_TRUE(round != nullptr);
    ASSERT_EQ(round->type(), EntityType::MText);
    ASSERT_EQ(round->text_value(), std::string{"AAAA BBBB CCCC"});
    ASSERT_NEAR(round->mtext_width(), 6.0, 1e-9);
    ASSERT_NEAR(round->insert_pt().y, 10.0, 1e-9);
    return true;
}

// Contract test: non-finite or negative wrap width, non-finite or
// non-positive height, or a byte-count conversion overflow (1e300 width)
// must fail closed and return an empty vector instead of silently turning
// into unbounded wrapping or triggering UB. Width == 0.0 remains the
// explicit unbounded-width sentinel.
TEST_CASE(MText_WrapInvalidOrOverflowWidthFailsClosed) {
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double inf  = std::numeric_limits<double>::infinity();

    ASSERT_TRUE(MText::wrap("hello world", 1e300, 1e-3).empty());
    ASSERT_TRUE(MText::wrap("hello world", -1.0, 1.0).empty());
    ASSERT_TRUE(MText::wrap("hello world", qnan, 1e-3).empty());
    ASSERT_TRUE(MText::wrap("hello world", inf, 1e-3).empty());
    ASSERT_TRUE(MText::wrap("hello world", -inf, 1e-3).empty());

    ASSERT_TRUE(MText::wrap("hello world", 1.0, qnan).empty());
    ASSERT_TRUE(MText::wrap("hello world", 1.0, inf).empty());
    ASSERT_TRUE(MText::wrap("hello world", 1.0, -inf).empty());
    ASSERT_TRUE(MText::wrap("hello world", 1.0, 0.0).empty());
    ASSERT_TRUE(MText::wrap("hello world", 1.0, -1.0).empty());
    ASSERT_TRUE(MText::wrap("hello world", 0.0, qnan).empty());
    ASSERT_TRUE(MText::wrap("hello world", 0.0, 0.0).empty());

    // Overflowing byte-count ratio (height = 1e-20, width = 1.0 -> ~1.67e20 > 2^53)
    // and subnormal height underflow also fail closed.
    ASSERT_TRUE(MText::wrap("hello world", 1.0, 1e-20).empty());
    ASSERT_TRUE(MText::wrap("hello world", 1.0, std::numeric_limits<double>::denorm_min()).empty());

    // Valid small positive heights (below GEOMETRIC_EPS / TEXT_WIDTH_FACTOR)
    // whose byte-count ratio fits in std::size_t must wrap, explode, and keep
    // non-collapsed bounds rather than failing closed.
    for (const double small_h : {1e-6, 1e-7}) {
        const auto wrapped = MText::wrap("hello world", 1.0, small_h);
        ASSERT_EQ(wrapped.size(), std::size_t{1});
        ASSERT_EQ(wrapped[0], std::string{"hello world"});

        CadDatabase db;
        const uint64_t id = db.add_mtext({0.0, 0.0}, "hello world", small_h, 1.0);
        ASSERT_TRUE(id != 0);
        const CadEntity* ent = db.get_entity(id);
        ASSERT_TRUE(ent != nullptr);
        const auto exploded = MText::explode(*ent);
        ASSERT_EQ(exploded.size(), std::size_t{1});
        ASSERT_EQ(exploded[0].text_value(), std::string{"hello world"});
        const Bounds2D bb = ent->bounds(nullptr);
        ASSERT_FALSE(bb.is_empty());
        ASSERT_TRUE(bb.max_pt.x > bb.min_pt.x);
    }

    // Control: width == 0.0 with valid height stays unbounded.
    const auto unbounded = MText::wrap("hello world", 0.0, 1.0);
    ASSERT_EQ(unbounded.size(), std::size_t{1});
    ASSERT_EQ(unbounded[0], std::string{"hello world"});

    return true;
}

TEST_CASE(MText_WrapKeepsACodepointWholeAndSplitsOnCarriageReturn) {
    const std::string two = "\xC3\xA9" "A";
    const auto pair = MText::wrap(two, 0.6, 1.0);
    ASSERT_EQ(pair.size(), std::size_t{2});
    ASSERT_EQ(pair[0], std::string{"\xC3\xA9"});
    ASSERT_EQ(pair[1], std::string{"A"});

    const std::string four = "\xF0\x9F\x98\x80" "Z";
    const auto wide = MText::wrap(four, 0.6, 1.0);
    ASSERT_EQ(wide.size(), std::size_t{2});
    ASSERT_EQ(wide[0].size(), std::size_t{4});
    ASSERT_EQ(wide[1], std::string{"Z"});

    const auto crlf = MText::wrap("A\r\nB", 0.0, 1.0);
    ASSERT_EQ(crlf.size(), std::size_t{2});
    ASSERT_EQ(crlf[0], std::string{"A"});
    ASSERT_EQ(crlf[1], std::string{"B"});

    const auto cr = MText::wrap("A\rB", 0.0, 1.0);
    ASSERT_EQ(cr.size(), std::size_t{2});
    ASSERT_EQ(cr[1], std::string{"B"});
    return true;
}

TEST_CASE(MText_ExplodePlacesMiddleCenterAndBottomRight) {
    CadEntity note;
    note.become(EntityType::MText);
    note.insert_pt() = {0.0, 10.0};
    note.text_value() = "AB\nCD";
    note.text_height() = 1.0;
    note.mtext_width() = 0.0;
    note.text_valign() = TextVAlign::Middle;
    note.text_halign() = TextHAlign::Center;

    const auto mid = MText::explode(note);
    ASSERT_EQ(mid.size(), std::size_t{2});
    ASSERT_NEAR(mid[0].insert_pt().x, 0.6, 1e-9);
    ASSERT_NEAR(mid[0].insert_pt().y, 10.0, 1e-9);
    ASSERT_NEAR(mid[1].insert_pt().y, 9.0, 1e-9);
    ASSERT_EQ(mid[0].text_halign(), TextHAlign::Center);

    note.text_valign() = TextVAlign::Bottom;
    note.text_halign() = TextHAlign::Right;
    const auto low = MText::explode(note);
    ASSERT_EQ(low.size(), std::size_t{2});
    ASSERT_NEAR(low[0].insert_pt().x, 1.2, 1e-9);
    ASSERT_NEAR(low[0].insert_pt().y, 11.0, 1e-9);
    ASSERT_NEAR(low[1].insert_pt().y, 10.0, 1e-9);

    note.text_value() = "AB\n\nCD";
    note.text_valign() = TextVAlign::Top;
    note.text_halign() = TextHAlign::Left;
    const auto skipped = MText::explode(note);
    ASSERT_EQ(skipped.size(), std::size_t{2});
    ASSERT_EQ(skipped[0].text_value(), std::string{"AB"});
    ASSERT_EQ(skipped[1].text_value(), std::string{"CD"});

    CadEntity line;
    line.become(EntityType::Line);
    ASSERT_TRUE(MText::explode(line).empty());
    return true;
}
