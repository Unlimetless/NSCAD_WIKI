// NSCAD 2D CAD Kernel - opaque field records
//
// A field is stored only when its key, value, and caps all pass.
// A failure is InvalidSemanticField and writes nothing. A ref that names
// no entity is stored. Text must be well-formed UTF-8 with no byte in
// 0x00..0x1F or 0x7F.
#include "test_framework.h"
#include "kernel.h"
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

SemanticValue int_value(std::int64_t i) {
    SemanticValue v;
    v.kind = SemanticKind::Int;
    v.i = i;
    return v;
}

SemanticValue real_value(double r) {
    SemanticValue v;
    v.kind = SemanticKind::Real;
    v.r = r;
    return v;
}

SemanticValue text_value(std::string text) {
    SemanticValue v;
    v.kind = SemanticKind::Text;
    v.text = std::move(text);
    return v;
}

SemanticValue ref_value(std::uint64_t ref) {
    SemanticValue v;
    v.kind = SemanticKind::Ref;
    v.ref = ref;
    return v;
}

SemanticValue list_value(std::vector<SemanticValue> items) {
    SemanticValue v;
    v.kind = SemanticKind::List;
    v.items = std::move(items);
    return v;
}

SemanticField field(std::string key, SemanticValue value) {
    return SemanticField{std::move(key), std::move(value)};
}

CadEntity segment(std::vector<SemanticField> fields) {
    CadEntity e;
    e.become(EntityType::Line);
    e.layer = "0";
    e.start_pt() = {0.0, 0.0};
    e.end_pt() = {4.0, 0.0};
    e.fields = std::move(fields);
    return e;
}

bool refused(CadEntity entity) {
    CadDatabase db;
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_EQ(db.add_entity(std::move(entity)), std::uint64_t{0});
    ASSERT_EQ(db.last_error(), KernelError::InvalidSemanticField);
    ASSERT_EQ(db.transaction_delta_count(), std::size_t{0});
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_EQ(db.size(), std::size_t{0});
    return true;
}

std::string key_of(std::size_t n) {
    std::string key(2, 'a');
    key[0] = static_cast<char>('a' + static_cast<int>(n / 26));
    key[1] = static_cast<char>('a' + static_cast<int>(n % 26));
    return key;
}

} // namespace

TEST_CASE(SemanticField_BadKeyAndCaps_Refused) {
    CadDatabase db;
    const std::uint64_t id = db.add_entity(segment({field("k1", int_value(1))}));
    ASSERT_TRUE(id != 0u);
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_EQ(db.get_entity(id)->fields.size(), std::size_t{1});
    ASSERT_EQ(db.get_entity(id)->fields[0].value.i, std::int64_t{1});

    // A missing target is stored. The top of the id space is in range.
    ASSERT_TRUE(db.add_entity(segment({field("host", ref_value(99))})) != 0u);
    ASSERT_TRUE(db.add_entity(segment({field("host", ref_value(policy::MAX_ENTITY_ID))})) != 0u);

    CadEntity prior = *db.get_entity(id);
    prior.fields.push_back(field("", int_value(0)));
    ASSERT_FALSE(db.update_entity(prior));
    ASSERT_EQ(db.last_error(), KernelError::InvalidSemanticField);
    ASSERT_EQ(db.get_entity(id)->fields.size(), std::size_t{1});
    ASSERT_EQ(db.get_entity(id)->fields[0].key, std::string("k1"));

    ASSERT_TRUE(refused(segment({field("", int_value(0))})));
    ASSERT_TRUE(refused(segment({field("a b", int_value(0))})));
    ASSERT_TRUE(refused(segment({field(std::string("a\""), int_value(0))})));
    ASSERT_TRUE(refused(segment({field(std::string("a\\"), int_value(0))})));
    ASSERT_TRUE(refused(segment({field(std::string("\xC3\xA9"), int_value(0))})));
    ASSERT_TRUE(refused(segment({field(std::string(65, 'a'), int_value(0))})));
    ASSERT_TRUE(db.add_entity(segment({field(std::string(64, 'b'), int_value(2))})) != 0u);

    ASSERT_TRUE(refused(segment({field("k1", int_value(1)), field("k1", int_value(2))})));

    SemanticValue nested = list_value({list_value({int_value(1)})});
    ASSERT_TRUE(refused(segment({field("ids", std::move(nested))})));

    ASSERT_TRUE(refused(segment({field("w", real_value(std::numeric_limits<double>::quiet_NaN()))})));
    ASSERT_TRUE(refused(segment({field("w", real_value(std::numeric_limits<double>::infinity()))})));
    ASSERT_TRUE(refused(segment({field("host", ref_value(policy::MAX_ENTITY_ID + 1))})));

    std::vector<SemanticField> many;
    many.reserve(65);
    for (std::size_t n = 0; n < 65; ++n) many.push_back(field(key_of(n), int_value(1)));
    ASSERT_TRUE(refused(segment(many)));
    many.pop_back();
    ASSERT_TRUE(db.add_entity(segment(std::move(many))) != 0u);

    std::vector<SemanticValue> items(257, int_value(1));
    ASSERT_TRUE(refused(segment({field("ids", list_value(std::move(items)))})));

    // 16+1+40+4096 and 16+1+40+3983 sum to 8193. One byte less is the cap.
    SemanticField under = field("b", text_value(std::string(3982, 'y')));
    SemanticField over = field("b", text_value(std::string(3983, 'y')));
    const SemanticField head = field("a", text_value(std::string(4096, 'x')));
    ASSERT_TRUE(db.add_entity(segment({head, under})) != 0u);
    ASSERT_TRUE(refused(segment({head, std::move(over)})));

    CadBlock blk;
    blk.name = "B";
    blk.fields.push_back(field("", int_value(1)));
    ASSERT_FALSE(db.add_block(blk));
    ASSERT_EQ(db.last_error(), KernelError::InvalidSemanticField);
    ASSERT_TRUE(db.get_block("B") == nullptr);
    blk.fields = {field("k1", int_value(3))};
    ASSERT_TRUE(db.add_block(blk));
    ASSERT_EQ(db.get_block("B")->fields.size(), std::size_t{1});
    ASSERT_EQ(db.get_block("B")->fields[0].value.i, std::int64_t{3});

    CadBlock child;
    child.name = "C";
    child.entities.push_back(segment({field("", int_value(1))}));
    ASSERT_FALSE(db.add_block(child));
    ASSERT_EQ(db.last_error(), KernelError::InvalidSemanticField);
    ASSERT_TRUE(db.get_block("C") == nullptr);
    return true;
}

