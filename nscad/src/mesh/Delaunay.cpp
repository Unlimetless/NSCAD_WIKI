// Delaunay.cpp - A4d1 point-set Delaunay triangulation.
// Incremental convex hull plus Lawson edge flips. No finite super-triangle:
// every orient_sign / incircle_sign call sees only real input vertices.
// Point location is a directed walk from the last triangle.
#include "nscad/triangulate.hpp"
#include "internal/exact_incircle.hpp"
#include "internal/exact_orient.hpp"
#include "internal/finite_point.hpp"
#include "internal/work_budget.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace nscad::kernel {
namespace {

using detail::exact::incircle_sign;
using detail::exact::orient_sign_scaled;
using detail::exact::same_point;

struct Tri {
    std::uint32_t v[3]{0, 0, 0};
    int n[3]{-1, -1, -1};
    bool alive = true;
};

[[nodiscard]] KernelError validate_points(std::span<const Point2D> points) noexcept {
    for (const Point2D& p : points) {
        if (!finite_pt(p)) {
            return KernelError::InvalidCoordinates;
        }
    }
    for (const Point2D& p : points) {
        if (std::abs(p.x) > policy::MAX_COORDINATE || std::abs(p.y) > policy::MAX_COORDINATE) {
            return KernelError::CoordinateOutOfRange;
        }
    }
    return KernelError::None;
}

[[nodiscard]] bool point_less(const Point2D& a, const Point2D& b) noexcept {
    if (a.x < b.x) {
        return true;
    }
    if (b.x < a.x) {
        return false;
    }
    if (a.y < b.y) {
        return true;
    }
    if (b.y < a.y) {
        return false;
    }
    return false;
}

void unique_sorted(std::span<const Point2D> points, std::vector<Point2D>& out) {
    out.assign(points.begin(), points.end());
    std::stable_sort(out.begin(), out.end(), point_less);
    std::vector<Point2D> uniq;
    uniq.reserve(out.size());
    for (const Point2D& p : out) {
        if (uniq.empty() || !same_point(uniq.back(), p)) {
            uniq.push_back(p);
        }
    }
    out.swap(uniq);
}

[[nodiscard]] int vertex_index(const Tri& t, std::uint32_t v) noexcept {
    if (t.v[0] == v) {
        return 0;
    }
    if (t.v[1] == v) {
        return 1;
    }
    if (t.v[2] == v) {
        return 2;
    }
    return -1;
}

[[nodiscard]] int neighbor_across(const std::vector<Tri>& mesh, int t, std::uint32_t a,
                                  std::uint32_t b) noexcept {
    const Tri& tri = mesh[static_cast<std::size_t>(t)];
    for (int i = 0; i < 3; ++i) {
        const std::uint32_t u = tri.v[(i + 1) % 3];
        const std::uint32_t w = tri.v[(i + 2) % 3];
        if ((u == a && w == b) || (u == b && w == a)) {
            return tri.n[i];
        }
    }
    return -1;
}

[[nodiscard]] int edge_of(const Tri& t, std::uint32_t a, std::uint32_t b) noexcept {
    for (int i = 0; i < 3; ++i) {
        const std::uint32_t u = t.v[(i + 1) % 3];
        const std::uint32_t w = t.v[(i + 2) % 3];
        if ((u == a && w == b) || (u == b && w == a)) {
            return i;
        }
    }
    return -1;
}

struct Mesh {
    std::vector<Point2D> pts;
    std::vector<Tri> tris;
    int last = 0;
    KernelError error{KernelError::None};

    [[nodiscard]] const Point2D& p(std::uint32_t i) const noexcept { return pts[i]; }

    [[nodiscard]] int orient(std::uint32_t ia, std::uint32_t ib, std::uint32_t ic) const noexcept {
        return orient_sign_scaled(p(ia), p(ib), p(ic));
    }

    [[nodiscard]] int orient_pt(std::uint32_t ia, std::uint32_t ib, const Point2D& q) const noexcept {
        return orient_sign_scaled(p(ia), p(ib), q);
    }

    [[nodiscard]] int make_tri(std::uint32_t a, std::uint32_t b, std::uint32_t c) {
        Tri t;
        t.v[0] = a;
        t.v[1] = b;
        t.v[2] = c;
        tris.push_back(t);
        return static_cast<int>(tris.size() - 1);
    }

