#include "test_framework.h"
#include "kernel.h"
#include <cmath>

using namespace nscad::kernel;

TEST_CASE(Leader_ArrowLandingAndNote) {
    CadDatabase db;
    const uint64_t id = db.add_leader({{0.0, 0.0}, {10.0, 0.0}, {14.0, 0.0}}, "NOTE", 0.0, 0.0);
    ASSERT_TRUE(id != 0);
    const CadEntity* ent = db.get_entity(id);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_EQ(ent->type(), EntityType::Leader);
    ASSERT_NEAR(ent->arrow_size(), 0.20, 1e-12);
    ASSERT_NEAR(ent->text_height(), 0.60, 1e-12);
    ASSERT_EQ(ent->text_value(), std::string{"NOTE"});

    const auto parts = Leader::explode(*ent);
    bool shaft = false;
    bool landing = false;
    bool arrow = false;
    bool note = false;
    for (const auto& part : parts) {
        if (part.type() == EntityType::Line &&
            part.start_pt().nearly_equals({0.0, 0.0}, 1e-6) &&
            part.end_pt().nearly_equals({10.0, 0.0}, 1e-6)) shaft = true;
        if (part.type() == EntityType::Line &&
            part.start_pt().nearly_equals({10.0, 0.0}, 1e-6) &&
            part.end_pt().nearly_equals({14.0, 0.0}, 1e-6)) landing = true;
        if (part.type() == EntityType::Polyline && part.fill() && part.points().size() == 3) arrow = true;
        if (part.type() == EntityType::Text) {
            note = true;
            ASSERT_EQ(part.text_value(), std::string{"NOTE"});
            ASSERT_NEAR(part.insert_pt().x, 14.0, 1e-6);
            ASSERT_NEAR(part.insert_pt().y, 0.0, 1e-6);
        }
    }
    ASSERT_TRUE(shaft);
    ASSERT_TRUE(landing);
    ASSERT_TRUE(arrow);
    ASSERT_TRUE(note);

    const uint64_t second = db.add_leader({{0.0, 0.0}, {10.0, 0.0}, {14.0, 0.0}},
                                          {{0.0, 5.0}}, "NOTE", 0.40, 0.50);
    const auto more = Leader::explode(*db.get_entity(second));
    int arrows = 0;
    bool extra = false;
    for (const auto& part : more) {
        if (part.type() == EntityType::Polyline && part.fill()) ++arrows;
        if (part.type() == EntityType::Line &&
            part.start_pt().nearly_equals({0.0, 5.0}, 1e-6) &&
            part.end_pt().nearly_equals({10.0, 0.0}, 1e-6)) extra = true;
    }
    ASSERT_EQ(arrows, 2);
    ASSERT_TRUE(extra);
    ASSERT_EQ(db.add_leader({{1.0, 1.0}, {1.0, 1.0}}, "X"), std::uint64_t{0});
    return true;
}

TEST_CASE(Leader_NoteFacesBackWhenTheLandingRunsLeft) {
    CadEntity led;
    led.become(EntityType::Leader);
    led.points() = {{0.0, 0.0}, {-10.0, 0.1}};
    led.text_value() = "N";
    led.arrow_size() = 0.2;
    led.text_height() = 1.0;
    const auto up = Leader::explode(led);
    const CadEntity* note = nullptr;
    for (const auto& part : up) {
        if (part.type() == EntityType::Text) note = &part;
    }
    ASSERT_TRUE(note != nullptr);
    ASSERT_EQ(note->text_halign(), TextHAlign::Right);
    ASSERT_NEAR(note->rotation_rad(), std::atan2(0.1, -10.0) - PI, 1e-12);

    led.points() = {{0.0, 0.0}, {-10.0, -0.1}};
    const auto down = Leader::explode(led);
    const CadEntity* other = nullptr;
    for (const auto& part : down) {
        if (part.type() == EntityType::Text) other = &part;
    }
    ASSERT_TRUE(other != nullptr);
    ASSERT_EQ(other->text_halign(), TextHAlign::Right);
    ASSERT_NEAR(other->rotation_rad(), std::atan2(-0.1, -10.0) + PI, 1e-12);

    led.points() = {{0.0, 0.0}, {0.0, 10.0}};
    const auto upright = Leader::explode(led);
    const CadEntity* side = nullptr;
    for (const auto& part : upright) {
        if (part.type() == EntityType::Text) side = &part;
    }
    ASSERT_TRUE(side != nullptr);
    ASSERT_EQ(side->text_halign(), TextHAlign::Left);
    ASSERT_NEAR(side->rotation_rad(), PI * 0.5, 1e-12);
    return true;
}

TEST_CASE(Leader_SkipsAZeroSegmentAndAZeroArrow) {
    CadEntity led;
    led.become(EntityType::Leader);
    led.points() = {{0.0, 0.0}, {0.0, 0.0}, {5.0, 0.0}};
    led.text_value() = "N";
    led.arrow_size() = 0.2;
    led.text_height() = 1.0;
    const auto parts = Leader::explode(led);
    int lines = 0;
    int arrows = 0;
    int notes = 0;
    for (const auto& part : parts) {
        if (part.type() == EntityType::Line) {
            ++lines;
            ASSERT_NEAR(part.end_pt().x, 5.0, 1e-9);
        } else if (part.type() == EntityType::Polyline) {
            ++arrows;
        } else if (part.type() == EntityType::Text) {
            ++notes;
        }
    }
    ASSERT_EQ(lines, 1);
    ASSERT_EQ(arrows, 0);
    ASSERT_EQ(notes, 1);

    led.points() = {{0.0, 0.0}, {4.0, 0.0}};
    led.arrow_size() = 0.0;
    led.text_value().clear();
    const auto bare = Leader::explode(led);
    ASSERT_EQ(bare.size(), std::size_t{1});
    ASSERT_EQ(bare[0].type(), EntityType::Line);

    CadEntity line;
    line.become(EntityType::Line);
    ASSERT_TRUE(Leader::explode(line).empty());
    return true;
}

TEST_CASE(Leader_DownwardVerticalNoteFlipsToPlusHalfPi) {
    // A downward vertical landing (0,0) -> (0,-10) has atan2 == -PI/2;
    // readable_text_angle folds it to +PI/2 and sets flip == true (Right).
    CadEntity led;
    led.become(EntityType::Leader);
    led.points() = {{0.0, 0.0}, {0.0, -10.0}};
    led.text_value() = "N";
    led.arrow_size() = 0.2;
    led.text_height() = 1.0;
    const auto parts = Leader::explode(led);
    const CadEntity* note = nullptr;
    for (const auto& part : parts) {
        if (part.type() == EntityType::Text) note = &part;
    }
    ASSERT_TRUE(note != nullptr);
    ASSERT_EQ(note->text_halign(), TextHAlign::Right);
    ASSERT_NEAR(note->rotation_rad(), PI * 0.5, 1e-12);
    return true;
}