TEST_CASE(SemanticField_TextControlOrBadUtf8_Refused) {
    CadDatabase db;
    ASSERT_TRUE(db.add_entity(segment({field("tag", text_value("k1"))})) != 0u);
    ASSERT_TRUE(db.add_entity(segment({field("tag", text_value("\xC2\xA9"))})) != 0u);

    const std::string bad[] = {
        std::string("a\x01"),
        std::string("a\x1F"),
        std::string("a\x7F"),
        std::string("\xC0\x80", 2),
        std::string("\xED\xA0\x80", 3),
        std::string("\xF4\x90\x80\x80", 4),
    };
    for (const std::string& text : bad) {
        ASSERT_TRUE(refused(segment({field("tag", text_value(text))})));
    }
    return true;
}

bool one_int(const CadEntity* entity, const char* key, std::int64_t i) {
    return entity != nullptr && entity->fields.size() == 1 && entity->fields[0].key == key &&
           entity->fields[0].value.kind == SemanticKind::Int && entity->fields[0].value.i == i;
}

CadEntity line_between(Point2D start, Point2D end, std::vector<SemanticField> fields) {
    CadEntity e = segment(std::move(fields));
    e.start_pt() = start;
    e.end_pt() = end;
    return e;
}

TEST_CASE(SemanticField_UndoUpdate_RestoresVector) {
    CadDatabase db;
    const std::uint64_t id = db.add_entity(segment({field("k1", int_value(1)), field("k2", int_value(2))}));
    ASSERT_TRUE(id != 0u);
    ASSERT_TRUE(db.begin_transaction());
    CadEntity next = *db.get_entity(id);
    next.fields = {field("k2", int_value(9))};
    ASSERT_TRUE(db.update_entity(next));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(one_int(db.get_entity(id), "k2", 9));
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.get_entity(id)->fields.size(), std::size_t{2});
    ASSERT_EQ(db.get_entity(id)->fields[0].key, std::string("k1"));
    ASSERT_EQ(db.get_entity(id)->fields[0].value.i, std::int64_t{1});
    ASSERT_EQ(db.get_entity(id)->fields[1].key, std::string("k2"));
    ASSERT_EQ(db.get_entity(id)->fields[1].value.i, std::int64_t{2});
    ASSERT_TRUE(db.redo());
    ASSERT_TRUE(one_int(db.get_entity(id), "k2", 9));
    return true;
}

TEST_CASE(SemanticField_CopySelection_RemapsInsideOnly) {
    CadDatabase db;
    const std::uint64_t a = db.add_entity(segment({}));
    const std::uint64_t b = db.add_entity(segment({
        field("peer", ref_value(a)),
        field("out", ref_value(99)),
        field("bag", list_value({ref_value(a), ref_value(0), ref_value(99), int_value(5)})),
    }));
    CadEntity a_ent = *db.get_entity(a);
    a_ent.fields = {field("peer", ref_value(b)), field("keep", int_value(1))};
    ASSERT_TRUE(db.update_entity(a_ent));

    SelectionSet both;
    both.add(a);
    both.add(b);
    ASSERT_TRUE(db.set_selection(std::move(both)));
    const std::size_t before = db.size();
    ASSERT_EQ(db.copy_selection({10.0, 0.0}), std::size_t{2});
    ASSERT_EQ(db.entities().size(), before + std::size_t{2});
    const CadEntity& copy_a = db.entities()[before];
    const CadEntity& copy_b = db.entities()[before + 1];
    ASSERT_EQ(copy_a.fields.size(), std::size_t{2});
    ASSERT_EQ(copy_a.fields[0].key, std::string("peer"));
    ASSERT_EQ(copy_a.fields[0].value.ref, copy_b.id);
    ASSERT_EQ(copy_a.fields[1].key, std::string("keep"));
    ASSERT_EQ(copy_a.fields[1].value.i, std::int64_t{1});
    ASSERT_EQ(copy_b.fields.size(), std::size_t{3});
    ASSERT_EQ(copy_b.fields[0].value.ref, copy_a.id);
    ASSERT_EQ(copy_b.fields[1].value.ref, std::uint64_t{99});
    ASSERT_EQ(copy_b.fields[2].value.items.size(), std::size_t{4});
    ASSERT_EQ(copy_b.fields[2].value.items[0].ref, copy_a.id);
    ASSERT_EQ(copy_b.fields[2].value.items[1].ref, std::uint64_t{0});
    ASSERT_EQ(copy_b.fields[2].value.items[2].ref, std::uint64_t{99});
    ASSERT_EQ(copy_b.fields[2].value.items[3].i, std::int64_t{5});
    ASSERT_EQ(db.get_entity(a)->fields[0].value.ref, b);
    ASSERT_EQ(db.get_entity(b)->fields[0].value.ref, a);
    ASSERT_EQ(db.get_entity(b)->fields[2].value.items[0].ref, a);

    CadDatabase only;
    const std::uint64_t oa = only.add_entity(segment({}));
    const std::uint64_t ob = only.add_entity(segment({field("peer", ref_value(oa)), field("out", ref_value(99))}));
    SelectionSet one;
    one.add(ob);
    ASSERT_TRUE(only.set_selection(std::move(one)));
    const std::size_t n = only.size();
    ASSERT_EQ(only.copy_selection({1.0, 0.0}), std::size_t{1});
    ASSERT_EQ(only.entities().size(), n + std::size_t{1});
    ASSERT_EQ(only.entities()[n].fields.size(), std::size_t{2});
    ASSERT_EQ(only.entities()[n].fields[0].value.ref, oa);
    ASSERT_EQ(only.entities()[n].fields[1].value.ref, std::uint64_t{99});
    ASSERT_EQ(only.get_entity(ob)->fields[0].value.ref, oa);
    return true;
}

