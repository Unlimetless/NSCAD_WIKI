// NSCAD 2D CAD Kernel - entity-creation API.
// All `add_*` functions (add_line, add_polyline, add_arc, add_circle,
// add_text, add_dimension, add_insert, add_ellipse, add_leader, add_hatch).
// Each routes through valid_entity(entity, true) and register_entity(entity).
// This file owns ONE responsibility: turning a typed request into a
// stored CadEntity.
#include "nscad/database.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/hatch.hpp"
#include "nscad/leader.hpp"
#include "nscad/mtext.hpp"
#include "internal/hatch_curve.hpp"
#include "internal/refint.hpp"
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace nscad::kernel {

uint64_t CadDatabase::add_line(const Point2D& start, const Point2D& end,
                               const std::string& layer, uint32_t color) {
    CadEntity entity;
    entity.become(EntityType::Line);
    entity.layer = layer;
    entity.color_rgb = color;
    entity.start_pt() = start;
    entity.end_pt() = end;
    if (!valid_entity(entity, true)) {
        return 0;
    }
    if (!register_entity(entity)) {
        return 0;
    }
    return entities_.back().id;
}

uint64_t CadDatabase::add_polyline(std::vector<Point2D> pts, bool closed,
                                   const std::string& layer, uint32_t color) {
    return add_polyline(std::move(pts), std::vector<double>{}, closed, layer, color);
}

uint64_t CadDatabase::add_polyline(std::vector<Point2D> pts, std::vector<double> bulges, bool closed,
                                   const std::string& layer, uint32_t color) {
    CadEntity entity;
    entity.become(EntityType::Polyline);
    entity.layer = layer;
    entity.color_rgb = color;
    entity.points() = std::move(pts);
    entity.bulges() = std::move(bulges);
    entity.is_closed() = closed;
    if (!valid_entity(entity, true)) {
        return 0;
    }
    if (!register_entity(entity)) {
        return 0;
    }
    return entities_.back().id;
}

uint64_t CadDatabase::add_polyline_vertices(const std::vector<Vertex2D>& vertices, bool closed,
                                           const std::string& layer, uint32_t color) {
    if (vertices.size() < 2) {
        last_error_ = KernelError::DegeneratePolyline;
        return 0;
    }
    std::vector<Point2D> pts;
    std::vector<double> bgs;
    pts.reserve(vertices.size());
    bgs.reserve(vertices.size());
    bool has_bulge = false;
    for (const auto& v : vertices) {
        if (!valid_point(v.pt) || !std::isfinite(v.bulge)) {
            last_error_ = KernelError::InvalidCoordinates;
            return 0;
        }
        pts.push_back(v.pt);
        bgs.push_back(v.bulge);
        // Only an all-zero list is dropped (it means the same as
        // no list). A small bulge is kept: a scale can make it an arc.
        if (std::fpclassify(v.bulge) != FP_ZERO) has_bulge = true;
    }
    if (!has_bulge) bgs.clear();
    return add_polyline(std::move(pts), std::move(bgs), closed, layer, color);
}

uint64_t CadDatabase::add_arc(const Point2D& center, double radius,
                              double start_angle, double end_angle,
                              const std::string& layer, uint32_t color) {
    CadEntity entity;
    entity.become(EntityType::Arc);
    entity.layer = layer;
    entity.color_rgb = color;
    entity.center_pt() = center;
    entity.radius() = radius;
    entity.start_angle() = start_angle;
    entity.end_angle() = end_angle;
    if (!valid_entity(entity, true)) {
        return 0;
    }
    if (!register_entity(entity)) {
        return 0;
    }
    return entities_.back().id;
}

uint64_t CadDatabase::add_circle(const Point2D& center, double radius,
                                 const std::string& layer, uint32_t color) {
    CadEntity entity;
    entity.become(EntityType::Circle);
    entity.layer = layer;
    entity.color_rgb = color;
    entity.center_pt() = center;
    entity.radius() = radius;
    if (!valid_entity(entity, true)) {
        return 0;
    }
    if (!register_entity(entity)) {
        return 0;
    }
    return entities_.back().id;
}

uint64_t CadDatabase::add_mtext(const Point2D& insert, const std::string& text,
                               double height, double width, double rotation,
                               TextHAlign halign, TextVAlign valign,
                               const std::string& layer, uint32_t color) {
    // Exactly +0.0 height selects the default; width 0 means no
    // wrap. Every other value is checked by entity_error, never repaired.
    if (std::fpclassify(height) == FP_ZERO && !std::signbit(height)) height = MText::DEFAULT_TEXT_HEIGHT;
    if (std::fpclassify(width) == FP_ZERO && std::signbit(width)) {
        last_error_ = KernelError::InvalidCoordinates;
        return 0;
    }
    CadEntity entity;
    entity.become(EntityType::MText);
    entity.layer = layer;
    entity.color_rgb = color;
    entity.insert_pt() = insert;
    entity.text_value() = text;
    entity.text_height() = height;
    entity.mtext_width() = width;
    entity.rotation_rad() = rotation;
    entity.text_halign() = halign;
    entity.text_valign() = valign;
    if (!valid_entity(entity, true)) {
        return 0;
    }
    if (!register_entity(entity)) {
        return 0;
    }
    return entities_.back().id;
}

uint64_t CadDatabase::add_text(const Point2D& insert, const std::string& text,
                               double height, double rotation,
                               TextHAlign halign, TextVAlign valign,
                               const std::string& layer, uint32_t color) {
    CadEntity entity;
    entity.become(EntityType::Text);
    entity.layer = layer;
    entity.color_rgb = color;
    entity.insert_pt() = insert;
    entity.text_value() = text;
    entity.text_height() = height;
    entity.rotation_rad() = rotation;
    entity.text_halign() = halign;
    entity.text_valign() = valign;
    if (!valid_entity(entity, true)) {
        return 0;
    }
    if (!register_entity(entity)) {
        return 0;
    }
    return entities_.back().id;
}

uint64_t CadDatabase::add_dimension(const Point2D& p1, const Point2D& p2,
                                    const Point2D& text_pt,
                                    const std::string& text_override,
                                    DimensionType dim_type,
                                    const std::string& layer,
                                    uint32_t color) {
    CadEntity entity;
    entity.become(EntityType::Dimension);
    entity.layer = layer;
    entity.color_rgb = color;
    entity.dim_type() = dim_type;
    entity.dim_p1() = p1;
    entity.dim_p2() = p2;
    entity.origin1() = p1;
    entity.origin2() = p2;
    entity.text_pt() = text_pt;
    entity.text_override() = text_override;
    entity.measured_value() = p1.distance_to(p2);
    if (!valid_entity(entity, true)) {
        return 0;
    }
    if (!register_entity(entity)) {
        return 0;
    }
    return entities_.back().id;
}

uint64_t CadDatabase::add_insert(const std::string& block_name, const Point2D& at,
                                 const Point2D& scl, double rot,
                                 const std::string& layer, uint32_t color) {
    const auto blk_it = block_table_.find(block_name);
    if (blk_it == block_table_.end()) {
        last_error_ = KernelError::UnknownBlock;
        return 0;
    }
    CadEntity entity;
    entity.become(EntityType::Insert);
    entity.layer = layer;
    entity.color_rgb = color;
    entity.block_name() = blk_it->first;
    entity.insert_pt() = at;
    entity.scale() = scl;
    entity.rotation_rad() = rot;
    if (!valid_entity(entity, true)) {
        return 0;
    }
    if (!register_entity(entity)) {
        return 0;
    }
    return entities_.back().id;
}

uint64_t CadDatabase::add_ellipse(const Point2D& center, const Point2D& maj_axis,
                                  double ratio,
                                  double start_angle, double end_angle,
                                  const std::string& layer, uint32_t color) {
    CadEntity entity;
    entity.become(EntityType::Ellipse);
    entity.layer = layer;
    entity.color_rgb = color;
    entity.center_pt() = center;
    entity.major_axis() = maj_axis;
    entity.axis_ratio() = ratio;
    entity.start_angle() = start_angle;
    entity.end_angle() = end_angle;
    if (!valid_entity(entity, true)) {
        return 0;
    }
    if (!register_entity(entity)) {
        return 0;
    }
    return entities_.back().id;
}

uint64_t CadDatabase::add_leader(std::vector<Point2D> vertices, const std::string& note,
                                 double arrow_size, double text_height,
                                 const std::string& layer, uint32_t color) {
    return add_leader(std::move(vertices), {}, note, arrow_size, text_height, layer, color);
}

uint64_t CadDatabase::add_leader(std::vector<Point2D> vertices, std::vector<Point2D> extra_tips,
                                 const std::string& note, double arrow_size, double text_height,
                                 const std::string& layer, uint32_t color) {
    // Exactly +0.0 selects the default; every other value is
    // checked by entity_error, never repaired.
    if (std::fpclassify(arrow_size) == FP_ZERO && !std::signbit(arrow_size)) arrow_size = Leader::DEFAULT_ARROW_SIZE;
    if (std::fpclassify(text_height) == FP_ZERO && !std::signbit(text_height)) text_height = Leader::DEFAULT_TEXT_HEIGHT;

    CadEntity entity;
    entity.become(EntityType::Leader);
    entity.layer = layer;
    entity.color_rgb = color;
    entity.points() = std::move(vertices);
    entity.leader_tips() = std::move(extra_tips);
    entity.text_value() = note;
    entity.text_height() = text_height;
    entity.arrow_size() = arrow_size;
    if (!valid_entity(entity, true)) {
        return 0;
    }
    if (!register_entity(entity)) {
        return 0;
    }
    return entities_.back().id;
}

uint64_t CadDatabase::add_hatch(HatchKernel hk, const std::string& layer, uint32_t color) {
    CadEntity entity;
    entity.become(EntityType::Hatch);
    entity.layer = layer;
    entity.color_rgb = color;
    entity.hatch() = std::move(hk);
    if (const KernelError curve_err = detail::prepare_hatch_curve_view(entity.hatch());
        curve_err != KernelError::None) {
        last_error_ = curve_err;
        return 0;
    }
    if (!valid_entity(entity, true)) {
        return 0;
    }
    // Every boundary id names a live entity.
    last_error_ = detail::boundary_ids_error(*this, entity);
    if (last_error_ == KernelError::None) {
        last_error_ = detail::settle_loops(entity, [this](uint64_t id) { return get_entity(id); });
    }
    if (last_error_ != KernelError::None) {
        return 0;
    }
    if (!register_entity(entity)) {
        return 0;
    }
    return entities_.back().id;
}

uint64_t CadDatabase::add_hatch_baked(HatchKernel hk, const std::string& layer, uint32_t color) {
    detail::dissociate(hk);
    return add_hatch(std::move(hk), layer, color);
}

uint64_t CadDatabase::add_hatch_associative(HatchKernel hk, std::vector<uint64_t> boundary_ids,
                                           const std::string& layer, uint32_t color) {
    hk.boundary_ids = std::move(boundary_ids);
    hk.flags |= HATCH_ASSOCIATIVE;
    return add_hatch(std::move(hk), layer, color);
}

} // namespace nscad::kernel