    void link(int t0, std::uint32_t a, std::uint32_t b, int t1) noexcept {
        if (t0 >= 0) {
            const int e = edge_of(tris[static_cast<std::size_t>(t0)], a, b);
            if (e >= 0) {
                tris[static_cast<std::size_t>(t0)].n[e] = t1;
            }
        }
        if (t1 >= 0) {
            const int e = edge_of(tris[static_cast<std::size_t>(t1)], a, b);
            if (e >= 0) {
                tris[static_cast<std::size_t>(t1)].n[e] = t0;
            }
        }
    }

    // Directed walk. Returns the containing triangle, or -1 when p is
    // outside the hull. On a boundary hit, edge_out / tri_out name the
    // hull edge. loc is 1 interior, 0 on-edge, -1 outside, -2 on-vertex.
    int locate(const Point2D& q, int& loc, int& tri_out, int& edge_out) {
        loc = -1;
        tri_out = -1;
        edge_out = -1;
        if (tris.empty()) {
            return -1;
        }
        int t = last;
        if (t < 0 || t >= static_cast<int>(tris.size()) || !tris[static_cast<std::size_t>(t)].alive) {
            t = 0;
            while (t < static_cast<int>(tris.size()) && !tris[static_cast<std::size_t>(t)].alive) {
                ++t;
            }
        }
        const int limit = static_cast<int>(tris.size()) * 3 + 8;
        for (int step = 0; step < limit; ++step) {
            if (!detail::charge_work()) {
                error = KernelError::WorkBudgetExceeded;
                return -1;
            }
            if (t < 0 || !tris[static_cast<std::size_t>(t)].alive) {
                error = KernelError::BooleanTopologyError;
                return -1;
            }
            const Tri& tri = tris[static_cast<std::size_t>(t)];
            int walk_edge = -1;
            int zero_edge = -1;
            int zero_vertex = -1;
            for (int i = 0; i < 3; ++i) {
                const std::uint32_t ia = tri.v[(i + 1) % 3];
                const std::uint32_t ib = tri.v[(i + 2) % 3];
                if (same_point(p(tri.v[i]), q)) {
                    loc = -2;
                    tri_out = t;
                    return t;
                }
                const int o = orient_pt(ia, ib, q);
                if (o < 0) {
                    walk_edge = i;
                } else if (o == 0) {
                    zero_edge = i;
                    if (same_point(p(ia), q) || same_point(p(ib), q)) {
                        zero_vertex = i;
                    }
                }
            }
            if (zero_vertex >= 0) {
                loc = -2;
                tri_out = t;
                return t;
            }
            if (walk_edge >= 0) {
                const int nxt = tri.n[walk_edge];
                if (nxt < 0) {
                    loc = -1;
                    tri_out = t;
                    edge_out = walk_edge;
                    last = t;
                    return -1;
                }
                t = nxt;
                continue;
            }
            if (zero_edge >= 0) {
                loc = 0;
                tri_out = t;
                edge_out = zero_edge;
                last = t;
                return t;
            }
            loc = 1;
            tri_out = t;
            last = t;
            return t;
        }
        error = KernelError::BooleanTopologyError;
        return -1;
    }

