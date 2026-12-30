#include "nscad/mtext.hpp"
#include "nscad/math.hpp"
#include "nscad/checked_cast.hpp"
#include "nscad/precision.hpp"
#include "nscad/geometry.hpp"
#include "internal/angle_reduce.hpp"
#include <algorithm>
#include <cmath>

namespace nscad::kernel {

namespace {

std::size_t utf8_len(unsigned char lead) noexcept {
    if (lead < 0x80) return 1;
    if ((lead & 0xE0) == 0xC0) return 2;
    if ((lead & 0xF0) == 0xE0) return 3;
    if ((lead & 0xF8) == 0xF0) return 4;
    return 1;
}

std::size_t codepoint_end(const std::string& text, std::size_t limit, std::size_t start) noexcept {
    if (limit >= text.size()) return text.size();
    while (limit > start && (static_cast<unsigned char>(text[limit]) & 0xC0) == 0x80) {
        --limit;
    }
    if (limit == start) {
        const std::size_t step = utf8_len(static_cast<unsigned char>(text[start]));
        return std::min(text.size(), start + step);
    }
    return limit;
}

void wrap_paragraph(const std::string& para, std::size_t max_bytes, std::vector<std::string>& out) {
    if (max_bytes == 0 || para.size() <= max_bytes) {
        out.push_back(para);
        return;
    }
    std::size_t i = 0;
    while (i < para.size()) {
        if (para.size() - i <= max_bytes) {
            out.push_back(para.substr(i));
            break;
        }
        const std::size_t cut = codepoint_end(para, i + max_bytes, i);
        // Search for a break space only inside the current line
        // (i, cut). An unbounded rfind rescanned the whole prefix for every
        // line, making long-word wrapping O(n^2). Output is unchanged.
        std::size_t space = std::string::npos;
        for (std::size_t k = cut; k > i + 1; --k) {
            if (para[k - 1] == ' ') {
                space = k - 1;
                break;
            }
        }
        if (space != std::string::npos) {
            out.push_back(para.substr(i, space - i));
            i = space + 1;
        } else {
            out.push_back(para.substr(i, cut - i));
            i = cut;
        }
    }
}

} // namespace

std::vector<std::string> MText::wrap(const std::string& text, double width, double height) {
    std::vector<std::string> lines;
    if (!std::isfinite(width) || width < 0.0 ||
        !std::isfinite(height) || !(height > 0.0)) {
        return lines;
    }
    const double char_w = height * MText::TEXT_WIDTH_FACTOR;
    if (!std::isfinite(char_w)) {
        return lines;
    }
    const bool bounded = width > policy::GEOMETRIC_EPS;
    if (bounded && !(char_w > 0.0)) {
        return lines;
    }

    // Lazy controlled byte-count conversion: a paragraph whose rendered width
    // already fits within width + policy::GEOMETRIC_EPS stays unwrapped without
    // calling checked_floor_to_size. Only a paragraph that exceeds the box
    // triggers conversion; if that conversion fails, the entire wrap fails
    // closed (lines cleared, empty vector returned).
    bool has_max_bytes = false;
    std::size_t max_bytes = 0;

    std::string para;
    auto flush = [&]() -> bool {
        if (!bounded) {
            lines.push_back(para);
            para.clear();
            return true;
        }
        const double para_w = static_cast<double>(para.size()) * char_w;
        // A width short of n characters by at most the same-point
        // distance holds n characters.
        if (std::isfinite(para_w) && width + policy::GEOMETRIC_EPS >= para_w) {
            lines.push_back(para);
            para.clear();
            return true;
        }
        if (!has_max_bytes) {
            std::size_t converted = 0;
            if (!policy::checked_floor_to_size((width + policy::GEOMETRIC_EPS) / char_w, converted)) {
                return false;
            }
            max_bytes = converted < 1 ? 1 : converted;
            has_max_bytes = true;
        }
        wrap_paragraph(para, max_bytes, lines);
        para.clear();
        return true;
    };
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (c == '\n') {
            if (!flush()) {
                lines.clear();
                return lines;
            }
        } else if (c == '\r') {
            if (!flush()) {
                lines.clear();
                return lines;
            }
            if (i + 1 < text.size() && text[i + 1] == '\n') ++i;
        } else {
            para.push_back(c);
        }
    }
    if (!flush()) {
        lines.clear();
        return lines;
    }
    if (lines.empty()) lines.emplace_back();
    return lines;
}

std::vector<CadEntity> MText::explode(const CadEntity& mtext) {
    std::vector<CadEntity> out;
    if (mtext.type() != EntityType::MText) return out;
    const std::vector<std::string> lines = wrap(mtext.text_value(), mtext.mtext_width(), mtext.text_height());
    const double step = mtext.text_height();
    const std::size_t n = lines.size();
    double first_down = step;
    if (mtext.text_valign() == TextVAlign::Middle) {
        first_down = (step - static_cast<double>(n > 0 ? n - 1 : 0) * step) * 0.5;
    } else if (mtext.text_valign() == TextVAlign::Bottom || mtext.text_valign() == TextVAlign::Baseline) {
        first_down = -static_cast<double>(n > 0 ? n - 1 : 0) * step;
    }

    double s = 0.0;
    double c = 0.0;
    detail::sincos_reduced(mtext.rotation_rad(), s, c);
    const Point2D u{c, s};
    const Point2D up{-s, c};

    for (std::size_t i = 0; i < n; ++i) {
        if (lines[i].empty()) continue;
        const double line_w = static_cast<double>(lines[i].size()) * step * MText::TEXT_WIDTH_FACTOR;
        double along = 0.0;
        if (mtext.text_halign() == TextHAlign::Center) along = line_w * 0.5;
        else if (mtext.text_halign() == TextHAlign::Right) along = line_w;
        const Point2D baseline = mtext.insert_pt() - up * (first_down + static_cast<double>(i) * step);
        CadEntity line;
        line.id = 0;
        line.become(EntityType::Text);
        line.layer = mtext.layer;
        line.color_rgb = mtext.color_rgb;
        line.line_weight = mtext.line_weight;
        line.line_type = mtext.line_type;
        line.insert_pt() = baseline + u * along;
        line.text_value() = lines[i];
        line.text_height() = mtext.text_height();
        line.rotation_rad() = mtext.rotation_rad();
        line.text_halign() = mtext.text_halign();
        line.text_valign() = TextVAlign::Baseline;
        out.push_back(line);
    }
    return out;
}

} // namespace nscad::kernel