TEST_CASE(SemanticField_Explode_CopiesDefinitionFieldsOnly) {
    CadDatabase db;
    CadBlock blk;
    blk.name = "B";
    blk.fields = {field("block", int_value(1))};
    blk.entities.push_back(segment({field("def", int_value(2))}));
    ASSERT_TRUE(db.add_block(std::move(blk)));
    const std::uint64_t ins = db.add_insert("B", {1.0, 2.0});
    ASSERT_TRUE(ins != 0u);
    CadEntity stored = *db.get_entity(ins);
    stored.fields = {field("ins", int_value(3))};
    ASSERT_TRUE(db.update_entity(stored));

    const auto parts = db.explode_insert(*db.get_entity(ins));
    ASSERT_EQ(parts.size(), std::size_t{1});
    ASSERT_TRUE(one_int(&parts[0], "def", 2));
    ASSERT_TRUE(one_int(db.get_entity(ins), "ins", 3));
    ASSERT_TRUE(one_int(&db.get_block("B")->entities[0], "def", 2));
    ASSERT_EQ(db.get_block("B")->fields[0].key, std::string("block"));
    ASSERT_EQ(db.get_block("B")->fields[0].value.i, std::int64_t{1});
    return true;
}

TEST_CASE(SemanticField_Offset_CopiesFields) {
    const auto tagged = [](CadEntity e) {
        e.fields = {field("k1", int_value(4))};
        return e;
    };
    CadDatabase db;
    const std::uint64_t line = db.add_entity(tagged(segment({})));
    const std::uint64_t open = db.add_entity(tagged([&] {
        CadEntity e;
        e.become(EntityType::Polyline);
        e.layer = "0";
        e.points() = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}};
        return e;
    }()));
    const std::uint64_t closed = db.add_entity(tagged([&] {
        CadEntity e;
        e.become(EntityType::Polyline);
        e.layer = "0";
        e.is_closed() = true;
        e.points() = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
        return e;
    }()));
    const std::uint64_t circle = db.add_entity(tagged([&] {
        CadEntity e;
        e.become(EntityType::Circle);
        e.layer = "0";
        e.center_pt() = {0.0, 0.0};
        e.radius() = 5.0;
        return e;
    }()));
    const std::uint64_t arc = db.add_entity(tagged([&] {
        CadEntity e;
        e.become(EntityType::Arc);
        e.layer = "0";
        e.center_pt() = {0.0, 0.0};
        e.radius() = 4.0;
        e.start_angle() = 0.0;
        e.end_angle() = PI * 0.5;
        return e;
    }()));
    for (const std::uint64_t src : {line, open, closed, circle, arc}) {
        ASSERT_TRUE(src != 0u);
        const std::vector<std::uint64_t> copies = db.offset_entity(src, 1.0);
        ASSERT_EQ(copies.size(), std::size_t{1});
        ASSERT_TRUE(one_int(db.get_entity(src), "k1", 4));
        ASSERT_TRUE(one_int(db.get_entity(copies[0]), "k1", 4));
    }
    return true;
}

TEST_CASE(SemanticField_FilletArc_StartsEmpty) {
    CadDatabase fillet_db;
    const std::uint64_t a = fillet_db.add_entity(line_between({0.0, 0.0}, {10.0, 0.0}, {field("a", int_value(1))}));
    const std::uint64_t b = fillet_db.add_entity(line_between({10.0, 0.0}, {10.0, 10.0}, {field("b", int_value(2))}));
    const std::uint64_t arc = fillet_db.fillet_lines(a, b, 1.0);
    ASSERT_TRUE(arc != 0u);
    ASSERT_TRUE(fillet_db.get_entity(arc)->type() == EntityType::Arc);
    ASSERT_TRUE(fillet_db.get_entity(arc)->fields.empty());
    ASSERT_TRUE(one_int(fillet_db.get_entity(a), "a", 1));
    ASSERT_TRUE(one_int(fillet_db.get_entity(b), "b", 2));

    CadDatabase chamfer_db;
    const std::uint64_t c = chamfer_db.add_entity(line_between({0.0, 0.0}, {10.0, 0.0}, {field("c", int_value(3))}));
    const std::uint64_t d = chamfer_db.add_entity(line_between({10.0, 0.0}, {10.0, 10.0}, {field("d", int_value(4))}));
    const std::uint64_t bridge = chamfer_db.chamfer_lines(c, d, 1.0, 1.0);
    ASSERT_TRUE(bridge != 0u);
    ASSERT_TRUE(chamfer_db.get_entity(bridge)->type() == EntityType::Line);
    ASSERT_TRUE(chamfer_db.get_entity(bridge)->fields.empty());
    ASSERT_TRUE(one_int(chamfer_db.get_entity(c), "c", 3));
    ASSERT_TRUE(one_int(chamfer_db.get_entity(d), "d", 4));
    return true;
}