    void legalize(int t, std::uint32_t pnew, std::vector<int>& stack) {
        stack.push_back(t);
        while (!stack.empty()) {
            if (!detail::charge_work()) {
                error = KernelError::WorkBudgetExceeded;
                return;
            }
            const int cur = stack.back();
            stack.pop_back();
            if (cur < 0 || !tris[static_cast<std::size_t>(cur)].alive) {
                continue;
            }
            const int ip = vertex_index(tris[static_cast<std::size_t>(cur)], pnew);
            if (ip < 0) {
                continue;
            }
            const int opp = tris[static_cast<std::size_t>(cur)].n[ip];
            if (opp < 0 || !tris[static_cast<std::size_t>(opp)].alive) {
                continue;
            }
            const std::uint32_t a = tris[static_cast<std::size_t>(cur)].v[(ip + 1) % 3];
            const std::uint32_t b = tris[static_cast<std::size_t>(cur)].v[(ip + 2) % 3];
            const int io = vertex_index(tris[static_cast<std::size_t>(opp)], a);
            int d_idx = -1;
            for (int i = 0; i < 3; ++i) {
                const std::uint32_t v = tris[static_cast<std::size_t>(opp)].v[i];
                if (v != a && v != b) {
                    d_idx = i;
                    break;
                }
            }
            if (d_idx < 0) {
                error = KernelError::BooleanTopologyError;
                return;
            }
            const std::uint32_t d = tris[static_cast<std::size_t>(opp)].v[d_idx];
            (void)io;
            const int side = incircle_sign(p(pnew), p(a), p(b), p(d));
            // Triangle (pnew, a, b) may be CW depending on insertion.
            const int o = orient(pnew, a, b);
            const int inside = (o > 0) ? side : -side;
            if (inside <= 0) {
                continue;
            }
            // Convex quad required: d must see both new triangles as CCW
            // after the flip. New triangles: (pnew, a, d) and (pnew, d, b)
            // after ordering.
            if (orient(pnew, a, d) == 0 || orient(pnew, d, b) == 0) {
                continue;
            }
            if (orient(a, d, b) == 0) {
                continue;
            }
            flip(cur, opp, pnew, a, b, d, stack);
            if (error != KernelError::None) {
                return;
            }
        }
    }

    void flip(int t0, int t1, std::uint32_t pnew, std::uint32_t a, std::uint32_t b, std::uint32_t d,
              std::vector<int>& stack) {
        const int n_pa = neighbor_across(tris, t0, pnew, a);
        const int n_pb = neighbor_across(tris, t0, pnew, b);
        const int n_ad = neighbor_across(tris, t1, a, d);
        const int n_db = neighbor_across(tris, t1, d, b);

        std::uint32_t v0[3];
        std::uint32_t v1[3];
        if (orient(pnew, a, d) > 0) {
            v0[0] = pnew;
            v0[1] = a;
            v0[2] = d;
        } else {
            v0[0] = pnew;
            v0[1] = d;
            v0[2] = a;
        }
        if (orient(pnew, d, b) > 0) {
            v1[0] = pnew;
            v1[1] = d;
            v1[2] = b;
        } else {
            v1[0] = pnew;
            v1[1] = b;
            v1[2] = d;
        }
        if (orient(v0[0], v0[1], v0[2]) <= 0 || orient(v1[0], v1[1], v1[2]) <= 0) {
            return;
        }

        tris[static_cast<std::size_t>(t0)].v[0] = v0[0];
        tris[static_cast<std::size_t>(t0)].v[1] = v0[1];
        tris[static_cast<std::size_t>(t0)].v[2] = v0[2];
        tris[static_cast<std::size_t>(t0)].n[0] = -1;
        tris[static_cast<std::size_t>(t0)].n[1] = -1;
        tris[static_cast<std::size_t>(t0)].n[2] = -1;
        tris[static_cast<std::size_t>(t1)].v[0] = v1[0];
        tris[static_cast<std::size_t>(t1)].v[1] = v1[1];
        tris[static_cast<std::size_t>(t1)].v[2] = v1[2];
        tris[static_cast<std::size_t>(t1)].n[0] = -1;
        tris[static_cast<std::size_t>(t1)].n[1] = -1;
        tris[static_cast<std::size_t>(t1)].n[2] = -1;

        link(t0, pnew, d, t1);
        link(t0, pnew, a, n_pa);
        link(t0, a, d, n_ad);
        link(t1, pnew, b, n_pb);
        link(t1, d, b, n_db);
        last = t0;
        stack.push_back(t0);
        stack.push_back(t1);
    }

