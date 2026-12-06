// NSCAD 2D CAD Kernel - Persistence Robustness Unit Tests
#include "test_framework.h"
#include "kernel.h"
#include <string>

using namespace nscad::kernel;

// 1. JSON Unicode escape decoding and lone surrogate rejection
TEST_CASE(Persistence_EscapeUnicode_RoundTripsUtf8) {
    CadDatabase db;

    // Document with \u0041 ('A') and \u00e7 (c-cedilla, UTF-8 \xc3\xa7)
    const std::string valid_json =
        "{\n"
        "  \"format\": \"nscad\",\n"
        "  \"version\": \"" + std::string(NSCAD_FORMAT_VERSION) + "\",\n"
        "  \"next_id\": 2,\n"
        "  \"layers\": [{\"name\": \"0\", \"color_rgb\": 16777215}],\n"
        "  \"blocks\": [],\n"
        "  \"entities\": [\n"
        "    {\n"
        "      \"id\": 1,\n"
        "      \"type\": \"Text\",\n"
        "      \"layer\": \"0\",\n"
        "      \"color_rgb\": 16777215,\n"
        "      \"insert\": [0.0, 0.0],\n"
        "      \"text\": \"\\u0041\\u00e7\",\n"
        "      \"height\": 2.5,\n"
        "      \"fields\": []\n"
        "    }\n"
        "  ]\n"
        "}\n";

    const auto res = deserialize_database(db, valid_json);
    ASSERT_TRUE(res.ok);
    const auto* ent = db.get_entity(1);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_EQ(ent->text_value(), std::string("A\xc3\xa7"));

    // Document with lone surrogate \uD800 must fail parse
    const std::string bad_surrogate =
        "{\n"
        "  \"format\": \"nscad\",\n"
        "  \"version\": \"" + std::string(NSCAD_FORMAT_VERSION) + "\",\n"
        "  \"next_id\": 2,\n"
        "  \"layers\": [{\"name\": \"0\", \"color_rgb\": 16777215}],\n"
        "  \"blocks\": [],\n"
        "  \"entities\": [\n"
        "    {\n"
        "      \"id\": 1,\n"
        "      \"type\": \"Text\",\n"
        "      \"layer\": \"0\",\n"
        "      \"color_rgb\": 16777215,\n"
        "      \"insert\": [0.0, 0.0],\n"
        "      \"text\": \"\\uD800\",\n"
        "      \"height\": 2.5\n"
        "    }\n"
        "  ]\n"
        "}\n";

    CadDatabase db_bad;
    const auto res_bad = deserialize_database(db_bad, bad_surrogate);
    ASSERT_FALSE(res_bad.ok);

    return true;
}

// 2. Strict exact match on NSCAD_FORMAT_VERSION
TEST_CASE(Persistence_FormatVersion_ExactMatchRequired) {
    CadDatabase db;

    // Matching format version succeeds
    const std::string good_doc =
        "{\n"
        "  \"format\": \"nscad\",\n"
        "  \"version\": \"" + std::string(NSCAD_FORMAT_VERSION) + "\",\n"
        "  \"next_id\": 1,\n"
        "  \"layers\": [],\n"
        "  \"blocks\": [],\n"
        "  \"entities\": []\n"
        "}\n";

    const auto res_good = deserialize_database(db, good_doc);
    ASSERT_TRUE(res_good.ok);

    // Mismatched format version fails with VersionMismatch
    const std::string wrong_ver_doc =
        "{\n"
        "  \"format\": \"nscad\",\n"
        "  \"version\": \"9.9.9\",\n"
        "  \"next_id\": 1,\n"
        "  \"layers\": [],\n"
        "  \"blocks\": [],\n"
        "  \"entities\": []\n"
        "}\n";

    const auto res_wrong = deserialize_database(db, wrong_ver_doc);
    ASSERT_FALSE(res_wrong.ok);
    ASSERT_TRUE(res_wrong.error == PersistenceError::VersionMismatch);

    return true;
}

// 3. Multi-byte UTF-8 BMP decoding (3-byte branch)
TEST_CASE(Persistence_EscapeUnicode_MultiByteBmp) {
    CadDatabase db;

    // \u20ac is Euro sign, encoded in UTF-8 as \xe2\x82\xac (3 bytes, cp >= 0x800)
    const std::string euro_json =
        "{\n"
        "  \"format\": \"nscad\",\n"
        "  \"version\": \"" + std::string(NSCAD_FORMAT_VERSION) + "\",\n"
        "  \"next_id\": 2,\n"
        "  \"layers\": [{\"name\": \"0\", \"color_rgb\": 16777215}],\n"
        "  \"blocks\": [],\n"
        "  \"entities\": [\n"
        "    {\n"
        "      \"id\": 1,\n"
        "      \"type\": \"Text\",\n"
        "      \"layer\": \"0\",\n"
        "      \"color_rgb\": 16777215,\n"
        "      \"insert\": [10.0, 20.0],\n"
        "      \"text\": \"Price: 100\\u20ac\",\n"
        "      \"height\": 3.0,\n"
        "      \"fields\": []\n"
        "    }\n"
        "  ]\n"
        "}\n";

    const auto res = deserialize_database(db, euro_json);
    ASSERT_TRUE(res.ok);
    const auto* ent = db.get_entity(1);
    ASSERT_TRUE(ent != nullptr);
    ASSERT_EQ(ent->text_value(), std::string("Price: 100\xe2\x82\xac"));

    return true;
}

