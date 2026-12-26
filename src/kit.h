// kit.h -- a carpenter's kit: boxes, mouldings, turnings, fretwork, boards and shingles, written out as triangles.
// Metres. x runs along the street, y into the houses, z up. No dependencies, so the previewer and the Arnold host share it.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace kit {

constexpr double PI = 3.14159265358979323846;
struct V2 { double x, y; };
struct V3 { double x, y, z; };
inline V2 operator+(V2 a, V2 b) { return {a.x + b.x, a.y + b.y}; }
inline V2 operator-(V2 a, V2 b) { return {a.x - b.x, a.y - b.y}; }
inline V2 operator*(V2 a, double s) { return {a.x * s, a.y * s}; }
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(V3 a, double s) { return {a.x * s, a.y * s, a.z * s}; }
inline double dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline double len(V3 a) { return std::sqrt(dot(a, a)); }
inline V3 unit(V3 a) { double l = len(a); return l > 1e-12 ? a * (1 / l) : V3{0, 0, 1}; }
inline double cross2(V2 a, V2 b) { return a.x * b.y - a.y * b.x; }
inline double mix(double a, double b, double t) { return a + (b - a) * t; }
inline double clamp(double x, double a, double b) { return x < a ? a : x > b ? b : x; }
inline double smooth(double a, double b, double x) { double t = clamp((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
inline uint32_t hash(uint32_t x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }
inline double h01(uint32_t x) { return (hash(x) >> 8) * (1.0 / 16777216.0); }
inline double wave(double x, uint32_t s) { double r = 0; for (int i = 0; i < 4; i++) r += std::sin(x * (1 + .83 * i + .4 * h01(s + i)) + 6.28 * h01(s + 9 + i)) / (1 + i); return r * .5; }

typedef std::vector<V2> Loop;
typedef std::vector<Loop> Loops;

struct Mesh {
    std::vector<float> P, N, U;          // position, normal, and (u, v, a random number for each piece)
    std::vector<float> C;                // colour at each vertex, for parts that are painted point by point
    std::vector<uint32_t> I;
    uint32_t add(V3 p, V3 n, double u, double v, double r) {
        P.insert(P.end(), {(float)p.x, (float)p.y, (float)p.z}); N.insert(N.end(), {(float)n.x, (float)n.y, (float)n.z}); U.insert(U.end(), {(float)u, (float)v, (float)r});
        return (uint32_t)(P.size() / 3 - 1);
    }
    V3 p(uint32_t i) const { return {P[3 * i], P[3 * i + 1], P[3 * i + 2]}; }
    V3 n(uint32_t i) const { return {N[3 * i], N[3 * i + 1], N[3 * i + 2]}; }
    void tri(uint32_t a, uint32_t b, uint32_t c) {      // turned so that its face agrees with its normals
        V3 g = cross(p(b) - p(a), p(c) - p(a)); double l = len(g); if (l < 1e-11) return;
        if (dot(g, n(a) + n(b) + n(c)) < 0) std::swap(b, c);
        I.insert(I.end(), {a, b, c});
    }
};

// ---------------------------------------------------------------------- flat shapes
inline double area(const Loop& p) { double a = 0; for (size_t i = 0; i < p.size(); i++) a += cross2(p[i], p[(i + 1) % p.size()]); return a / 2; }
inline Loop facing(Loop p, bool ccw) { if ((area(p) > 0) != ccw) std::reverse(p.begin(), p.end()); return p; }
inline Loop rect(double x0, double y0, double x1, double y1) { return {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}}; }
inline Loop arc(V2 c, double r, double a0, double a1, int n) { Loop p; for (int i = 0; i <= n; i++) { double a = a0 + (a1 - a0) * i / n; p.push_back({c.x + r * std::cos(a), c.y + r * std::sin(a)}); } return p; }
inline Loop disc(V2 c, double r, int n) { Loop p; for (int i = 0; i < n; i++) { double a = 2 * PI * i / n; p.push_back({c.x + r * std::cos(a), c.y + r * std::sin(a)}); } return p; }
inline Loop join(Loop a, const Loop& b) { a.insert(a.end(), b.begin(), b.end()); return a; }
inline Loop flip(Loop p, double about = 0) { for (V2& q : p) q.x = 2 * about - q.x; return p; }
inline Loop moved(Loop p, double x, double y, double s = 1) { for (V2& q : p) q = {q.x * s + x, q.y * s + y}; return p; }
// A smooth curve through points (Catmull-Rom).
inline Loop curve(const Loop& k, int n = 6, bool closed = false) {
    Loop out; int m = (int)k.size(); auto at = [&](int i) { return closed ? k[(i % m + m) % m] : k[std::min(std::max(i, 0), m - 1)]; };
    for (int i = 0; i < (closed ? m : m - 1); i++) for (int j = 0; j < n; j++) {
        double t = double(j) / n; V2 a = at(i - 1), b = at(i), c = at(i + 1), d = at(i + 2);
        out.push_back((b * 2 + (c - a) * t + (a * 2 - b * 5 + c * 4 - d) * (t * t) + (b * 3 - a - c * 3 + d) * (t * t * t)) * .5);
    }
    if (!closed) out.push_back(k.back());
    return out;
}
// Triangles for an outline with holes: each hole is bridged to the outside, then ears are clipped.
inline void triangulate(const Loops& loops, Loop& pts, std::vector<int>& tri) {
    Loop p = facing(loops[0], true); std::vector<Loop> holes; for (size_t i = 1; i < loops.size(); i++) holes.push_back(facing(loops[i], false));
    auto right = [](const Loop& h) { int k = 0; for (int i = 1; i < (int)h.size(); i++) if (h[i].x > h[k].x) k = i; return k; };
    std::sort(holes.begin(), holes.end(), [&](const Loop& a, const Loop& b) { return a[right(a)].x > b[right(b)].x; });
    auto inside = [](V2 a, V2 b, V2 c, V2 q) { return cross2(b - a, q - a) >= -1e-14 && cross2(c - b, q - b) >= -1e-14 && cross2(a - c, q - c) >= -1e-14; };
    for (const Loop& h : holes) {
        int k = right(h); V2 m = h[k]; double best = 1e18; int e = -1; int n = (int)p.size();
        for (int i = 0; i < n; i++) { V2 a = p[i], b = p[(i + 1) % n]; if (a.y > m.y || b.y < m.y || a.y == b.y) continue; double x = a.x + (m.y - a.y) / (b.y - a.y) * (b.x - a.x); if (x >= m.x - 1e-12 && x < best) { best = x; e = a.x > b.x ? i : (i + 1) % n; } }
        if (e < 0) continue;
        V2 hit{best, m.y}, c = p[e]; double score = 1e18; int pick = e;
        for (int i = 0; i < n; i++) {
            V2 q = p[i]; if (q.x < m.x) continue; V2 a = p[(i + n - 1) % n], b = p[(i + 1) % n]; if (cross2(q - a, b - q) > 0 && i != e) continue;
            bool in = hit.y < c.y ? inside(m, hit, c, q) : inside(m, c, hit, q); if (!in && i != e) continue;
            double ang = std::fabs(q.y - m.y) / (std::hypot(q.x - m.x, q.y - m.y) + 1e-15) + 1e-6 * (q.x - m.x); if (ang < score) { score = ang; pick = i; }
        }
        Loop r(p.begin(), p.begin() + pick + 1); for (int i = 0; i <= (int)h.size(); i++) r.push_back(h[(k + i) % h.size()]); r.insert(r.end(), p.begin() + pick, p.end()); p = r;
    }
    pts = p; int n = (int)p.size(); std::vector<int> id(n); for (int i = 0; i < n; i++) id[i] = i; int stuck = 0, i = 0;
    while ((int)id.size() > 3 && stuck < (int)id.size() + 2) {
        int m = (int)id.size(); i %= m; int a = id[(i + m - 1) % m], b = id[i], c = id[(i + 1) % m]; V2 A = p[a], B = p[b], C = p[c]; bool ear = cross2(B - A, C - B) > 1e-15;
        if (ear) for (int q : id) { V2 Q = p[q]; if ((Q.x == A.x && Q.y == A.y) || (Q.x == B.x && Q.y == B.y) || (Q.x == C.x && Q.y == C.y)) continue; if (inside(A, B, C, Q)) { ear = false; break; } }
        if (!ear && std::fabs(cross2(B - A, C - B)) <= 1e-15) { id.erase(id.begin() + i); stuck = 0; continue; }
        if (ear) { tri.insert(tri.end(), {a, b, c}); id.erase(id.begin() + i); stuck = 0; } else { i++; stuck++; }
    }
    if (id.size() >= 3) for (size_t k = 1; k + 1 < id.size(); k++) tri.insert(tri.end(), {id[0], id[(int)k], id[(int)k + 1]});
}

// ---------------------------------------------------------------------- the builder
struct Kit {
    std::map<std::string, Mesh> parts;
    std::string set;                                    // which house these parts belong to
    Mesh* m = nullptr;
    V3 O{0, 0, 0}, X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};  // where the local axes sit in the world
    double rnd = 0, calm = 1; uint32_t seed = 1;     // calm: how strongly the shingles differ from one another
    void tint(uint32_t i, V3 c) { if (m->C.size() < m->P.size()) m->C.resize(m->P.size(), 0.f); m->C[3 * i] = (float)c.x; m->C[3 * i + 1] = (float)c.y; m->C[3 * i + 2] = (float)c.z; }

    Kit& mat(const std::string& name) { m = &parts[name[0] == '*' ? name.substr(1) : set + name]; return *this; }
    void place(V3 o, double mirror = 1) { O = o; X = {mirror, 0, 0}; Y = {0, 1, 0}; Z = {0, 0, 1}; }
    double fresh() { return rnd = h01(seed++ * 7919u); }
    struct Axes { V3 O, X, Y, Z; };
    Axes axes() const { return {O, X, Y, Z}; }
    void to(const Axes& a) { O = a.O; X = a.X; Y = a.Y; Z = a.Z; }
    // Work in a frame of its own: x, y, z axes given in the current one.
    Axes in(V3 o, V3 x, V3 y, V3 z) { Axes was = axes(); V3 a = X * x.x + Y * x.y + Z * x.z, b = X * y.x + Y * y.y + Z * y.z, c = X * z.x + Y * z.y + Z * z.z; O = w(o); X = a; Y = b; Z = c; return was; }
    V3 w(V3 p) const { return O + X * p.x + Y * p.y + Z * p.z; }
    V3 wn(V3 n) const { return unit(X * n.x + Y * n.y + Z * n.z); }
    uint32_t v(V3 p, V3 n, double a = 0, double b = 0) { return m->add(w(p), wn(n), a, b, rnd); }
    void quad(V3 a, V3 b, V3 c, V3 d, V3 na, V3 nb, V3 nc, V3 nd) {
        double u = len(b - a), t = len(d - a); uint32_t i = v(a, na, 0, 0), j = v(b, nb, u, 0), k = v(c, nc, u, t), l = v(d, nd, 0, t); m->tri(i, j, k); m->tri(i, k, l);
    }
    void quad(V3 a, V3 b, V3 c, V3 d, V3 n) { quad(a, b, c, d, n, n, n, n); }
    void face(V3 a, V3 b, V3 c, V3 d) { quad(a, b, c, d, unit(cross(c - a, d - b))); }

    // A box, with its edges taken off by c so that they catch the light.
    void box(double x0, double x1, double y0, double y1, double z0, double z1, double c = .004) {
        fresh(); if (x1 < x0) std::swap(x0, x1); if (y1 < y0) std::swap(y0, y1); if (z1 < z0) std::swap(z0, z1);
        c = std::min(c, .3 * std::min(x1 - x0, std::min(y1 - y0, z1 - z0))); double lo[3] = {x0, y0, z0}, hi[3] = {x1, y1, z1};
        auto P = [&](double* q) { return V3{q[0], q[1], q[2]}; };
        for (int a = 0; a < 3; a++) for (int s = 0; s < 2; s++) {
            int b = (a + 1) % 3, d = (a + 2) % 3; double q[4][3], n[3] = {0, 0, 0}; n[a] = s ? 1 : -1;
            for (int k = 0; k < 4; k++) { q[k][a] = s ? hi[a] : lo[a]; q[k][b] = (k == 1 || k == 2) ? hi[b] - c : lo[b] + c; q[k][d] = k > 1 ? hi[d] - c : lo[d] + c; }
            quad(P(q[0]), P(q[1]), P(q[2]), P(q[3]), {n[0], n[1], n[2]});
        }
        if (c <= 0) return;
        for (int a = 0; a < 3; a++) for (int s = 0; s < 4; s++) {            // twelve edges
            int b = (a + 1) % 3, d = (a + 2) % 3, sb = s & 1, sd = s >> 1; double q[4][3], n[3] = {0, 0, 0}; n[b] = sb ? 1 : -1; n[d] = sd ? 1 : -1;
            for (int k = 0; k < 4; k++) { bool end = k == 1 || k == 2, first = k < 2; q[k][a] = end ? hi[a] - c : lo[a] + c; q[k][b] = first ? (sb ? hi[b] : lo[b]) : (sb ? hi[b] - c : lo[b] + c); q[k][d] = first ? (sd ? hi[d] - c : lo[d] + c) : (sd ? hi[d] : lo[d]); }
            quad(P(q[0]), P(q[1]), P(q[2]), P(q[3]), unit({n[0], n[1], n[2]}));
        }
    }
    // A profile carried along a path that lies in a plane with normal U. The profile's a runs along d x U, its b along U.
    // Listed so that the outside faces (-db, da): downwards for a cornice, inwards from the roof edge for a rake.
    void sweep(const std::vector<V3>& path, V3 U, const Loop& prof, bool closed = false, bool caps = true, double crease = 38, double level = 1e9, double side = 1e9) {
        fresh(); int n = (int)path.size(), segs = closed ? n : n - 1, np = (int)prof.size(); double cc = std::cos(crease * PI / 180);
        std::vector<V3> d(segs), s(segs); for (int i = 0; i < segs; i++) { d[i] = unit(path[(i + 1) % n] - path[i]); s[i] = unit(cross(d[i], U)); }
        auto mitre = [&](int i) { int a = closed ? (i + n - 1) % n : i - 1, b = i; if (!closed && (i == 0 || i == n - 1)) return s[i == 0 ? 0 : segs - 1]; return (s[a] + s[b]) * (1 / std::max(.25, 1 + dot(s[a], s[b]))); };
        auto across = [&](int i, int seg) { int a = closed ? (i + n - 1) % n : i - 1, b = i; if (!closed && (i == 0 || i == n - 1)) return s[seg]; return dot(s[a], s[b]) > .88 ? unit(s[a] + s[b]) : s[seg]; };
        std::vector<V2> e(np - 1); for (int j = 0; j + 1 < np; j++) { V2 q = prof[j + 1] - prof[j]; double l = std::hypot(q.x, q.y) + 1e-15; e[j] = {-q.y / l, q.x / l}; }
        auto pn = [&](int j, int edge) { int a = j - 1, b = j; if (a < 0 || b > np - 2) return e[edge]; double c = e[a].x * e[b].x + e[a].y * e[b].y; if (c < cc) return e[edge]; V2 q = e[a] + e[b]; double l = std::hypot(q.x, q.y); return V2{q.x / l, q.y / l}; };
        // where a profile point sits at a path point; at an open end it can be cut level at a given height
        auto at = [&](int i, V2 q) { V3 p = path[i] + mitre(i) * q.x + U * q.y; if (level < 1e8 && !closed && (i == 0 || i == n - 1)) { V3 e = d[i ? segs - 1 : 0]; if (std::fabs(e.z) > 1e-6) p = p + e * ((level - p.z) / e.z); if (std::fabs(p.x) > side) p = p + e * ((p.x > 0 ? side - p.x : -side - p.x) / e.x); } return p; };
        double run = 0;
        for (int i = 0; i < segs; i++) {
            int i2 = (i + 1) % n; V3 s0 = across(i, i), s1 = across(i2, i); double L = len(path[i2] - path[i]), girth = 0;
            for (int j = 0; j + 1 < np; j++) {
                V2 a = prof[j], b = prof[j + 1], na = pn(j, j), nb = pn(j + 1, j); double g = std::hypot(b.x - a.x, b.y - a.y);
                uint32_t q0 = v(at(i, a), unit(s0 * na.x + U * na.y), run, girth), q1 = v(at(i2, a), unit(s1 * na.x + U * na.y), run + L, girth);
                uint32_t q2 = v(at(i2, b), unit(s1 * nb.x + U * nb.y), run + L, girth + g), q3 = v(at(i, b), unit(s0 * nb.x + U * nb.y), run, girth + g);
                m->tri(q0, q1, q2); m->tri(q0, q2, q3); girth += g;
            }
            run += L;
        }
        if (caps && !closed) for (int k = 0; k < 2; k++) {
            Loop pts; std::vector<int> t; triangulate({prof}, pts, t); V3 nn = k ? d[segs - 1] : d[0] * -1; std::vector<uint32_t> id;
            for (V2 q : pts) id.push_back(v(at(k ? n - 1 : 0, q), nn, q.x, q.y));
            for (size_t i = 0; i + 2 < t.size(); i += 3) m->tri(id[t[i]], id[t[i + 1]], id[t[i + 2]]);
        }
    }
    // Turned on a lathe: the profile is (radius, height), from the bottom up.
    void lathe(V3 base, V3 axis, const Loop& prof, int n = 16, double crease = 50, double a0 = 0, double a1 = 2 * PI) {
        fresh(); axis = unit(axis); V3 r = std::fabs(axis.z) < .9 ? unit(cross(axis, {0, 0, 1})) : V3{1, 0, 0}, t = cross(axis, r); int np = (int)prof.size(); double cc = std::cos(crease * PI / 180);
        std::vector<V2> e(np - 1); for (int j = 0; j + 1 < np; j++) { V2 q = prof[j + 1] - prof[j]; double l = std::hypot(q.x, q.y) + 1e-15; e[j] = {q.y / l, -q.x / l}; }
        auto pn = [&](int j, int edge) { if (j < 1 || j > np - 2) return e[edge]; double c = e[j - 1].x * e[j].x + e[j - 1].y * e[j].y; if (c < cc) return e[edge]; V2 q = e[j - 1] + e[j]; double l = std::hypot(q.x, q.y); return V2{q.x / l, q.y / l}; };
        for (int j = 0; j + 1 < np; j++) { V2 a = prof[j], b = prof[j + 1], na = pn(j, j), nb = pn(j + 1, j);
            for (int i = 0; i < n; i++) {
                double p0 = a0 + (a1 - a0) * i / n, p1 = a0 + (a1 - a0) * (i + 1) / n; V3 d0 = r * std::cos(p0) + t * std::sin(p0), d1 = r * std::cos(p1) + t * std::sin(p1);
                uint32_t q0 = v(base + d0 * a.x + axis * a.y, unit(d0 * na.x + axis * na.y), p0, a.y), q1 = v(base + d1 * a.x + axis * a.y, unit(d1 * na.x + axis * na.y), p1, a.y);
                uint32_t q2 = v(base + d1 * b.x + axis * b.y, unit(d1 * nb.x + axis * nb.y), p1, b.y), q3 = v(base + d0 * b.x + axis * b.y, unit(d0 * nb.x + axis * nb.y), p0, b.y);
                if (a.x > 1e-9) m->tri(q0, q1, q2);
                if (b.x > 1e-9) m->tri(q0, q2, q3);
            }
        }
    }
    // Sawn from a board: an outline with holes in the (u, v) plane, t thick, its face towards n.
    void plate(V3 o, V3 u, V3 vv, V3 n, const Loops& loops, double t, double crease = 35, bool back = true) {
        fresh(); Loop pts; std::vector<int> tr; triangulate(loops, pts, tr); V3 f = o + n * t;
        for (int side = 0; side < (back ? 2 : 1); side++) { std::vector<uint32_t> id; for (V2 q : pts) id.push_back(v((side ? o : f) + u * q.x + vv * q.y, side ? n * -1 : n, q.x, q.y)); for (size_t i = 0; i + 2 < tr.size(); i += 3) m->tri(id[tr[i]], id[tr[i + 1]], id[tr[i + 2]]); }
        double cc = std::cos(crease * PI / 180);
        for (size_t k = 0; k < loops.size(); k++) {
            Loop p = facing(loops[k], k == 0); int c = (int)p.size(); std::vector<V2> e(c); for (int i = 0; i < c; i++) { V2 q = p[(i + 1) % c] - p[i]; double l = std::hypot(q.x, q.y) + 1e-15; e[i] = {q.y / l, -q.x / l}; }
            for (int i = 0; i < c; i++) {
                int j = (i + 1) % c, h = (i + c - 1) % c; V2 na = e[i], nb = e[i]; if (e[h].x * e[i].x + e[h].y * e[i].y > cc) na = e[h] + e[i]; if (e[j].x * e[i].x + e[j].y * e[i].y > cc) nb = e[j] + e[i];
                V3 A = u * p[i].x + vv * p[i].y, B = u * p[j].x + vv * p[j].y, NA = unit(u * na.x + vv * na.y), NB = unit(u * nb.x + vv * nb.y); quad(f + A, f + B, o + B, o + A, NA, NB, NB, NA);
            }
        }
    }
    // Carving: a height for every point of a panel W by H.
    void relief(V3 o, V3 u, V3 vv, V3 n, double W, double H, int nu, int nv, const std::function<double(double, double)>& f) {
        fresh(); std::vector<double> h((nu + 1) * (nv + 1)); auto at = [&](int i, int j) { return h[std::min(std::max(j, 0), nv) * (nu + 1) + std::min(std::max(i, 0), nu)]; };
        for (int j = 0; j <= nv; j++) for (int i = 0; i <= nu; i++) h[j * (nu + 1) + i] = f(W * i / nu, H * j / nv);
        std::vector<uint32_t> id(h.size()); double du = W / nu, dv = H / nv;
        for (int j = 0; j <= nv; j++) for (int i = 0; i <= nu; i++) {
            double gx = (at(i + 1, j) - at(i - 1, j)) / (((i > 0) + (i < nu)) * du), gy = (at(i, j + 1) - at(i, j - 1)) / (((j > 0) + (j < nv)) * dv);
            id[j * (nu + 1) + i] = v(o + u * (W * i / nu) + vv * (H * j / nv) + n * at(i, j), unit(n - u * gx - vv * gy), W * i / nu, H * j / nv);
        }
        for (int j = 0; j < nv; j++) for (int i = 0; i < nu; i++) { uint32_t a = id[j * (nu + 1) + i], b = id[j * (nu + 1) + i + 1], c = id[(j + 1) * (nu + 1) + i + 1], d = id[(j + 1) * (nu + 1) + i]; m->tri(a, b, c); m->tri(a, c, d); }
    }
    // A round bar along a path, with a radius at each point.
    void tube(const std::vector<V3>& p, const std::vector<double>& r, int n = 8) {
        fresh(); int c = (int)p.size(); V3 d0 = unit(p[1] - p[0]), a = unit(cross(d0, std::fabs(d0.z) < .9 ? V3{0, 0, 1} : V3{1, 0, 0})); std::vector<uint32_t> prev;
        double run = 0;
        for (int i = 0; i < c; i++) {
            V3 d = unit(p[std::min(i + 1, c - 1)] - p[std::max(i - 1, 0)]); a = unit(a - d * dot(a, d)); V3 b = cross(d, a); std::vector<uint32_t> ring; if (i) run += len(p[i] - p[i - 1]);
            for (int k = 0; k <= n; k++) { double t = 2 * PI * k / n; V3 q = a * std::cos(t) + b * std::sin(t); ring.push_back(v(p[i] + q * r[std::min(i, (int)r.size() - 1)], q, double(k) / n, run)); }
            if (i) for (int k = 0; k < n; k++) { m->tri(prev[k], prev[k + 1], ring[k + 1]); m->tri(prev[k], ring[k + 1], ring[k]); }
            prev = ring;
        }
    }
    void bar(V3 a, V3 b, double r, int n = 8) { tube({a, b}, {r, r}, n); }
};

}  // namespace kit