    void insert_interior(int t, std::uint32_t ip, std::vector<int>& stack) {
        const Tri old = tris[static_cast<std::size_t>(t)];
        const int n0 = old.n[0];
        const int n1 = old.n[1];
        const int n2 = old.n[2];
        const std::uint32_t a = old.v[0];
        const std::uint32_t b = old.v[1];
        const std::uint32_t c = old.v[2];
        tris[static_cast<std::size_t>(t)].v[0] = a;
        tris[static_cast<std::size_t>(t)].v[1] = b;
        tris[static_cast<std::size_t>(t)].v[2] = ip;
        const int t1 = make_tri(b, c, ip);
        const int t2 = make_tri(c, a, ip);
        tris[static_cast<std::size_t>(t)].n[0] = -1;
        tris[static_cast<std::size_t>(t)].n[1] = -1;
        tris[static_cast<std::size_t>(t)].n[2] = -1;
        link(t, a, b, n2);
        link(t, b, ip, t1);
        link(t, ip, a, t2);
        link(t1, b, c, n0);
        link(t1, c, ip, t2);
        link(t2, c, a, n1);
        last = t;
        legalize(t, ip, stack);
        if (error != KernelError::None) {
            return;
        }
        legalize(t1, ip, stack);
        if (error != KernelError::None) {
            return;
        }
        legalize(t2, ip, stack);
    }

    void insert_on_edge(int t, int edge, std::uint32_t ip, std::vector<int>& stack) {
        const int opp = tris[static_cast<std::size_t>(t)].n[edge];
        const std::uint32_t a = tris[static_cast<std::size_t>(t)].v[(edge + 1) % 3];
        const std::uint32_t b = tris[static_cast<std::size_t>(t)].v[(edge + 2) % 3];
        const std::uint32_t c = tris[static_cast<std::size_t>(t)].v[edge];
        const int n_ca = neighbor_across(tris, t, c, a);
        const int n_bc = neighbor_across(tris, t, b, c);
        if (opp < 0) {
            tris[static_cast<std::size_t>(t)].alive = false;
            const int t0 = make_tri_ccw(c, a, ip);
            const int t1 = make_tri_ccw(c, ip, b);
            link(t0, c, a, n_ca);
            link(t1, b, c, n_bc);
            link(t0, c, ip, t1);
            last = t0;
            legalize(t0, ip, stack);
            if (error != KernelError::None) {
                return;
            }
            legalize(t1, ip, stack);
            return;
        }
        int d_idx = -1;
        for (int i = 0; i < 3; ++i) {
            const std::uint32_t v = tris[static_cast<std::size_t>(opp)].v[i];
            if (v != a && v != b) {
                d_idx = i;
                break;
            }
        }
        if (d_idx < 0) {
            error = KernelError::BooleanTopologyError;
            return;
        }
        const std::uint32_t d = tris[static_cast<std::size_t>(opp)].v[d_idx];
        const int n_ad = neighbor_across(tris, opp, a, d);
        const int n_db = neighbor_across(tris, opp, d, b);
        tris[static_cast<std::size_t>(t)].alive = false;
        tris[static_cast<std::size_t>(opp)].alive = false;
        const int t0 = make_tri_ccw(c, a, ip);
        const int t1 = make_tri_ccw(c, ip, b);
        const int t2 = make_tri_ccw(d, b, ip);
        const int t3 = make_tri_ccw(d, ip, a);
        link(t0, c, a, n_ca);
        link(t1, b, c, n_bc);
        link(t2, d, b, n_db);
        link(t3, a, d, n_ad);
        link(t0, c, ip, t1);
        link(t1, ip, b, t2);
        link(t2, ip, d, t3);
        link(t3, ip, a, t0);
        last = t0;
        legalize(t0, ip, stack);
        if (error != KernelError::None) {
            return;
        }
        legalize(t1, ip, stack);
        if (error != KernelError::None) {
            return;
        }
        legalize(t2, ip, stack);
        if (error != KernelError::None) {
            return;
        }
        legalize(t3, ip, stack);
    }

    int make_tri_ccw(std::uint32_t a, std::uint32_t b, std::uint32_t c) {
        if (orient(a, b, c) > 0) {
            return make_tri(a, b, c);
        }
        return make_tri(a, c, b);
    }