// 4. Dual reader: exactly the current and the previous
//    format version are accepted, everything else is a VersionMismatch.
static std::string minimal_document_with_version(const std::string& version) {
    return std::string("{\n")
        + "  \"format\": \"nscad\",\n"
        + "  \"version\": \"" + version + "\",\n"
        + "  \"next_id\": 1,\n"
        + "  \"layers\": [],\n"
        + "  \"blocks\": [],\n"
        + "  \"entities\": []\n"
        + "}\n";
}

TEST_CASE(Persistence_Version_AcceptsCurrentAndPrevious) {
    CadDatabase db_current;
    const auto res_current =
        deserialize_database(db_current, minimal_document_with_version(NSCAD_FORMAT_VERSION));
    ASSERT_TRUE(res_current.ok);

    CadDatabase db_previous;
    const auto res_previous =
        deserialize_database(db_previous, minimal_document_with_version(NSCAD_FORMAT_VERSION_PREVIOUS));
    ASSERT_TRUE(res_previous.ok);

    return true;
}

TEST_CASE(Persistence_Version_RejectsOthers) {
    const char* const rejected[] = {"0.5.0", "0.11.0", "0.7", "0.7.0 ", ""};
    for (const char* const version : rejected) {
        CadDatabase db;
        const auto res = deserialize_database(db, minimal_document_with_version(version));
        ASSERT_FALSE(res.ok);
        ASSERT_TRUE(res.error == PersistenceError::VersionMismatch);
    }

    return true;
}

TEST_CASE(Persistence_Version_OldFileUpgradesOnSave) {
    CadDatabase db;
    const auto res =
        deserialize_database(db, minimal_document_with_version("0.6.0"));
    ASSERT_TRUE(res.ok);

    const std::string saved = serialize_database(db);
    ASSERT_TRUE(saved.find(NSCAD_FORMAT_VERSION) != std::string::npos);
    ASSERT_TRUE(saved.find("0.6.0") == std::string::npos);

    return true;
}

// The built-in defaults have a single source: a loaded
// document always has the same minimal tables as a new one, and
// save-load-save is byte-identical.
TEST_CASE(Persistence_RoundTrip_DefaultIdempotent) {
    CadDatabase a;
    const std::string s1 = serialize_database(a);

    CadDatabase b;
    ASSERT_TRUE(deserialize_database(b, s1).ok);

    ASSERT_TRUE(s1 == serialize_database(b));

    return true;
}

TEST_CASE(Persistence_RoundTrip_RichIdempotent) {
    CadDatabase a;

    CadTextStyle t;
    t.name = "V";
    t.width_factor = 0.8;
    t.is_vertical = true;
    t.is_backwards = true;
    t.is_upside_down = true;
    ASSERT_TRUE(a.add_text_style(t));

    DimStyle d;
    d.name = "D2";
    d.precision = 4;
    ASSERT_TRUE(a.add_dim_style(d));

    ASSERT_TRUE(a.add_linetype(CadLinetype{"MY", "x", {1.0, -0.5}, 1.5}));

    (void)a.add_line({0.0, 0.0}, {1.0, 1.0});

    const std::string s1 = serialize_database(a);

    CadDatabase b;
    ASSERT_TRUE(deserialize_database(b, s1).ok);
    const std::string s2 = serialize_database(b);

    CadDatabase c;
    ASSERT_TRUE(deserialize_database(c, s2).ok);
    const std::string s3 = serialize_database(c);

    ASSERT_TRUE(s1 == s2);
    ASSERT_TRUE(s2 == s3);

    const CadTextStyle* v = nullptr;
    for (const auto& style : b.text_styles()) {
        if (style.name == "V") {
            v = &style;
            break;
        }
    }
    ASSERT_TRUE(v != nullptr);
    ASSERT_TRUE(v->is_vertical);
    ASSERT_TRUE(v->is_backwards);
    ASSERT_TRUE(v->is_upside_down);

    return true;
}

TEST_CASE(Persistence_Load_MissingDefaultsRestored) {
    const std::string doc =
        std::string("{\n")
        + "  \"format\": \"nscad\",\n"
        + "  \"version\": \"0.7.0\",\n"
        + "  \"next_id\": 1,\n"
        + "  \"layers\": [{\"name\": \"A\"}],\n"
        + "  \"linetypes\": [{\"name\": \"X\", \"pattern\": [1, -1]}],\n"
        + "  \"text_styles\": [{\"name\": \"T\"}],\n"
        + "  \"dim_styles\": [{\"name\": \"D\"}],\n"
        + "  \"blocks\": [],\n"
        + "  \"entities\": []\n"
        + "}\n";

    CadDatabase db;
    ASSERT_TRUE(deserialize_database(db, doc).ok);

    ASSERT_TRUE(db.has_layer("0"));
    ASSERT_TRUE(db.has_layer("A"));
    ASSERT_TRUE(db.has_linetype("CONTINUOUS"));
    ASSERT_TRUE(db.has_linetype("X"));
    ASSERT_TRUE(db.has_text_style("STANDARD"));
    ASSERT_TRUE(db.has_text_style("T"));
    ASSERT_TRUE(db.has_dim_style("STANDARD"));
    ASSERT_TRUE(db.has_dim_style("D"));

    return true;
}
