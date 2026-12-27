#include "geometry/Geometry.cpp"
#include <cstdio>

int main() {
    nscad::kernel::Point2D p1{0.0, 0.0};
    nscad::kernel::Point2D p2{2.0, 0.0};
    nscad::kernel::BulgeArc arc{};
    if (!nscad::kernel::Geometry::bulge_arc(p1, p2, 1.0, arc)) {
        std::printf("bulge_arc_fail\n");
        return 1;
    }
    nscad::kernel::ChordFrame f = nscad::kernel::chord_frame(p1, p2, 1.0, arc);
    nscad::kernel::Point2D q = f.at(0.0);
    std::printf("mid_x=%.17g mid_y=%.17g t_x=%.17g n_y=%.17g r=%.17g s=%.17g half=%.17g at_x=%.17g at_y=%.17g\n",
                f.mid.x, f.mid.y, f.t.x, f.n.y, f.r, f.s, f.half, q.x, q.y);
    return 0;
}