TEST_CASE(SemanticField_DeleteTarget_RefStays) {
    CadDatabase db;
    const std::uint64_t target = db.add_entity(segment({}));
    const std::uint64_t host = db.add_entity(segment({
        field("r", ref_value(target)),
        field("bag", list_value({ref_value(target), int_value(1)})),
    }));
    ASSERT_TRUE(db.remove_entity(target));
    ASSERT_TRUE(db.get_entity(target) == nullptr);
    ASSERT_EQ(db.get_entity(host)->fields[0].value.ref, target);
    ASSERT_EQ(db.get_entity(host)->fields[1].value.items[0].ref, target);
    return true;
}

TEST_CASE(RemoveBlock_DropsBlockFields_UndoRestores) {
    CadDatabase db;
    CadBlock blk;
    blk.name = "B";
    blk.fields = {field("k1", int_value(9))};
    blk.entities.push_back(segment({}));
    ASSERT_TRUE(db.add_block(std::move(blk)));
    const std::uint64_t ins = db.add_insert("B");
    ASSERT_TRUE(ins != 0u);
    ASSERT_FALSE(db.remove_block("B"));
    ASSERT_EQ(db.last_error(), KernelError::BlockInUse);
    ASSERT_EQ(db.get_block("B")->fields[0].key, std::string("k1"));
    ASSERT_EQ(db.get_block("B")->fields[0].value.i, std::int64_t{9});
    ASSERT_TRUE(db.remove_entity(ins));
    ASSERT_TRUE(db.begin_transaction());
    ASSERT_TRUE(db.remove_block("B"));
    ASSERT_TRUE(db.commit_transaction());
    ASSERT_TRUE(db.get_block("B") == nullptr);
    ASSERT_TRUE(db.undo());
    ASSERT_EQ(db.get_block("B")->fields.size(), std::size_t{1});
    ASSERT_EQ(db.get_block("B")->fields[0].key, std::string("k1"));
    ASSERT_EQ(db.get_block("B")->fields[0].value.i, std::int64_t{9});
    return true;
}

TEST_CASE(SemanticField_BlockField_DanglingRefReported) {
    CadDatabase db;
    const std::uint64_t m1 = db.add_entity(segment({}));
    const std::uint64_t m2 = db.add_entity(segment({}));
    CadEntity first = *db.get_entity(m1);
    first.fields = {
        field("gone", ref_value(50)),
        field("zero", ref_value(0)),
        field("self", ref_value(m1)),
        field("bag", list_value({ref_value(0), ref_value(50), int_value(3), ref_value(1000)})),
    };
    ASSERT_TRUE(db.update_entity(first));
    CadEntity second = *db.get_entity(m2);
    second.fields = {field("blkent", ref_value(1000)), field("miss", ref_value(80))};
    ASSERT_TRUE(db.update_entity(second));

    CadBlock aa;
    aa.name = "aa";
    aa.fields = {field("bk", ref_value(50))};
    CadEntity child = segment({
        field("in", ref_value(m1)),
        field("out", ref_value(50)),
        field("peer", ref_value(1000)),
    });
    child.id = 1000;
    aa.entities.push_back(std::move(child));
    ASSERT_TRUE(db.add_block(std::move(aa)));

    CadBlock bb;
    bb.name = "bb";
    bb.fields = {field("only", ref_value(60))};
    ASSERT_TRUE(db.add_block(std::move(bb)));

    ASSERT_FALSE(db.remove_block("missing"));
    ASSERT_EQ(db.last_error(), KernelError::UnknownBlock);
    const std::vector<SemanticDanglingRef> refs = db.dangling_semantic_refs();
    ASSERT_EQ(db.last_error(), KernelError::UnknownBlock);
    ASSERT_EQ(db.size(), std::size_t{2});
    ASSERT_EQ(refs.size(), std::size_t{6});

    ASSERT_TRUE(refs[0].owner == SemanticOwner::Entity);
    ASSERT_TRUE(refs[0].block_name.empty());
    ASSERT_EQ(refs[0].entity_id, m1);
    ASSERT_EQ(refs[0].key, std::string("gone"));
    ASSERT_EQ(refs[0].ref, std::uint64_t{50});

    ASSERT_TRUE(refs[1].owner == SemanticOwner::Entity);
    ASSERT_TRUE(refs[1].block_name.empty());
    ASSERT_EQ(refs[1].entity_id, m1);
    ASSERT_EQ(refs[1].key, std::string("bag"));
    ASSERT_EQ(refs[1].ref, std::uint64_t{50});

    ASSERT_TRUE(refs[2].owner == SemanticOwner::Entity);
    ASSERT_TRUE(refs[2].block_name.empty());
    ASSERT_EQ(refs[2].entity_id, m2);
    ASSERT_EQ(refs[2].key, std::string("miss"));
    ASSERT_EQ(refs[2].ref, std::uint64_t{80});

    ASSERT_TRUE(refs[3].owner == SemanticOwner::Block);
    ASSERT_EQ(refs[3].block_name, std::string("aa"));
    ASSERT_EQ(refs[3].entity_id, std::uint64_t{0});
    ASSERT_EQ(refs[3].key, std::string("bk"));
    ASSERT_EQ(refs[3].ref, std::uint64_t{50});

    ASSERT_TRUE(refs[4].owner == SemanticOwner::Entity);
    ASSERT_EQ(refs[4].block_name, std::string("aa"));
    ASSERT_EQ(refs[4].entity_id, std::uint64_t{1000});
    ASSERT_EQ(refs[4].key, std::string("out"));
    ASSERT_EQ(refs[4].ref, std::uint64_t{50});

    ASSERT_TRUE(refs[5].owner == SemanticOwner::Block);
    ASSERT_EQ(refs[5].block_name, std::string("bb"));
    ASSERT_EQ(refs[5].entity_id, std::uint64_t{0});
    ASSERT_EQ(refs[5].key, std::string("only"));
    ASSERT_EQ(refs[5].ref, std::uint64_t{60});
    return true;
}