    [[nodiscard]] bool next_hull_edge(int ht, int he, int dir, int& nt, int& ne) {
        const std::uint32_t pivot =
            tris[static_cast<std::size_t>(ht)].v[(dir > 0) ? (he + 2) % 3 : (he + 1) % 3];
        int wt = ht;
        const int guard = static_cast<int>(tris.size()) * 3 + 8;
        for (int s = 0; s < guard; ++s) {
            if (!detail::charge_work()) {
                error = KernelError::WorkBudgetExceeded;
                return false;
            }
            const int ib = vertex_index(tris[static_cast<std::size_t>(wt)], pivot);
            if (ib < 0) {
                error = KernelError::BooleanTopologyError;
                return false;
            }
            if (dir > 0) {
                const int nxt = tris[static_cast<std::size_t>(wt)].n[(ib + 2) % 3];
                if (nxt < 0) {
                    nt = wt;
                    ne = (ib + 2) % 3;
                    return true;
                }
                wt = nxt;
            } else {
                const int nxt = tris[static_cast<std::size_t>(wt)].n[(ib + 1) % 3];
                if (nxt < 0) {
                    nt = wt;
                    ne = (ib + 1) % 3;
                    return true;
                }
                wt = nxt;
            }
        }
        error = KernelError::BooleanTopologyError;
        return false;
    }

    void insert_outside(int t, int edge, std::uint32_t ip, std::vector<int>& stack) {
        std::vector<int> vis_t;
        std::vector<int> vis_e;
        vis_t.push_back(t);
        vis_e.push_back(edge);

        int nt = -1;
        int ne = -1;
        for (int s = 0; s < static_cast<int>(tris.size()) + 2; ++s) {
            if (!next_hull_edge(vis_t.back(), vis_e.back(), +1, nt, ne)) {
                return;
            }
            const std::uint32_t a = tris[static_cast<std::size_t>(nt)].v[(ne + 1) % 3];
            const std::uint32_t b = tris[static_cast<std::size_t>(nt)].v[(ne + 2) % 3];
            if (orient_pt(a, b, p(ip)) >= 0) {
                break;
            }
            vis_t.push_back(nt);
            vis_e.push_back(ne);
        }
        std::vector<int> back_t;
        std::vector<int> back_e;
        back_t.push_back(t);
        back_e.push_back(edge);
        for (int s = 0; s < static_cast<int>(tris.size()) + 2; ++s) {
            if (!next_hull_edge(back_t.back(), back_e.back(), -1, nt, ne)) {
                return;
            }
            const std::uint32_t a = tris[static_cast<std::size_t>(nt)].v[(ne + 1) % 3];
            const std::uint32_t b = tris[static_cast<std::size_t>(nt)].v[(ne + 2) % 3];
            if (orient_pt(a, b, p(ip)) >= 0) {
                break;
            }
            back_t.push_back(nt);
            back_e.push_back(ne);
        }

        std::vector<int> chain_t;
        std::vector<int> chain_e;
        for (std::size_t i = back_t.size(); i-- > 1;) {
            chain_t.push_back(back_t[i]);
            chain_e.push_back(back_e[i]);
        }
        for (std::size_t i = 0; i < vis_t.size(); ++i) {
            chain_t.push_back(vis_t[i]);
            chain_e.push_back(vis_e[i]);
        }

        int prev = -1;
        std::vector<int> created_tris;
        created_tris.reserve(chain_t.size());
        for (std::size_t i = 0; i < chain_t.size(); ++i) {
            const int ht = chain_t[i];
            const int he = chain_e[i];
            const std::uint32_t a = tris[static_cast<std::size_t>(ht)].v[(he + 1) % 3];
            const std::uint32_t b = tris[static_cast<std::size_t>(ht)].v[(he + 2) % 3];
            const int created = make_tri_ccw(a, b, ip);
            link(created, a, b, ht);
            if (prev >= 0) {
                const std::uint32_t pa =
                    tris[static_cast<std::size_t>(chain_t[i - 1])].v[(chain_e[i - 1] + 1) % 3];
                const std::uint32_t pb =
                    tris[static_cast<std::size_t>(chain_t[i - 1])].v[(chain_e[i - 1] + 2) % 3];
                const std::uint32_t joint = (pa == a || pb == a) ? a : b;
                link(created, joint, ip, prev);
            }
            prev = created;
            last = created;
            created_tris.push_back(created);
        }
        for (const int created : created_tris) {
            legalize(created, ip, stack);
            if (error != KernelError::None) {
                return;
            }
        }
    }

