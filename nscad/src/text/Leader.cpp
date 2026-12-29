#include "nscad/leader.hpp"
#include "nscad/math.hpp"
#include "nscad/precision.hpp"
#include "nscad/geometry.hpp"

namespace nscad::kernel {

namespace {

void copy_style(CadEntity& dst, const CadEntity& src) {
    dst.id = 0;
    dst.layer = src.layer;
    dst.color_rgb = src.color_rgb;
    dst.line_weight = src.line_weight;
    dst.line_type = src.line_type;
}

void add_line(std::vector<CadEntity>& out, const CadEntity& src,
              const Point2D& a, const Point2D& b) {
    if (a.distance_to(b) <= policy::GEOMETRIC_EPS) return;
    CadEntity line;
    line.become(EntityType::Line);
    copy_style(line, src);
    line.start_pt() = a;
    line.end_pt() = b;
    out.push_back(line);
}

void add_arrow(std::vector<CadEntity>& out, const CadEntity& src,
               const Point2D& tip, const Point2D& toward, double size) {
    const Point2D delta = toward - tip;
    const double len = delta.length();
    if (len <= policy::GEOMETRIC_EPS || size <= policy::GEOMETRIC_EPS) return;
    const Point2D u = delta / len;
    const Point2D n{-u.y, u.x};
    const double half = size / 6.0;
    const Point2D base = tip + u * size;
    CadEntity head;
    head.become(EntityType::Polyline);
    head.is_closed() = true;
    head.fill() = true;
    copy_style(head, src);
    head.points() = {tip, base + n * half, base - n * half};
    out.push_back(head);
}

void add_note(std::vector<CadEntity>& out, const CadEntity& src) {
    if (src.text_value().empty() || src.points().size() < 2) return;
    const Point2D& a = src.points()[src.points().size() - 2];
    const Point2D& b = src.points().back();
    double angle = math::atan2(b.y - a.y, b.x - a.x);
    const bool flip = angle > PI * 0.5 + policy::ANGLE_EPS || angle < -PI * 0.5 - policy::ANGLE_EPS;
    if (angle > PI * 0.5 + policy::ANGLE_EPS) angle -= PI;
    else if (angle < -PI * 0.5 - policy::ANGLE_EPS) angle += PI;

    CadEntity note;
    note.become(EntityType::Text);
    copy_style(note, src);
    note.insert_pt() = b;
    note.text_value() = src.text_value();
    note.text_height() = src.text_height();
    note.rotation_rad() = angle;
    note.text_halign() = flip ? TextHAlign::Right : TextHAlign::Left;
    note.text_valign() = TextVAlign::Middle;
    out.push_back(note);
}

} // namespace

std::vector<CadEntity> Leader::explode(const CadEntity& leader) {
    std::vector<CadEntity> out;
    if (leader.type() != EntityType::Leader || leader.points().size() < 2) return out;

    for (std::size_t i = 0; i + 1 < leader.points().size(); ++i) {
        add_line(out, leader, leader.points()[i], leader.points()[i + 1]);
    }
    add_arrow(out, leader, leader.points()[0], leader.points()[1], leader.arrow_size());

    const Point2D& knee = leader.points()[leader.points().size() - 2];
    for (const Point2D& tip : leader.leader_tips()) {
        add_line(out, leader, tip, knee);
        add_arrow(out, leader, tip, knee, leader.arrow_size());
    }
    add_note(out, leader);
    return out;
}

} // namespace nscad::kernel