std::string line_document(const char* version, const char* fields) {
    std::string doc = std::string("{\"format\": \"nscad\", \"version\": \"") + version +
                      "\", \"entities\": [{\"id\": 1, \"type\": \"Line\", \"start_pt\": [0.0, 0.0], "
                      "\"end_pt\": [4.0, 0.0]";
    if (fields != nullptr) {
        doc += ", \"fields\": ";
        doc += fields;
    }
    doc += "}]}";
    return doc;
}

TEST_CASE(SemanticField_SaveLoadSave_ByteIdentical) {
    CadDatabase db;
    const std::uint64_t id = db.add_entity(segment({}));
    CadEntity stored = *db.get_entity(id);
    SemanticValue neg0;
    neg0.kind = SemanticKind::Real;
    neg0.r = -0.0;
    stored.fields = {
        field("z", int_value(1)),
        field("a", int_value(-2)),
        field("r", neg0),
        field("t", text_value("ok")),
        field("p", ref_value(id)),
        field("xs", list_value({int_value(1), ref_value(0), text_value("n")})),
    };
    ASSERT_TRUE(db.update_entity(stored));
    const std::string once = db.serialize();
    ASSERT_TRUE(once.find("\"key\": \"a\"") < once.find("\"key\": \"z\""));
    CadDatabase loaded;
    ASSERT_TRUE(loaded.deserialize(once));
    const std::string twice = loaded.serialize();
    ASSERT_EQ(once, twice);
    ASSERT_EQ(loaded.serialize(), twice);
    const std::vector<SemanticField>& back = loaded.get_entity(id)->fields;
    ASSERT_EQ(back.size(), std::size_t{6});
    ASSERT_EQ(back[0].key, std::string("a"));
    ASSERT_EQ(back[0].value.i, std::int64_t{-2});
    ASSERT_EQ(back[1].key, std::string("p"));
    ASSERT_EQ(back[1].value.ref, id);
    ASSERT_EQ(back[2].key, std::string("r"));
    ASSERT_TRUE(std::signbit(back[2].value.r));
    ASSERT_EQ(std::fpclassify(back[2].value.r), FP_ZERO);
    ASSERT_EQ(back[3].key, std::string("t"));
    ASSERT_EQ(back[3].value.text, std::string("ok"));
    ASSERT_EQ(back[4].key, std::string("xs"));
    ASSERT_EQ(back[4].value.items.size(), std::size_t{3});
    ASSERT_EQ(back[4].value.items[0].i, std::int64_t{1});
    ASSERT_EQ(back[4].value.items[1].ref, std::uint64_t{0});
    ASSERT_EQ(back[4].value.items[2].text, std::string("n"));
    ASSERT_EQ(back[5].key, std::string("z"));

    const std::string unsorted = line_document(
        "0.9.0",
        "[{\"key\": \"b\", \"kind\": \"int\", \"int\": 1}, {\"key\": \"a\", \"kind\": \"int\", \"int\": 2}]");
    CadDatabase refused;
    const PersistenceResult order = deserialize_database(refused, unsorted);
    ASSERT_FALSE(order.ok);
    ASSERT_TRUE(order.error == PersistenceError::CorruptEntity);
    ASSERT_TRUE(order.message.find("byte order") != std::string::npos);
    ASSERT_EQ(refused.size(), std::size_t{0});

    const std::string duplicate = line_document(
        "0.9.0",
        "[{\"key\": \"a\", \"kind\": \"int\", \"int\": 1}, {\"key\": \"a\", \"kind\": \"int\", \"int\": 2}]");
    const PersistenceResult again = deserialize_database(refused, duplicate);
    ASSERT_FALSE(again.ok);
    ASSERT_TRUE(again.error == PersistenceError::CorruptEntity);
    ASSERT_TRUE(again.message.find("unique key") != std::string::npos);
    return true;
}

TEST_CASE(BlockFields_SaveLoadSave_ByteIdentical) {
    CadDatabase db;
    CadBlock blk;
    blk.name = "B";
    blk.fields = {field("z", int_value(1)), field("a", text_value("block"))};
    blk.entities.push_back(segment({field("m", ref_value(0)), field("k", int_value(-2))}));
    ASSERT_TRUE(db.add_block(std::move(blk)));
    const std::string once = db.serialize();
    CadDatabase loaded;
    ASSERT_TRUE(loaded.deserialize(once));
    ASSERT_EQ(once, loaded.serialize());
    const CadBlock* back = loaded.get_block("B");
    ASSERT_TRUE(back != nullptr);
    ASSERT_EQ(back->fields.size(), std::size_t{2});
    ASSERT_EQ(back->fields[0].key, std::string("a"));
    ASSERT_EQ(back->fields[0].value.text, std::string("block"));
    ASSERT_EQ(back->fields[1].key, std::string("z"));
    ASSERT_EQ(back->entities.size(), std::size_t{1});
    ASSERT_EQ(back->entities[0].fields[0].key, std::string("k"));
    ASSERT_EQ(back->entities[0].fields[0].value.i, std::int64_t{-2});
    ASSERT_EQ(back->entities[0].fields[1].key, std::string("m"));
    ASSERT_EQ(back->entities[0].fields[1].value.ref, std::uint64_t{0});
    return true;
}