    bool insert_point(std::uint32_t ip, std::vector<int>& stack) {
        int loc = 0;
        int t = -1;
        int e = -1;
        (void)locate(p(ip), loc, t, e);
        if (error != KernelError::None) {
            return false;
        }
        if (loc == -2) {
            return true;
        }
        if (loc == 1) {
            insert_interior(t, ip, stack);
        } else if (loc == 0) {
            insert_on_edge(t, e, ip, stack);
        } else {
            insert_outside(t, e, ip, stack);
        }
        return error == KernelError::None;
    }
};

[[nodiscard]] bool mesh_ok(const Mesh& mesh) noexcept {
    std::size_t alive = 0;
    for (std::size_t ti = 0; ti < mesh.tris.size(); ++ti) {
        const Tri& t = mesh.tris[ti];
        if (!t.alive) {
            continue;
        }
        ++alive;
        if (orient_sign_scaled(mesh.p(t.v[0]), mesh.p(t.v[1]), mesh.p(t.v[2])) <= 0) {
            return false;
        }
        for (int e = 0; e < 3; ++e) {
            const int nb = t.n[e];
            if (nb < 0) {
                continue;
            }
            const std::uint32_t a = t.v[(e + 1) % 3];
            const std::uint32_t b = t.v[(e + 2) % 3];
            if (neighbor_across(mesh.tris, nb, a, b) != static_cast<int>(ti)) {
                return false;
            }
        }
    }
    return alive > 0;
}

void emit(const Mesh& mesh, Triangulation& out) {
    out.vertices = mesh.pts;
    out.triangles.clear();
    for (const Tri& t : mesh.tris) {
        if (!t.alive) {
            continue;
        }
        Triangle tri{t.v[0], t.v[1], t.v[2]};
        // Rotate so the smallest index is first, keeping CCW.
        if (tri.j < tri.i && tri.j < tri.k) {
            tri = Triangle{tri.j, tri.k, tri.i};
        } else if (tri.k < tri.i && tri.k < tri.j) {
            tri = Triangle{tri.k, tri.i, tri.j};
        }
        out.triangles.push_back(tri);
    }
    std::sort(out.triangles.begin(), out.triangles.end(),
              [](const Triangle& a, const Triangle& b) {
                  if (a.i != b.i) {
                      return a.i < b.i;
                  }
                  if (a.j != b.j) {
                      return a.j < b.j;
                  }
                  return a.k < b.k;
              });
}

}  // namespace

Triangulation delaunay(std::span<const Point2D> points) noexcept {
    detail::WorkBudget local;
    const bool nested = detail::current_budget() != nullptr;
    detail::BudgetScope scope(nested ? *detail::current_budget() : local);

    Triangulation out;
    const KernelError verr = validate_points(points);
    if (verr != KernelError::None) {
        out.error = verr;
        return out;
    }

    Mesh mesh;
    unique_sorted(points, mesh.pts);
    if (mesh.pts.size() < 3) {
        out.error = KernelError::DegeneratePolygon;
        return out;
    }

    std::size_t i2 = 2;
    while (i2 < mesh.pts.size() && mesh.orient(0, 1, static_cast<std::uint32_t>(i2)) == 0) {
        if (!detail::charge_work()) {
            out.error = KernelError::WorkBudgetExceeded;
            return out;
        }
        ++i2;
    }
    if (i2 >= mesh.pts.size()) {
        out.error = KernelError::DegeneratePolygon;
        return out;
    }

    const int o = mesh.orient(0, 1, static_cast<std::uint32_t>(i2));
    if (o > 0) {
        (void)mesh.make_tri(0, 1, static_cast<std::uint32_t>(i2));
    } else {
        (void)mesh.make_tri(0, static_cast<std::uint32_t>(i2), 1);
    }
    mesh.last = 0;

    std::vector<int> stack;
    for (std::size_t i = 2; i < mesh.pts.size(); ++i) {
        if (i == i2) {
            continue;
        }
        if (!detail::charge_work()) {
            out.error = KernelError::WorkBudgetExceeded;
            return out;
        }
        if (!mesh.insert_point(static_cast<std::uint32_t>(i), stack)) {
            out.error = mesh.error != KernelError::None ? mesh.error : KernelError::BooleanTopologyError;
            return out;
        }
    }

    if (detail::budget_exceeded()) {
        out.error = KernelError::WorkBudgetExceeded;
        return out;
    }
    if (!mesh_ok(mesh)) {
        out.error = KernelError::BooleanTopologyError;
        return out;
    }
    emit(mesh, out);
    return out;
}

}  // namespace nscad::kernel
