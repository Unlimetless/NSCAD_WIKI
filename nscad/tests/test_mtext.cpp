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

// Contract test (moved from the UB characterization suite):
// an extreme or non-finite wrap width must not trigger undefined behaviour
// while converting the width to a byte count. Such a width means "unbounded
// width", so every paragraph stays on a single line.
TEST_CASE(MText_WrapExtremeWidthIsUnboundedAndDoesNotCorrupt) {
    const auto huge = MText::wrap("hello world", 1e300, 1e-3);
    ASSERT_EQ(huge.size(), std::size_t{1});
    ASSERT_EQ(huge[0], std::string{"hello world"});

    const auto nan_width = MText::wrap("hello world", std::numeric_limits<double>::quiet_NaN(), 1e-3);
    ASSERT_EQ(nan_width.size(), std::size_t{1});
    ASSERT_EQ(nan_width[0], std::string{"hello world"});

    const auto inf_width = MText::wrap("hello world", std::numeric_limits<double>::infinity(), 1e-3);
    ASSERT_EQ(inf_width.size(), std::size_t{1});
    ASSERT_EQ(inf_width[0], std::string{"hello world"});

    const auto neg_inf_width = MText::wrap("hello world", -std::numeric_limits<double>::infinity(), 1e-3);
    ASSERT_EQ(neg_inf_width.size(), std::size_t{1});
    ASSERT_EQ(neg_inf_width[0], std::string{"hello world"});

    // A NaN height makes the character width meaningless as well.
    const auto nan_height = MText::wrap("hello world", 1.0, std::numeric_limits<double>::quiet_NaN());
    ASSERT_EQ(nan_height.size(), std::size_t{1});
    ASSERT_EQ(nan_height[0], std::string{"hello world"});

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