TEST_CASE(SemanticField_AbsentOnOldVersion_Empty) {
    for (const char* ver : {"0.8.0", "0.7.0", "0.6.0"}) {
        CadDatabase loaded;
        const PersistenceResult res = deserialize_database(loaded, line_document(ver, nullptr));
        ASSERT_TRUE(res.ok);
        ASSERT_TRUE(loaded.get_entity(1) != nullptr);
        ASSERT_TRUE(loaded.get_entity(1)->fields.empty());
        const std::string block = std::string("{\"format\": \"nscad\", \"version\": \"") + ver +
                                  "\", \"blocks\": [{\"name\": \"B\", \"entities\": [{\"type\": \"Line\", "
                                  "\"start_pt\": [0.0, 0.0], \"end_pt\": [1.0, 0.0]}]}]}";
        CadDatabase blocks;
        ASSERT_TRUE(deserialize_database(blocks, block).ok);
        ASSERT_TRUE(blocks.get_block("B")->fields.empty());
        ASSERT_TRUE(blocks.get_block("B")->entities[0].fields.empty());
    }
    CadDatabase current;
    const PersistenceResult missing = deserialize_database(current, line_document("0.9.0", nullptr));
    ASSERT_FALSE(missing.ok);
    ASSERT_TRUE(missing.error == PersistenceError::CorruptEntity);
    ASSERT_TRUE(missing.message.find("fields") != std::string::npos);
    const std::string bare_block =
        "{\"format\": \"nscad\", \"version\": \"0.9.0\", \"blocks\": [{\"name\": \"B\", \"entities\": []}]}";
    const PersistenceResult missing_block = deserialize_database(current, bare_block);
    ASSERT_FALSE(missing_block.ok);
    ASSERT_TRUE(missing_block.error == PersistenceError::CorruptBlock);
    ASSERT_EQ(current.size(), std::size_t{0});
    return true;
}

TEST_CASE(SemanticField_KeyOnOldVersion_Refused) {
    for (const char* ver : {"0.8.0", "0.7.0", "0.6.0"}) {
        CadDatabase loaded;
        loaded.add_line({0.0, 0.0}, {1.0, 0.0});
        const PersistenceResult res = deserialize_database(loaded, line_document(ver, "[]"));
        ASSERT_FALSE(res.ok);
        ASSERT_TRUE(res.error == PersistenceError::CorruptEntity);
        ASSERT_TRUE(res.message.find("unknown key 'fields'") != std::string::npos);
        ASSERT_EQ(loaded.size(), std::size_t{1});
        const std::string block = std::string("{\"format\": \"nscad\", \"version\": \"") + ver +
                                  "\", \"blocks\": [{\"name\": \"B\", \"fields\": []}]}";
        const PersistenceResult blocks = deserialize_database(loaded, block);
        ASSERT_FALSE(blocks.ok);
        ASSERT_TRUE(blocks.error == PersistenceError::CorruptBlock);
        ASSERT_TRUE(blocks.message.find("unknown key 'fields'") != std::string::npos);
        ASSERT_TRUE(loaded.get_block("B") == nullptr);
    }
    return true;
}

// Every integer in [-2^53, 2^53] is exact in a JSON number. The next
// integer is not: 2^53+1 is stored as 2^53, and 2^62+1 is stored as 2^62.
// INT64_MAX is not an int64 value of that double at all. Add and load both
// refuse those values. The endpoints themselves still round-trip.
constexpr std::int64_t kExactInt = std::int64_t{1} << 53;

std::string fields_doc(const char* fields) {
    return line_document("0.9.0", fields);
}

bool load_leaves_document(const std::string& doc) {
    CadDatabase db;
    db.add_line({0.0, 0.0}, {5.0, 5.0});
    const std::string before = db.serialize();
    const PersistenceResult r = deserialize_database(db, doc);
    return !r.ok && r.error == PersistenceError::CorruptEntity && !r.message.empty() &&
           db.last_error() == KernelError::PersistenceFailed && db.serialize() == before && db.size() == 1u;
}

const SemanticField* field_named(const std::vector<SemanticField>& fields, const char* key) {
    for (const SemanticField& field : fields) {
        if (field.key == key) return &field;
    }
    return nullptr;
}

TEST_CASE(SemanticField_IntPastExactRange_RefusedOnAdd) {
    const std::int64_t past[] = {
        kExactInt + 1,
        (std::int64_t{1} << 62) + 1,
        std::numeric_limits<std::int64_t>::max(),
        std::int64_t{1} << 54,
        std::numeric_limits<std::int64_t>::min(),
        -(kExactInt + 1),
    };
    for (const std::int64_t i : past) {
        ASSERT_TRUE(refused(segment({field("n", int_value(i))})));
        ASSERT_TRUE(refused(segment({field("xs", list_value({int_value(i)}))})));
        CadBlock blk;
        blk.name = "B";
        blk.fields = {field("n", int_value(i))};
        CadDatabase db;
        ASSERT_FALSE(db.add_block(blk));
        ASSERT_EQ(db.last_error(), KernelError::InvalidSemanticField);
        ASSERT_TRUE(db.get_block("B") == nullptr);
    }

    CadDatabase db;
    const std::uint64_t id = db.add_entity(segment({
        field("hi", int_value(kExactInt)),
        field("lo", int_value(-kExactInt)),
        field("top", int_value(kExactInt - 1)),
        field("xs", list_value({int_value(kExactInt), int_value(-kExactInt)})),
    }));
    ASSERT_TRUE(id != 0u);
    ASSERT_EQ(db.last_error(), KernelError::None);
    const CadEntity* stored_entity = db.get_entity(id);
    ASSERT_TRUE(stored_entity != nullptr);
    const std::vector<SemanticField>& stored = stored_entity->fields;
    const SemanticField* hi = field_named(stored, "hi");
    ASSERT_TRUE(hi != nullptr);
    ASSERT_EQ(hi->value.kind, SemanticKind::Int);
    ASSERT_EQ(hi->value.i, kExactInt);
    const SemanticField* lo = field_named(stored, "lo");
    ASSERT_TRUE(lo != nullptr);
    ASSERT_EQ(lo->value.kind, SemanticKind::Int);
    ASSERT_EQ(lo->value.i, -kExactInt);
    const SemanticField* top = field_named(stored, "top");
    ASSERT_TRUE(top != nullptr);
    ASSERT_EQ(top->value.kind, SemanticKind::Int);
    ASSERT_EQ(top->value.i, kExactInt - 1);
    const SemanticField* xs = field_named(stored, "xs");
    ASSERT_TRUE(xs != nullptr);
    ASSERT_EQ(xs->value.kind, SemanticKind::List);
    ASSERT_EQ(xs->value.items.size(), std::size_t{2});
    ASSERT_EQ(xs->value.items[0].kind, SemanticKind::Int);
    ASSERT_EQ(xs->value.items[0].i, kExactInt);
    ASSERT_EQ(xs->value.items[1].kind, SemanticKind::Int);
    ASSERT_EQ(xs->value.items[1].i, -kExactInt);
    return true;
}

