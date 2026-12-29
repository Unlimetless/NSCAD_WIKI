// NSCAD 2D CAD Kernel - entities, layers, blocks (declarations only).
// Single-responsibility header: data containers. No database CRUD here.
// Modular CAD entity definitions.
#ifndef NSCAD_ENTITIES_HPP
#define NSCAD_ENTITIES_HPP

#include "geometry.hpp"
#include "limits.hpp"
#include "hatch.hpp"
#include "attribute.hpp"
#include "semantic.hpp"
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace nscad::kernel {

class CadDatabase;   // forward: CadEntity::bounds() takes a database pointer

// EntityType - APPENDED at the end (never reorder; raw ints stored by bridges).
enum class EntityType : uint8_t {
    Line = 0,
    Polyline,
    Arc,
    Circle,
    Text,
    Dimension,
    Ellipse,
    Insert,
    Hatch,
    Leader,
    MText
};

// Color/weight sentinels (AutoCAD ACI / ISO 13567)
inline constexpr uint32_t COLOR_BYLAYER = 0xFFFFFFFF;
inline constexpr uint32_t COLOR_BYBLOCK = 0xFFFFFFFE;
inline constexpr double  LINEWEIGHT_BYLAYER = -1.0;
inline constexpr double  LINEWEIGHT_BYBLOCK = -2.0;

// A line weight is a sentinel only when it is the sentinel value
// exactly: the sentinels are codes, not measurements, so there is no
// distance to be near them by. Written as two comparisons so a NaN is
// neither.
[[nodiscard]] constexpr bool line_weight_is_bylayer(double w) noexcept {
    return w <= LINEWEIGHT_BYLAYER && w >= LINEWEIGHT_BYLAYER;
}
[[nodiscard]] constexpr bool line_weight_is_byblock(double w) noexcept {
    return w <= LINEWEIGHT_BYBLOCK && w >= LINEWEIGHT_BYBLOCK;
}
inline constexpr const char* LAYER_DEFAULT = "0";


// DimensionType. Stored as an integer; new kinds are appended.
enum class DimensionType : uint8_t {
    Aligned = 0,
    Radial,
    Angular,
    Diameter,
    Ordinate
};

// Ordinate axis. DXF group 70 bit 64 marks X; a clear bit is Y.
enum class OrdinateAxis : uint8_t {
    X = 0,
    Y = 1
};

[[nodiscard]] inline double ordinate_value(const Point2D& datum, const Point2D& feature,
                                           OrdinateAxis axis) noexcept {
    return axis == OrdinateAxis::X ? feature.x - datum.x : feature.y - datum.y;
}

// Text alignment enums (TextHAlign/TextVAlign) live in geometry.hpp
// so AttributeDef can carry them without a circular include.

// CadLayer - ISO 13567 layer entry.
struct CadLayer {
    std::string name{};
    uint32_t color_rgb{0xFFFFFF};
    double line_weight{0.25};
    std::string line_type{"CONTINUOUS"};
    bool visible{true};
    bool locked{false};
    bool frozen{false};
    bool plottable{true};
    double transparency{0.0}; // [0.0, 1.0] (0.0 = fully opaque)

    [[nodiscard]] bool is_visible() const noexcept { return visible; }
    [[nodiscard]] bool is_selectable() const noexcept { return visible && !frozen && !locked; }
    [[nodiscard]] bool is_plottable() const noexcept { return plottable; }
};

// Common header plus one payload. The active alternative is the type.
// Alternative order matches EntityType (Line = 0 ... MText = 10).
struct LineData { Point2D start_pt{}; Point2D end_pt{}; };
struct PolylineData {
    bool is_closed{false};
    bool fill{false};
    std::vector<Point2D> points;
    std::vector<double> bulges;
};
struct ArcData {
    Point2D center_pt{};
    double radius{0.0};
    double start_angle{0.0};
    double end_angle{0.0};
};
struct CircleData { Point2D center_pt{}; double radius{0.0}; };
struct TextData {
    Point2D insert_pt{};
    std::string text_value{};
    double text_height{0.0};
    double rotation_rad{0.0};
    TextHAlign text_halign{TextHAlign::Left};
    TextVAlign text_valign{TextVAlign::Baseline};
};
struct MTextData {
    Point2D insert_pt{};
    std::string text_value{};
    double text_height{0.0};
    double mtext_width{0.0};
    double rotation_rad{0.0};
    TextHAlign text_halign{TextHAlign::Left};
    TextVAlign text_valign{TextVAlign::Baseline};
};
struct DimensionData {
    Point2D dim_p1{};
    Point2D dim_p2{};
    Point2D origin1{};
    Point2D origin2{};
    std::optional<Point2D> text_pt{};
    std::string text_override{};
    double measured_value{0.0};
    std::string dim_unit_suffix{};
    std::string dim_style_name{};
    Point2D ordinate_datum{};
    double text_height{0.0};
    double rotation_rad{0.0};
    DimensionType dim_type{DimensionType::Aligned};
    OrdinateAxis ordinate_axis{OrdinateAxis::Y};
    bool has_custom_text_rotation{false};
    bool text_is_auto{false};
    uint8_t dim_precision{2};
};
struct InsertData {
    std::string block_name{};
    Point2D insert_pt{};
    Point2D scale{1.0, 1.0};
    double rotation_rad{0.0};
    std::vector<AttributeValue> attribute_values{};
};
struct EllipseData {
    Point2D center_pt{};
    Point2D major_axis{};
    double axis_ratio{1.0};
    double start_angle{0.0};
    double end_angle{0.0};
};
struct LeaderData {
    std::string text_value{};
    double text_height{0.0};
    double arrow_size{0.20};
    std::vector<Point2D> points;
    std::vector<Point2D> leader_tips;
};

struct CadEntity {
    using Payload = std::variant<
        LineData, PolylineData, ArcData, CircleData, TextData, DimensionData,
        EllipseData, InsertData, HatchKernel, LeaderData, MTextData>;
    static_assert(std::variant_size_v<Payload> == 11);
    static_assert(std::is_same_v<std::variant_alternative_t<0, Payload>, LineData>);
    static_assert(std::is_same_v<std::variant_alternative_t<1, Payload>, PolylineData>);
    static_assert(std::is_same_v<std::variant_alternative_t<2, Payload>, ArcData>);
    static_assert(std::is_same_v<std::variant_alternative_t<3, Payload>, CircleData>);
    static_assert(std::is_same_v<std::variant_alternative_t<4, Payload>, TextData>);
    static_assert(std::is_same_v<std::variant_alternative_t<5, Payload>, DimensionData>);
    static_assert(std::is_same_v<std::variant_alternative_t<6, Payload>, EllipseData>);
    static_assert(std::is_same_v<std::variant_alternative_t<7, Payload>, InsertData>);
    static_assert(std::is_same_v<std::variant_alternative_t<8, Payload>, HatchKernel>);
    static_assert(std::is_same_v<std::variant_alternative_t<9, Payload>, LeaderData>);
    static_assert(std::is_same_v<std::variant_alternative_t<10, Payload>, MTextData>);
    static_assert(static_cast<std::size_t>(EntityType::Line) == 0);
    static_assert(static_cast<std::size_t>(EntityType::Polyline) == 1);
    static_assert(static_cast<std::size_t>(EntityType::Arc) == 2);
    static_assert(static_cast<std::size_t>(EntityType::Circle) == 3);
    static_assert(static_cast<std::size_t>(EntityType::Text) == 4);
    static_assert(static_cast<std::size_t>(EntityType::Dimension) == 5);
    static_assert(static_cast<std::size_t>(EntityType::Ellipse) == 6);
    static_assert(static_cast<std::size_t>(EntityType::Insert) == 7);
    static_assert(static_cast<std::size_t>(EntityType::Hatch) == 8);
    static_assert(static_cast<std::size_t>(EntityType::Leader) == 9);
    static_assert(static_cast<std::size_t>(EntityType::MText) == 10);

    uint64_t id{0};
    std::string layer{"0"};
    double line_weight{LINEWEIGHT_BYLAYER};
    std::string line_type{"BYLAYER"};
    uint32_t color_rgb{COLOR_BYLAYER};
    std::vector<SemanticField> fields{};

    [[nodiscard]] EntityType type() const noexcept {
        return static_cast<EntityType>(payload.index());
    }

    // Same type keeps the payload. Circle to arc keeps center and radius.
    // Circle or arc to ellipse keeps the center. Any other change starts
    // from that kind's default payload. A value that is not one of these
    // kinds leaves the payload as it is.
    void become(EntityType next) {
        if (type() == next) return;
        if (next == EntityType::Arc) {
            if (const CircleData* circle = std::get_if<CircleData>(&payload)) {
                ArcData arc;
                arc.center_pt = circle->center_pt;
                arc.radius = circle->radius;
                payload = std::move(arc);
                return;
            }
        } else if (next == EntityType::Ellipse) {
            const Point2D* kept = nullptr;
            if (const CircleData* circle = std::get_if<CircleData>(&payload)) kept = &circle->center_pt;
            else if (const ArcData* arc = std::get_if<ArcData>(&payload)) kept = &arc->center_pt;
            if (kept != nullptr) {
                EllipseData ellipse;
                ellipse.center_pt = *kept;
                payload = std::move(ellipse);
                return;
            }
        }
        switch (next) {
            case EntityType::Line: payload.emplace<LineData>(); break;
            case EntityType::Polyline: payload.emplace<PolylineData>(); break;
            case EntityType::Arc: payload.emplace<ArcData>(); break;
            case EntityType::Circle: payload.emplace<CircleData>(); break;
            case EntityType::Text: payload.emplace<TextData>(); break;
            case EntityType::Dimension: payload.emplace<DimensionData>(); break;
            case EntityType::Insert: payload.emplace<InsertData>(); break;
            case EntityType::Ellipse: payload.emplace<EllipseData>(); break;
            case EntityType::Hatch: payload.emplace<HatchKernel>(); break;
            case EntityType::Leader: payload.emplace<LeaderData>(); break;
            case EntityType::MText: payload.emplace<MTextData>(); break;
            default: return;
        }
    }

    template <class T>
    [[nodiscard]] T* try_as() noexcept { return std::get_if<T>(&payload); }
    template <class T>
    [[nodiscard]] const T* try_as() const noexcept { return std::get_if<T>(&payload); }

    [[nodiscard]] Bounds2D bounds(const CadDatabase* db = nullptr) const noexcept;

    Point2D& start_pt() noexcept { return one<LineData>(&LineData::start_pt); }
    const Point2D& start_pt() const noexcept { return one<LineData>(&LineData::start_pt); }
    Point2D& end_pt() noexcept { return one<LineData>(&LineData::end_pt); }
    const Point2D& end_pt() const noexcept { return one<LineData>(&LineData::end_pt); }
    bool& is_closed() noexcept { return one<PolylineData>(&PolylineData::is_closed); }
    const bool& is_closed() const noexcept { return one<PolylineData>(&PolylineData::is_closed); }
    bool& fill() noexcept { return one<PolylineData>(&PolylineData::fill); }
    const bool& fill() const noexcept { return one<PolylineData>(&PolylineData::fill); }
    std::vector<Point2D>& points() noexcept {
        if (auto* p = std::get_if<PolylineData>(&payload)) return p->points;
        if (auto* p = std::get_if<LeaderData>(&payload)) return p->points;
        std::abort();
    }
    const std::vector<Point2D>& points() const noexcept {
        if (const auto* p = std::get_if<PolylineData>(&payload)) return p->points;
        if (const auto* p = std::get_if<LeaderData>(&payload)) return p->points;
        std::abort();
    }
    std::vector<double>& bulges() noexcept { return one<PolylineData>(&PolylineData::bulges); }
    const std::vector<double>& bulges() const noexcept { return one<PolylineData>(&PolylineData::bulges); }
    Point2D& center_pt() noexcept {
        if (auto* p = std::get_if<CircleData>(&payload)) return p->center_pt;
        if (auto* p = std::get_if<ArcData>(&payload)) return p->center_pt;
        if (auto* p = std::get_if<EllipseData>(&payload)) return p->center_pt;
        std::abort();
    }
    const Point2D& center_pt() const noexcept {
        if (const auto* p = std::get_if<CircleData>(&payload)) return p->center_pt;
        if (const auto* p = std::get_if<ArcData>(&payload)) return p->center_pt;
        if (const auto* p = std::get_if<EllipseData>(&payload)) return p->center_pt;
        std::abort();
    }
    double& radius() noexcept {
        if (auto* p = std::get_if<CircleData>(&payload)) return p->radius;
        if (auto* p = std::get_if<ArcData>(&payload)) return p->radius;
        std::abort();
    }
    const double& radius() const noexcept {
        if (const auto* p = std::get_if<CircleData>(&payload)) return p->radius;
        if (const auto* p = std::get_if<ArcData>(&payload)) return p->radius;
        std::abort();
    }
    double& start_angle() noexcept {
        if (auto* p = std::get_if<ArcData>(&payload)) return p->start_angle;
        if (auto* p = std::get_if<EllipseData>(&payload)) return p->start_angle;
        std::abort();
    }
    const double& start_angle() const noexcept {
        if (const auto* p = std::get_if<ArcData>(&payload)) return p->start_angle;
        if (const auto* p = std::get_if<EllipseData>(&payload)) return p->start_angle;
        std::abort();
    }
    double& end_angle() noexcept {
        if (auto* p = std::get_if<ArcData>(&payload)) return p->end_angle;
        if (auto* p = std::get_if<EllipseData>(&payload)) return p->end_angle;
        std::abort();
    }
    const double& end_angle() const noexcept {
        if (const auto* p = std::get_if<ArcData>(&payload)) return p->end_angle;
        if (const auto* p = std::get_if<EllipseData>(&payload)) return p->end_angle;
        std::abort();
    }
    Point2D& insert_pt() noexcept {
        if (auto* p = std::get_if<TextData>(&payload)) return p->insert_pt;
        if (auto* p = std::get_if<MTextData>(&payload)) return p->insert_pt;
        if (auto* p = std::get_if<InsertData>(&payload)) return p->insert_pt;
        std::abort();
    }
    const Point2D& insert_pt() const noexcept {
        if (const auto* p = std::get_if<TextData>(&payload)) return p->insert_pt;
        if (const auto* p = std::get_if<MTextData>(&payload)) return p->insert_pt;
        if (const auto* p = std::get_if<InsertData>(&payload)) return p->insert_pt;
        std::abort();
    }
    std::string& text_value() noexcept {
        if (auto* p = std::get_if<TextData>(&payload)) return p->text_value;
        if (auto* p = std::get_if<MTextData>(&payload)) return p->text_value;
        if (auto* p = std::get_if<LeaderData>(&payload)) return p->text_value;
        std::abort();
    }
    const std::string& text_value() const noexcept {
        if (const auto* p = std::get_if<TextData>(&payload)) return p->text_value;
        if (const auto* p = std::get_if<MTextData>(&payload)) return p->text_value;
        if (const auto* p = std::get_if<LeaderData>(&payload)) return p->text_value;
        std::abort();
    }
    double& text_height() noexcept {
        if (auto* p = std::get_if<TextData>(&payload)) return p->text_height;
        if (auto* p = std::get_if<MTextData>(&payload)) return p->text_height;
        if (auto* p = std::get_if<DimensionData>(&payload)) return p->text_height;
        if (auto* p = std::get_if<LeaderData>(&payload)) return p->text_height;
        std::abort();
    }
    const double& text_height() const noexcept {
        if (const auto* p = std::get_if<TextData>(&payload)) return p->text_height;
        if (const auto* p = std::get_if<MTextData>(&payload)) return p->text_height;
        if (const auto* p = std::get_if<DimensionData>(&payload)) return p->text_height;
        if (const auto* p = std::get_if<LeaderData>(&payload)) return p->text_height;
        std::abort();
    }
    double& rotation_rad() noexcept {
        if (auto* p = std::get_if<TextData>(&payload)) return p->rotation_rad;
        if (auto* p = std::get_if<MTextData>(&payload)) return p->rotation_rad;
        if (auto* p = std::get_if<InsertData>(&payload)) return p->rotation_rad;
        if (auto* p = std::get_if<DimensionData>(&payload)) return p->rotation_rad;
        std::abort();
    }
    const double& rotation_rad() const noexcept {
        if (const auto* p = std::get_if<TextData>(&payload)) return p->rotation_rad;
        if (const auto* p = std::get_if<MTextData>(&payload)) return p->rotation_rad;
        if (const auto* p = std::get_if<InsertData>(&payload)) return p->rotation_rad;
        if (const auto* p = std::get_if<DimensionData>(&payload)) return p->rotation_rad;
        std::abort();
    }
    TextHAlign& text_halign() noexcept {
        if (auto* p = std::get_if<TextData>(&payload)) return p->text_halign;
        if (auto* p = std::get_if<MTextData>(&payload)) return p->text_halign;
        std::abort();
    }
    const TextHAlign& text_halign() const noexcept {
        if (const auto* p = std::get_if<TextData>(&payload)) return p->text_halign;
        if (const auto* p = std::get_if<MTextData>(&payload)) return p->text_halign;
        std::abort();
    }
    TextVAlign& text_valign() noexcept {
        if (auto* p = std::get_if<TextData>(&payload)) return p->text_valign;
        if (auto* p = std::get_if<MTextData>(&payload)) return p->text_valign;
        std::abort();
    }
    const TextVAlign& text_valign() const noexcept {
        if (const auto* p = std::get_if<TextData>(&payload)) return p->text_valign;
        if (const auto* p = std::get_if<MTextData>(&payload)) return p->text_valign;
        std::abort();
    }
    double& mtext_width() noexcept { return one<MTextData>(&MTextData::mtext_width); }
    const double& mtext_width() const noexcept { return one<MTextData>(&MTextData::mtext_width); }
    Point2D& major_axis() noexcept { return one<EllipseData>(&EllipseData::major_axis); }
    const Point2D& major_axis() const noexcept { return one<EllipseData>(&EllipseData::major_axis); }
    double& axis_ratio() noexcept { return one<EllipseData>(&EllipseData::axis_ratio); }
    const double& axis_ratio() const noexcept { return one<EllipseData>(&EllipseData::axis_ratio); }
    std::string& block_name() noexcept { return one<InsertData>(&InsertData::block_name); }
    const std::string& block_name() const noexcept { return one<InsertData>(&InsertData::block_name); }
    Point2D& scale() noexcept { return one<InsertData>(&InsertData::scale); }
    const Point2D& scale() const noexcept { return one<InsertData>(&InsertData::scale); }
    std::vector<AttributeValue>& attribute_values() noexcept {
        return one<InsertData>(&InsertData::attribute_values);
    }
    const std::vector<AttributeValue>& attribute_values() const noexcept {
        return one<InsertData>(&InsertData::attribute_values);
    }
    std::vector<Point2D>& leader_tips() noexcept { return one<LeaderData>(&LeaderData::leader_tips); }
    const std::vector<Point2D>& leader_tips() const noexcept {
        return one<LeaderData>(&LeaderData::leader_tips);
    }
    double& arrow_size() noexcept { return one<LeaderData>(&LeaderData::arrow_size); }
    const double& arrow_size() const noexcept { return one<LeaderData>(&LeaderData::arrow_size); }
    HatchKernel& hatch() noexcept {
        if (auto* p = std::get_if<HatchKernel>(&payload)) return *p;
        std::abort();
    }
    const HatchKernel& hatch() const noexcept {
        if (const auto* p = std::get_if<HatchKernel>(&payload)) return *p;
        std::abort();
    }
    Point2D& origin1() noexcept { return one<DimensionData>(&DimensionData::origin1); }
    const Point2D& origin1() const noexcept { return one<DimensionData>(&DimensionData::origin1); }
    Point2D& origin2() noexcept { return one<DimensionData>(&DimensionData::origin2); }
    const Point2D& origin2() const noexcept { return one<DimensionData>(&DimensionData::origin2); }
    Point2D& dim_p1() noexcept { return one<DimensionData>(&DimensionData::dim_p1); }
    const Point2D& dim_p1() const noexcept { return one<DimensionData>(&DimensionData::dim_p1); }
    Point2D& dim_p2() noexcept { return one<DimensionData>(&DimensionData::dim_p2); }
    const Point2D& dim_p2() const noexcept { return one<DimensionData>(&DimensionData::dim_p2); }
    std::optional<Point2D>& text_pt() noexcept { return one<DimensionData>(&DimensionData::text_pt); }
    const std::optional<Point2D>& text_pt() const noexcept {
        return one<DimensionData>(&DimensionData::text_pt);
    }
    bool& has_custom_text_rotation() noexcept {
        return one<DimensionData>(&DimensionData::has_custom_text_rotation);
    }
    const bool& has_custom_text_rotation() const noexcept {
        return one<DimensionData>(&DimensionData::has_custom_text_rotation);
    }
    std::string& text_override() noexcept { return one<DimensionData>(&DimensionData::text_override); }
    const std::string& text_override() const noexcept {
        return one<DimensionData>(&DimensionData::text_override);
    }
    double& measured_value() noexcept { return one<DimensionData>(&DimensionData::measured_value); }
    const double& measured_value() const noexcept {
        return one<DimensionData>(&DimensionData::measured_value);
    }
    bool& text_is_auto() noexcept { return one<DimensionData>(&DimensionData::text_is_auto); }
    const bool& text_is_auto() const noexcept { return one<DimensionData>(&DimensionData::text_is_auto); }
    DimensionType& dim_type() noexcept { return one<DimensionData>(&DimensionData::dim_type); }
    const DimensionType& dim_type() const noexcept { return one<DimensionData>(&DimensionData::dim_type); }
    OrdinateAxis& ordinate_axis() noexcept { return one<DimensionData>(&DimensionData::ordinate_axis); }
    const OrdinateAxis& ordinate_axis() const noexcept {
        return one<DimensionData>(&DimensionData::ordinate_axis);
    }
    Point2D& ordinate_datum() noexcept { return one<DimensionData>(&DimensionData::ordinate_datum); }
    const Point2D& ordinate_datum() const noexcept {
        return one<DimensionData>(&DimensionData::ordinate_datum);
    }
    uint8_t& dim_precision() noexcept { return one<DimensionData>(&DimensionData::dim_precision); }
    const uint8_t& dim_precision() const noexcept {
        return one<DimensionData>(&DimensionData::dim_precision);
    }
    std::string& dim_unit_suffix() noexcept { return one<DimensionData>(&DimensionData::dim_unit_suffix); }
    const std::string& dim_unit_suffix() const noexcept {
        return one<DimensionData>(&DimensionData::dim_unit_suffix);
    }
    std::string& dim_style_name() noexcept { return one<DimensionData>(&DimensionData::dim_style_name); }
    const std::string& dim_style_name() const noexcept {
        return one<DimensionData>(&DimensionData::dim_style_name);
    }

private:
    Payload payload{};

    template <class Alt, class M>
    M& one(M Alt::* member) noexcept {
        if (auto* p = std::get_if<Alt>(&payload)) return p->*member;
        std::abort();
    }
    template <class Alt, class M>
    const M& one(M Alt::* member) const noexcept {
        if (const auto* p = std::get_if<Alt>(&payload)) return p->*member;
        std::abort();
    }
};

// BlockTable - case-insensitive name lookup, std::map for deterministic order.
// Note: cache fields are `mutable` because CadBlock::local_bounds() is const;
// the cache is single-threaded only.
struct CadBlock {
    std::string name{};
    Point2D base_point{0.0, 0.0};
    std::vector<CadEntity> entities;
    std::string description{};   // DXF block description
    // ATTDEF templates (block-local) + management API. Ids are
    // block-local and never recycled; attribute_defs is public so value-type
    // copies and persistence can restore it wholesale.
    // An ATTDEF id lies in [1, policy::MAX_ENTITY_ID]
    // and is unique in its block; add_block and load reject any other table
    // (InvalidAttributeDefId / CorruptBlock). add_attribute_def issues
    // next_attribute_def_id(); once that id would pass MAX_ENTITY_ID it
    // returns 0 and reports InvalidAttributeDefId. The counter never wraps
    // to the reserved id 0 and never issues an id already in attribute_defs.
    // add_attribute_def also refuses a definition that breaks the
    // ATTDEF rule of add_block (InvalidAttributeDef, nothing added, no id
    // used): see detail::attribute_def_error and CadDatabase::add_block.
    std::vector<AttributeDef> attribute_defs;
    // Opaque records on the block itself. They are not copied onto
    // the entities produced by exploding an insert of this block.
    std::vector<SemanticField> fields{};
    uint64_t add_attribute_def(AttributeDef def);
    uint64_t add_attribute_def(AttributeDef def, KernelError& error);
    bool remove_attribute_def(uint64_t def_id);
    [[nodiscard]] std::optional<AttributeDef> get_attribute_def(uint64_t def_id) const;
    [[nodiscard]] std::optional<AttributeDef> find_attribute_def(std::string_view tag) const;
    [[nodiscard]] std::size_t attribute_def_count() const noexcept { return attribute_defs.size(); }
    /// The id the next add_attribute_def issues: above
    /// every id this block issued and above every id in attribute_defs
    /// (pushed directly or loaded). MAX_ENTITY_ID + 1 = id space exhausted.
    /// Format 0.10.0 stores this value. An older file has none; load uses
    /// one past the highest id that file still contains.
    [[nodiscard]] uint64_t next_attribute_def_id() const noexcept;
    /// Raises the issued-id counter. A value that is not higher than the
    /// current counter, or that is above MAX_ENTITY_ID + 1, is ignored, so
    /// this cannot recycle an id. Load calls it only after the stored
    /// high-water has been checked against the definitions.
    void restore_attribute_def_high_water(uint64_t next) noexcept;

    // Cache state for local_bounds() - single-threaded use only.
    // Thread-safety note: CadBlock/CadDatabase caches are single-threaded by design.
    // Concurrent evaluations across multiple threads require external synchronization.
    mutable Bounds2D cached_bounds_{};
    mutable bool bounds_dirty_{true};
    mutable uint64_t cached_epoch_{0};

    /// One level of nested INSERT; deeper inserts count as their insert
    /// point. Never recurses, so block cycles are safe.
    [[nodiscard]] Bounds2D local_bounds(const CadDatabase* db = nullptr) const noexcept;
    void invalidate_bounds() noexcept { bounds_dirty_ = true; }

private:
    // ATTDEF id counter (never recycled).
    // Private, so it can only grow through add_attribute_def or
    // restore_attribute_def_high_water. It saturates at MAX_ENTITY_ID + 1
    // instead of wrapping. The file stores next_attribute_def_id().
    uint64_t next_attr_def_id_{1};
};

// BlockNameLess - ASCII case-insensitive comparison for AutoCAD compatibility.
struct BlockNameLess {
    [[nodiscard]] bool operator()(const std::string& a, const std::string& b) const noexcept;
};

using BlockTable = std::map<std::string, CadBlock, BlockNameLess>;

} // namespace nscad::kernel

#endif // NSCAD_ENTITIES_HPP