TEST_CASE(SemanticField_IntPastExactRange_RefusedOnLoad) {
    const char* past[] = {
        "9007199254740993",
        "4611686018427387905",
        "9223372036854775807",
        "18014398509481984",
        "-9223372036854775808",
        "-9007199254740993",
    };
    for (const char* literal : past) {
        const std::string one = std::string("[{\"key\": \"n\", \"kind\": \"int\", \"int\": ") + literal + "}]";
        ASSERT_TRUE(load_leaves_document(fields_doc(one.c_str())));
        const std::string item = std::string("[{\"key\": \"xs\", \"kind\": \"list\", \"list\": [{\"kind\": \"int\", \"int\": ") +
                                  literal + "}]}]";
        ASSERT_TRUE(load_leaves_document(fields_doc(item.c_str())));
    }

    CadDatabase db;
    const std::uint64_t id = db.add_entity(segment({
        field("hi", int_value(kExactInt)),
        field("lo", int_value(-kExactInt)),
        field("xs", list_value({int_value(0), int_value(kExactInt - 1)})),
    }));
    ASSERT_TRUE(id != 0u);
    const std::string once = db.serialize();
    CadDatabase loaded;
    ASSERT_TRUE(loaded.deserialize(once));
    ASSERT_EQ(once, loaded.serialize());
    const CadEntity* loaded_entity = loaded.get_entity(id);
    ASSERT_TRUE(loaded_entity != nullptr);
    const std::vector<SemanticField>& back = loaded_entity->fields;
    const SemanticField* hi = field_named(back, "hi");
    ASSERT_TRUE(hi != nullptr);
    ASSERT_EQ(hi->value.kind, SemanticKind::Int);
    ASSERT_EQ(hi->value.i, kExactInt);
    const SemanticField* lo = field_named(back, "lo");
    ASSERT_TRUE(lo != nullptr);
    ASSERT_EQ(lo->value.kind, SemanticKind::Int);
    ASSERT_EQ(lo->value.i, -kExactInt);
    const SemanticField* xs = field_named(back, "xs");
    ASSERT_TRUE(xs != nullptr);
    ASSERT_EQ(xs->value.kind, SemanticKind::List);
    ASSERT_EQ(xs->value.items.size(), std::size_t{2});
    ASSERT_EQ(xs->value.items[0].kind, SemanticKind::Int);
    ASSERT_EQ(xs->value.items[0].i, std::int64_t{0});
    ASSERT_EQ(xs->value.items[1].kind, SemanticKind::Int);
    ASSERT_EQ(xs->value.items[1].i, kExactInt - 1);
    return true;
}

TEST_CASE(IntegerKeys_ExactValuesStillLoad) {
    CadDatabase db;
    CadLayer layer;
    layer.name = "A";
    layer.color_rgb = 0xFFFFFFu;
    ASSERT_TRUE(db.add_layer(layer));

    const std::uint64_t line_id = db.add_line({0.0, 0.0}, {2.0, 0.0}, "A", COLOR_BYLAYER);
    ASSERT_TRUE(line_id != 0u);
    const std::uint64_t other = db.add_line({0.0, 1.0}, {2.0, 1.0});
    ASSERT_TRUE(other != 0u);
    const std::uint64_t text_id =
        db.add_text({0.0, 0.0}, "T", 1.0, 0.0, TextHAlign::Center, TextVAlign::Top, "A", 0xFFFFFFu);
    ASSERT_TRUE(text_id != 0u);

    CadEntity dim;
    dim.become(EntityType::Dimension);
    dim.layer = "A";
    dim.color_rgb = COLOR_BYLAYER;
    dim.dim_type() = DimensionType::Ordinate;
    dim.ordinate_axis() = OrdinateAxis::X;
    dim.dim_precision() = 6;
    dim.origin1() = {0.0, 0.0};
    dim.origin2() = {5.0, 0.0};
    dim.dim_p1() = {0.0, 2.0};
    dim.dim_p2() = {5.0, 2.0};
    dim.ordinate_datum() = {0.0, 0.0};
    dim.measured_value() = 5.0;
    const std::uint64_t dim_id = db.add_entity(dim);
    ASSERT_TRUE(dim_id != 0u);

    DimStyle style;
    style.name = "P6";
    style.precision = 6;
    ASSERT_TRUE(db.add_dim_style(style));

    const std::uint64_t boundary = db.add_polyline({{0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}}, true);
    ASSERT_TRUE(boundary != 0u);
    HatchKernel hk;
    hk.pattern_id = "SOLID";
    hk.rule = HatchRule::NonZeroWinding;
    hk.flags = HATCH_SOLID | HATCH_DOUBLE;
    const std::uint64_t hatch_id = db.add_hatch_associative(hk, {boundary});
    ASSERT_TRUE(hatch_id != 0u);

    CadBlock blk;
    blk.name = "B";
    AttributeDef def;
    def.tag = "T";
    def.flags = ATTRIB_CONST | ATTRIB_VERIFY | ATTRIB_PRESET;
    def.text_height = 1.0;
    def.text_halign = TextHAlign::Center;
    def.text_valign = TextVAlign::Top;
    ASSERT_EQ(blk.add_attribute_def(def), 1u);
    ASSERT_TRUE(db.add_block(blk));
    CadEntity ins;
    ins.become(EntityType::Insert);
    ins.block_name() = "B";
    ins.color_rgb = COLOR_BYBLOCK;
    AttributeValue av;
    av.tag_def_id = 1;
    av.value = "v";
    ins.attribute_values().push_back(av);
    const std::uint64_t insert_id = db.add_entity(ins);
    ASSERT_TRUE(insert_id != 0u);

    Constraint parallel;
    parallel.kind = ConstraintKind::Parallel;
    parallel.entity_a = line_id;
    parallel.entity_b = other;
    ASSERT_TRUE(db.add_constraint(parallel));

    CadEntity cap;
    cap.become(EntityType::Line);
    cap.id = policy::MAX_ENTITY_ID;
    cap.layer = "A";
    cap.color_rgb = COLOR_BYLAYER;
    cap.start_pt() = {0.0, 3.0};
    cap.end_pt() = {1.0, 3.0};
    cap.fields = {field("n", int_value(kExactInt))};
    ASSERT_EQ(db.add_entity(cap), policy::MAX_ENTITY_ID);

    const std::string once = db.serialize();
    ASSERT_TRUE(once.find("\"next_id\": 9007199254740992") != std::string::npos);
    ASSERT_TRUE(once.find("\"id\": 9007199254740991") != std::string::npos);
    ASSERT_TRUE(once.find("\"color_rgb\": 16777215") != std::string::npos);
    ASSERT_TRUE(once.find("\"color_rgb\": 4294967295") != std::string::npos);
    ASSERT_TRUE(once.find("\"color_rgb\": 4294967294") != std::string::npos);
    ASSERT_TRUE(once.find("\"flags\": 7") != std::string::npos);
    ASSERT_TRUE(once.find("\"precision\": 6") != std::string::npos);
    ASSERT_TRUE(once.find("\"halign\": 1") != std::string::npos);
    ASSERT_TRUE(once.find("\"valign\": 3") != std::string::npos);
    ASSERT_TRUE(once.find("\"dim_type\": 4") != std::string::npos);
    ASSERT_TRUE(once.find("\"ordinate_axis\": 0") != std::string::npos);
    ASSERT_TRUE(once.find("\"rule\": 1") != std::string::npos);

    CadDatabase loaded;
    ASSERT_TRUE(loaded.deserialize(once));
    ASSERT_EQ(once, loaded.serialize());
    ASSERT_EQ(loaded.get_layer("A")->color_rgb, 0xFFFFFFu);
    ASSERT_EQ(loaded.get_entity(text_id)->color_rgb, 0xFFFFFFu);
    ASSERT_EQ(loaded.get_entity(text_id)->text_halign(), TextHAlign::Center);
    ASSERT_EQ(loaded.get_entity(text_id)->text_valign(), TextVAlign::Top);
    ASSERT_EQ(loaded.get_entity(dim_id)->color_rgb, COLOR_BYLAYER);
    ASSERT_EQ(loaded.get_entity(dim_id)->dim_type(), DimensionType::Ordinate);
    ASSERT_EQ(loaded.get_entity(dim_id)->ordinate_axis(), OrdinateAxis::X);
    ASSERT_EQ(static_cast<int>(loaded.get_entity(dim_id)->dim_precision()), 6);
    ASSERT_EQ(loaded.get_dim_style("P6")->precision, static_cast<std::uint8_t>(6));
    ASSERT_EQ(loaded.get_entity(hatch_id)->hatch().flags, HATCH_SOLID | HATCH_ASSOCIATIVE | HATCH_DOUBLE);
    ASSERT_EQ(loaded.get_entity(hatch_id)->hatch().rule, HatchRule::NonZeroWinding);
    ASSERT_EQ(loaded.get_entity(hatch_id)->hatch().boundary_ids.size(), std::size_t{1});
    ASSERT_EQ(loaded.get_entity(hatch_id)->hatch().boundary_ids[0], boundary);
    ASSERT_EQ(loaded.get_entity(line_id)->color_rgb, COLOR_BYLAYER);
    const CadBlock* back = loaded.get_block("B");
    ASSERT_TRUE(back != nullptr);
    ASSERT_EQ(back->attribute_defs.size(), std::size_t{1});
    ASSERT_EQ(back->attribute_defs[0].id, 1u);
    ASSERT_EQ(back->attribute_defs[0].flags, ATTRIB_CONST | ATTRIB_VERIFY | ATTRIB_PRESET);
    ASSERT_EQ(back->attribute_defs[0].text_halign, TextHAlign::Center);
    ASSERT_EQ(back->attribute_defs[0].text_valign, TextVAlign::Top);
    ASSERT_EQ(loaded.get_entity(insert_id)->color_rgb, COLOR_BYBLOCK);
    ASSERT_EQ(loaded.get_entity(insert_id)->attribute_values()[0].tag_def_id, 1u);
    ASSERT_EQ(loaded.constraints().size(), std::size_t{1});
    ASSERT_EQ(loaded.constraints().constraints()[0].entity_a, line_id);
    ASSERT_EQ(loaded.constraints().constraints()[0].entity_b, other);
    ASSERT_EQ(loaded.get_entity(policy::MAX_ENTITY_ID)->fields[0].value.i, kExactInt);
    ASSERT_EQ(loaded.add_line({0.0, 4.0}, {1.0, 4.0}), 0u);
    ASSERT_EQ(loaded.last_error(), KernelError::InvalidEntityId);
    return true;
}
