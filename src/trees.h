// trees.h -- the street's clipped fig trees: rounded glossy leaves in bunches, a hollow underside, and limbs traced from the photographs.
#pragma once
#include <functional>
#include <unordered_map>
#include "far.h"
#include "traces.h"
namespace kit {

// The two photographs' cameras, so that a leaf can be asked whether either picture shows one there.
struct View { V3 c, r, d, u; double f, cx, cy; double depth(V3 p) const { return dot(p - c, d); } V2 at(V3 p) const { V3 q = p - c; const double z = dot(q, d); return {cx + f * dot(q, r) / z, cy - f * dot(q, u) / z}; } V3 back(double px, double py, double z) const { return c + (d + r * ((px - cx) / f) - u * ((py - cy) / f)) * z; } };
inline const View& view(char w) { static const View A{{50.94303213, -24.18692602, -2.86546306}, {.44948415, .89310067, .01830813}, {-.89157094, .44725551, .07116020}, {.05536481, -.04830837, .99729687}, 13939.123435, 2859, 2129.5}, B{{45.62142007, -88.95056037, 4.29273672}, {.87530963, .48336479, .01383950}, {-.48348620, .87430272, .04284683}, {.00861074, -.04419545, .99898579}, 14247.208659, 3381, 2258.5}; return w == 'A' ? A : B; }
inline bool within(const std::vector<V2>& q, V2 p) { bool in = false; for (size_t i = 0, j = q.size() - 1; i < q.size(); j = i++) if ((q[i].y > p.y) != (q[j].y > p.y) && p.x < (q[j].x - q[i].x) * (p.y - q[i].y) / (q[j].y - q[i].y) + q[i].x) in = !in; return in; }

// A crown cut to the outlines both photographs show: along every direction it reaches as far as both pictures allow.
struct Crown {
    const Trace& T; Leafy L; static const int U = 144, V = 72; std::vector<double> S, H; std::vector<V3> lit;
    double soft(V3 d) const { return std::pow(std::pow(std::fabs(d.x), 2.5) + std::pow(std::fabs(d.y), 2.5) + std::pow(std::fabs(d.z), 2.5), -1 / 2.5); }
    V3 base(V3 d, double q) const { q *= soft(d); return T.c + V3{d.x * q * T.a, d.y * q * T.a, d.z * q * (d.z > 0 ? T.up : T.down)}; }
    static V3 way(double i, double j) { const double th = PI * j / V, ph = 2 * PI * i / U; return {std::sin(th) * std::cos(ph), std::sin(th) * std::sin(ph), std::cos(th)}; }
    double pull(V3 d) const { double ph = std::atan2(d.y, d.x) / (2 * PI) * U, th = std::acos(clamp(d.z, -1, 1)) / PI * V; if (ph < 0) ph += U; const int i = (int)ph % U, j = std::min(V - 1, (int)th); const double a = ph - std::floor(ph), b = th - j; const int i2 = (i + 1) % U; return (S[j * U + i] * (1 - a) + S[j * U + i2] * a) * (1 - b) + (S[(j + 1) * U + i] * (1 - a) + S[(j + 1) * U + i2] * a) * b; }
    V3 at(V3 d) const { return base(d, pull(d) * (1 + L.lump * (.10 * tuft(L, d) - .055))); }
    double azimuth(V3 p) const { return std::atan2(p.y - T.c.y, p.x - T.c.x); }
    double hem(double a) const { double u = a / (2 * PI) * U; u -= std::floor(u / U) * U; const int i = (int)u % U; return mix(H[i], H[(i + 1) % U], u - std::floor(u)); }
    bool bare(V3 p) const { bool claimed = false; for (const Look& k : T.looks) { const View& w = view(k.cam); if (w.depth(p) > w.depth(T.c) - .10 * T.a) continue; if (claimed) return false; V2 q = w.at(p); if (!k.bare.empty() && within(k.bare, q)) return true; if (k.cam == 'A' && !k.bare.empty()) claimed = within(k.rim, q); } return false; }      // where the first picture shows leaves, the second has no say
    // Whether something here would shade a limb that the photograph shows in the sun.
    bool shades(V3 p, double rho) const { static const V3 sun{-std::sin(7.5 * PI / 180) * std::cos(39.5 * PI / 180), -std::cos(7.5 * PI / 180) * std::cos(39.5 * PI / 180), std::sin(39.5 * PI / 180)}; for (const V3& q : lit) { V3 v = p - q; const double t = dot(v, sun); if (t < .05 || t > 3) continue; v = v - sun * t; if (dot(v, v) < rho * rho) return true; } return false; }
    Crown(const Trace& t, double lump) : T(t), L{t.c, t.a, t.a, t.up, t.down, 0, .07, "leaf", t.seed, lump}, S((V + 1) * U, 1.0), H(U, 0) {
        for (const Limb& l : T.limbs) if (l.lit) for (size_t i = 0; i + 1 < l.p.size(); i++) for (int j = 0; j < 3; j++) lit.push_back(l.p[i] + (l.p[i + 1] - l.p[i]) * (j / 3.));
        for (int j = 0; j <= V; j++) for (int i = 0; i < U; i++) { V3 d = way(i, j); double q = .25; for (; q < 1; q += .0125) { V3 p = base(d, q); bool in = true; for (const Look& k : T.looks) if (!within(k.rim, view(k.cam).at(p))) { in = false; break; } if (!in) break; } S[j * U + i] = std::min(1., q); }
        for (int pass = 0; pass < 2; pass++) { std::vector<double> Q = S; for (int j = 0; j <= V; j++) for (int i = 0; i < U; i++) { double w = 0, v = 0; for (int y = -1; y < 2; y++) for (int x = -1; x < 2; x++) { const int jj = std::min(V, std::max(0, j + y)); const double g = (x ? 1 : 2) * (y ? 1 : 2); w += g; v += g * Q[jj * U + (i + x + U) % U]; } S[j * U + i] = v / w; } }
        if (T.seed != 3 && T.seed != 301) for (int j = 0; j <= V; j++) for (int i = 0; i < U; i++) { double& q = S[j * U + i]; q -= .11 / len(base(way(i, j), 1) - T.c); }
        for (int i = 0; i < U; i++) { double wide = 0, z = 0; for (double j = V * .36; j < V; j += .25) { V3 p = at(way(i, j)); const double rho = std::hypot(p.x - T.c.x, p.y - T.c.y); wide = std::max(wide, rho); if (j > V * .46 && (bare(p) || rho < .76 * wide)) break; z = p.z; } H[i] = z; }
        if (T.seed != 3 && T.seed != 301) for (int i = 0; i < U; i++) {      // how low the leaves hang: read from the lower edge of each outline, for the side that faces that camera
            const double a = 2 * PI * i / U; double wide = 0; for (double j = V * .36; j < V * .7; j += .5) { V3 p = at(way(i, j)); wide = std::max(wide, std::hypot(p.x - T.c.x, p.y - T.c.y)); } double sw = .12, sz = .12 * H[i];
            for (const Look& k : T.looks) { const View& w = view(k.cam); V3 to = w.c - T.c; to.z = 0; to = unit(to); const double face = to.x * std::cos(a) + to.y * std::sin(a); if (face < -.25) continue; V3 p{T.c.x + .86 * wide * std::cos(a), T.c.y + .86 * wide * std::sin(a), H[i]}; const double px = w.at(p).x; double low = -1; for (size_t e = 0, f = k.rim.size() - 1; e < k.rim.size(); f = e++) { const V2 A = k.rim[e], B = k.rim[f]; if ((A.x > px) != (B.x > px)) low = std::max(low, A.y + (B.y - A.y) * (px - A.x) / (B.x - A.x)); }
                if (low < 0 || low > (k.cam == 'A' ? 4005 : 4500)) continue; for (int n = 0; n < 4; n++) p.z = w.back(px, low, w.depth(p)).z; const double g = (face + .25) * (face + .25); sw += g; sz += g * (p.z + (T.seed == 5 ? -.05 : .06)); }
            H[i] = sz / sw; }
        for (int pass = 0; pass < 2; pass++) { std::vector<double> Q = H; for (int i = 0; i < U; i++) H[i] = (Q[(i + U - 1) % U] + 2 * Q[i] + Q[(i + 1) % U]) / 4; }
    }
};

// One leaf: broadest past the middle, blunt, folded a little along its rib, drooping at the tip.
inline void figleaf(Kit& k, V3 p, V3 d, V3 n, double L) {
    V3 s = unit(cross(d, n)); n = cross(s, d); k.fresh(); static const double T[5] = {0, .22, .52, .82, 1}, W[5] = {.045, .140, .200, .155, 0}; uint32_t id[5][3];
    for (int i = 0; i < 5; i++) for (int j = 0; j < (i < 4 ? 3 : 1); j++) { const double t = T[i], w = (j - 1) * W[i] * (i < 4); id[i][j] = k.v(p + d * (L * t) + s * (L * w) + n * (L * (.07 * std::sin(PI * t) - .13 * t * t + .42 * std::fabs(w))), unit(n + s * (i < 4 ? -.42 * (j - 1) : 0) + d * (.30 * (t - .35))), t, (j - 1) * .5); }
    for (int i = 0; i < 3; i++) for (int j = 0; j < 2; j++) { k.m->tri(id[i][j], id[i][j + 1], id[i + 1][j + 1]); k.m->tri(id[i][j], id[i + 1][j + 1], id[i + 1][j]); } k.m->tri(id[3][0], id[3][1], id[4][0]); k.m->tri(id[3][1], id[3][2], id[4][0]);
}
// A shoot: leaves spiral up a short stem, the top ones young and yellow when the light reaches them.
inline void figshoot(Kit& k, V3 p, V3 g, double L, int m, double fresh, uint32_t s) {
    auto rnd = [&] { return h01(s++); }; V3 u = unit(cross(g, std::fabs(g.z) < .9 ? V3{0, 0, 1} : V3{1, 0, 0})), v = cross(g, u); const double spin = 6.28 * rnd(), stem = L * (.70 + .45 * rnd());
    for (int j = 0; j < m; j++) { const double t = (j + .5) / m, ph = spin + j * 2.4 + .5 * (rnd() - .5), open = mix(1.10, .25, t) + .40 * (rnd() - .5); V3 r = u * std::cos(ph) + v * std::sin(ph); k.mat(rnd() < fresh * smooth(.25, .75, t) ? "leaf.new" : "leaf"); figleaf(k, p + g * (stem * t), unit(g * std::cos(open) + r * std::sin(open)), unit(g * std::sin(open) - r * std::cos(open) + V3{0, 0, .25}), L * (.72 + .42 * rnd()) * (t > .8 ? .82 : 1)); }
}
// Points spread evenly over the crown: each new one keeps its distance from the rest.
struct Seat { V3 d, p, n; };
inline std::vector<Seat> strew(const Crown& C, double gap, int tries, uint32_t seed) {
    std::unordered_map<long long, std::vector<V3>> grid; std::vector<Seat> out; uint32_t s = seed; auto key = [&](int x, int y, int z) { return ((long long)x * 73856093LL) ^ ((long long)y * 19349663LL) ^ ((long long)z * 83492791LL); };
    for (int i = 0; i < tries; i++) { const double z = 1 - 2 * h01(s++), a = 2 * PI * h01(s++), q = std::sqrt(std::max(0., 1 - z * z)); V3 d{q * std::cos(a), q * std::sin(a), z}, p = C.at(d); const int gx = (int)std::floor(p.x / gap), gy = (int)std::floor(p.y / gap), gz = (int)std::floor(p.z / gap); bool ok = true;
        for (int x = -1; x < 2 && ok; x++) for (int y = -1; y < 2 && ok; y++) for (int w = -1; w < 2 && ok; w++) { auto f = grid.find(key(gx + x, gy + y, gz + w)); if (f != grid.end()) for (const V3& o : f->second) if (dot(o - p, o - p) < gap * gap) { ok = false; break; } } if (!ok) continue;
        grid[key(gx, gy, gz)].push_back(p); V3 e1 = unit(cross(d, std::fabs(d.z) < .9 ? V3{0, 0, 1} : V3{1, 0, 0})), e2 = cross(d, e1), n = unit(cross(C.at(unit(d + e1 * .035)) - p, C.at(unit(d + e2 * .035)) - p)); if (dot(n, d) < 0) n = n * -1; out.push_back({d, p, n}); }
    return out;
}
inline void figcrown(Kit& k, const Crown& C, double gap, double L) {
    k.set = ""; k.place({0, 0, 0}); const Trace& T = C.T; uint32_t s = T.seed * 7001u; k.seed = s; auto rnd = [&] { return h01(s++); }; auto ball = [&] { return V3{rnd() - .5, rnd() - .5, rnd() - .5}; };
    for (const Seat& q : strew(C, gap, 200000, T.seed * 311u)) {      // the clipped outside: shoots in bunches a hand across, dark between them
        const double b = clump(q.p * 7.4); if (q.p.z < C.hem(C.azimuth(q.p)) + .16 * (clump(q.p * 3.1) - .5) || b < .33 + .14 * rnd() || C.bare(q.p) || C.shades(q.p, .10 + .07 * rnd())) continue;
        const double top = smooth(-.25, .55, q.n.z); figshoot(k, q.p + q.n * (.30 * (b - .66) - .03), unit(q.n * .62 + V3{0, 0, .70} + ball() * .75), L, 5 + int(3 * rnd()), (.12 + .55 * top) * smooth(.40, .64, b), s * 131u); s++; }
    for (const Seat& q : strew(C, gap * 1.22, 120000, T.seed * 517u)) { V3 p = q.p - q.n * (.14 + .20 * rnd()); if (q.p.z < C.hem(C.azimuth(q.p)) + .06 || C.bare(p) || C.shades(p, .17)) continue; figshoot(k, p, unit(q.n * .55 + V3{0, 0, .45} + ball() * 1.2), L * 1.12, 6, .10, s * 137u); s++; }      // the leaves behind them
    // the dark inside: a dome whose ceiling is high over the trunk and comes down towards the rim
    k.mat("core"); const int U = 72, V = 36; std::vector<std::vector<uint32_t>> g; std::vector<std::vector<char>> open; auto roof = [&](V3 p) { const double a = C.azimuth(p), rho = std::hypot(p.x - T.c.x, p.y - T.c.y) / T.a; return mix(T.c.z + .36 * T.up, C.hem(a) + .26, smooth(.35, .82, rho)); };
    for (int j = 0; j <= V; j++) { std::vector<uint32_t> row; std::vector<char> gap1; for (int i = 0; i <= U; i++) { V3 d = Crown::way(double(i) * Crown::U / U, double(j) * Crown::V / V), o = C.at(d) - T.c, p = T.c + o * std::max(.45, 1 - .44 / len(o)); p.z = std::max(p.z, std::min(roof(p), T.c.z + .55 * T.up)); row.push_back(k.v(p, d)); gap1.push_back(C.shades(p, .22)); } g.push_back(row); open.push_back(gap1); }
    for (int j = 0; j < V; j++) for (int i = 0; i < U; i++) { if (open[j][i]) continue; k.m->tri(g[j][i], g[j][i + 1], g[j + 1][i + 1]); k.m->tri(g[j][i], g[j + 1][i + 1], g[j + 1][i]); }
    for (int i = 0; i < int(620 * T.a * T.a); i++) { const double a = 2 * PI * rnd(), q = .78 * std::sqrt(rnd()); V3 p{T.c.x + q * T.a * std::cos(a), T.c.y + q * T.a * std::sin(a), 0}; p.z = roof(p) - .02 - .10 * rnd(); if ((C.bare(p) && rnd() < .8) || C.shades(p, .16)) continue; figshoot(k, p, unit(ball() * 2 + V3{std::cos(a) * .5, std::sin(a) * .5, -.1}), L, 5, .05, s * 139u); s++; }      // and the leaves seen from underneath
}

struct Bough { std::vector<V3> p; double r0, r1; };
inline std::vector<V3> through(const std::vector<V3>& c, double step) {      // a smooth line through the points
    std::vector<V3> out; const int n = (int)c.size(); for (int i = 0; i + 1 < n; i++) { V3 a = c[std::max(0, i - 1)], b = c[i], d = c[i + 1], e = c[std::min(n - 1, i + 2)]; const int m = std::max(1, (int)std::lround(len(d - b) / step)); for (int j = 0; j < m; j++) { const double t = double(j) / m; out.push_back((b * 2 + (d - a) * t + (a * 2 - b * 5 + d * 4 - e) * (t * t) + (b * 3 - a - d * 3 + e) * (t * t * t)) * .5); } } out.push_back(c.back()); return out;
}
inline std::vector<V3> hermite(V3 a, V3 ta, V3 b, V3 tb, double step) { const double L = len(b - a); const int m = std::max(3, (int)std::lround(L / step)); std::vector<V3> o; for (int i = 0; i <= m; i++) { const double t = double(i) / m, t2 = t * t, t3 = t2 * t; o.push_back(a * (2 * t3 - 3 * t2 + 1) + ta * (L * (t3 - 2 * t2 + t)) + b * (3 * t2 - 2 * t3) + tb * (L * (t3 - t2))); } return o; }
// Draw a bough with the small crooks and swellings of a pruned tree.
inline void draw(Kit& k, const Bough& b, uint32_t s, double crook) {
    const int n = (int)b.p.size(); if (n < 2) return; std::vector<V3> p = b.p; std::vector<double> r(n); const double f1 = 5 + 4 * h01(s), f2 = 5 + 4 * h01(s + 1), a1 = 6.28 * h01(s + 2), a2 = 6.28 * h01(s + 3); double run = 0;
    for (int i = 0; i < n; i++) { if (i) run += len(b.p[i] - b.p[i - 1]); const double t = double(i) / (n - 1), e = std::min(1., run / .15) * std::sqrt(std::max(0., 1 - t * .3)); p[i] = p[i] + V3{std::sin(run * f1 + a1), std::sin(run * f2 + a2), .7 * std::sin(run * (f1 + f2) * .45 + a1 + a2)} * (crook * e); r[i] = mix(b.r0, b.r1, std::pow(t, .85)) * (1 + .10 * std::sin(run * 23 + a1) * std::sin(run * 9 + a2) + .22 * std::pow(std::max(0., std::sin(run * 6.1 + a2)), 14)); }
    if (n > 2) r[0] *= 1.12; k.tube(p, r, b.r0 > .045 ? 16 : b.r0 > .02 ? 10 : b.r0 > .008 ? 6 : 4);
}
struct Wood { int mains, subs, thirds, twigs; double reach; };
inline void figwood(Kit& k, const Crown& C, V3 foot, const Wood& W, double L) {
    const Trace& T = C.T; const V3 fork = T.fork; const double r0 = T.trunk; auto hem = [&](double a) { return C.hem(a); };
    k.set = ""; k.place({0, 0, 0}); k.mat("bark"); uint32_t s = T.seed * 911u + 5; auto rnd = [&] { return h01(s++); }; std::vector<Bough> mains, subs, thirds;
    // A limb doesn't sit on the trunk: it runs down inside it, as a ridge, so that the trunk seems to divide into its limbs.
    auto rooted = [&](std::vector<V3> c, double r) { V3 d = c[0] - fork; d.z = 0; if (len(d) < .02) d = c[1] - fork; d.z = 0; d = unit(d); const V3 ax = (foot - fork) * (1 / std::max(.1, fork.z - foot.z)); auto at = [&](double down, double out) { return fork + ax * down + d * out; }; if (c[0].z < fork.z - .02) c[0].z = fork.z - .02; std::vector<V3> q{at(.95, r0 * .72 - r), at(.55, r0 * .86 - r * .84), at(.24, r0 * .92 - r * .48)}; q.insert(q.end(), c.begin(), c.end()); return through(q, .05); };
    for (const Limb& l : T.limbs) { std::vector<V3> c = l.p; V3 e = c.back(), t = unit(e - c[c.size() - 2]); if (l.r1 > .0065) { c.push_back(e + unit(t + V3{0, 0, .35}) * .25); c.push_back(e + unit(t + V3{0, 0, .7}) * .50); } mains.push_back({l.r0 > .024 && T.seed != 3 ? rooted(c, l.r0) : through(c, .05), l.r0, l.r1 * .8}); }
    { std::vector<V3> c; std::vector<double> r; for (int i = 0; i <= 16; i++) { const double t = i / 16.; c.push_back(foot + (fork - foot) * t + V3{.05 * std::sin(t * 5 + T.seed), .05 * std::sin(t * 4), 0} * std::sin(PI * t)); r.push_back(r0 * (1 + .35 * std::pow(1 - t, 5) + .04 * std::pow(t, 6) + .03 * std::sin(t * 19))); } for (int i = 1; i <= 5; i++) { c.push_back(fork + V3{0, 0, .055 * i}); r.push_back(r0 * .94 * std::sqrt(std::max(.02, 1.04 - .20 * i))); } k.tube(c, r, 24); }
    auto inside = [&](double az, double dz, double q) { V3 d = unit(V3{std::cos(az) * std::sqrt(1 - dz * dz), std::sin(az) * std::sqrt(1 - dz * dz), dz}); return T.c + (C.at(d) - T.c) * q; };
    for (int i = 0; i < W.mains; i++) {                      // limbs that fan out from the fork to the inside of the crown
        const double az = 2 * PI * (i + .55 * rnd()) / W.mains + T.seed * 1.7, reach = .60 + .24 * rnd(); V3 e = inside(az, -.12 + .50 * rnd(), reach); e.z = std::max(e.z, hem(az) + .10); const double lift = .45 + .75 * rnd(); V3 a = fork + V3{std::cos(az), std::sin(az), 0} * (r0 * .45) + V3{0, 0, .10 * (rnd() - .6)}; const double rl = r0 * (.38 + .20 * rnd()); std::vector<V3> h = hermite(a, unit({std::cos(az), std::sin(az), lift}) * 1.1, e, unit({std::cos(az) * .7, std::sin(az) * .7, .8}) * .9, .16); mains.push_back({rooted(h, rl), rl, .020}); }
    auto sprout = [&](const std::vector<Bough>& from, std::vector<Bough>& to, int each, double t0, double thick, double rmax, double rend, double wander, double far0, double far1) {
        for (const Bough& b : from) { const int n = (int)b.p.size(); for (int j = 0; j < each; j++) { const double t = t0 + (1 - t0) * (j + rnd()) / each; const int i = std::min(n - 2, std::max(1, int(t * (n - 1)))); V3 a = b.p[i], tan = unit(b.p[i + 1] - b.p[i - 1]); const double ra = mix(b.r0, b.r1, std::pow(double(i) / (n - 1), .85)); V3 best = a; double score = 1e9;
                for (int q = 0; q < 14; q++) { const double az = C.azimuth(a + tan * .4) + wander * (rnd() - .5) * 2, dz = mix(-.30, .85, rnd()); V3 e = inside(az, dz, .74 + .18 * rnd()); if (e.z < hem(az) + .02) continue; const double l = len(e - a); if (l < far0) continue; const double c = std::fabs(l - mix(far0, far1, .5)) / far1 + .8 * (1 - dot(unit(e - a), tan)) + .15 * rnd(); if (c < score) { score = c; best = e; } } if (score > 1e8) continue;
                const double r = std::min(rmax, thick * ra) * (.75 + .5 * rnd()); V3 out = unit(best - a), side = unit(tan + out * .9 + V3{rnd() - .5, rnd() - .5, rnd() - .3} * .5); to.push_back({hermite(a, side, best, unit(out + V3{0, 0, .45}) * .8, .045), r, std::min(r * .45, rend)}); } } };
    std::vector<Bough> stout; for (const Bough& b : mains) if (b.r0 > .022) stout.push_back(b); sprout(stout, subs, W.subs, T.seed == 3 ? .42 : .58, .62, .030, .0085, .55, .35, W.reach); sprout(subs, thirds, W.thirds, .22, .60, .0125, .0040, .60, .18, .75);
    for (const Bough& b : mains) { draw(k, b, s, .014); s += 7; } for (const Bough& b : subs) { draw(k, b, s, .010); s += 7; } for (const Bough& b : thirds) { draw(k, b, s, .008); s += 7; }
    for (const Bough& b : thirds) { const int n = (int)b.p.size(); for (int j = 0; j < W.twigs; j++) { const int i = std::min(n - 2, std::max(1, int((.25 + .75 * (j + rnd()) / W.twigs) * (n - 1)))); V3 a = b.p[i], t = unit(b.p[i + 1] - b.p[i - 1]), g = unit(t + V3{rnd() - .5, rnd() - .5, rnd() - .30} * 1.5), e = a + g * (.14 + .22 * rnd()); k.mat("bark"); draw(k, {hermite(a, unit(t + g), e, unit(g + V3{0, 0, .5}), .05), .0042, .0022}, s, .004); s += 7; if (rnd() < (T.seed == 3 ? .75 : .35)) figshoot(k, e, unit(g + V3{0, 0, .4}), L, 5, .15, s * 57u); } }
}

inline void trees(Kit& k, double dense = 1) {
    for (const Trace& t : traces()) {
        const Crown C(t, t.seed == 3 ? 2.0 : 1.5); const bool near1 = t.seed == 3, known = !t.limbs.empty(); figcrown(k, C, (t.trunk > 0 ? .040 : .050) / std::sqrt(dense), .055); if (t.trunk <= 0) continue; figwood(k, C, {t.fork.x, t.fork.y, street(t.fork.x) - .1}, near1 ? Wood{1, 4, 5, 4, 1.2} : known ? Wood{1, 2, 5, 3, 1.0} : Wood{9, 3, 4, 3, 1.1}, .056);
        if (near1) {                                         // its far side seen from underneath: a thicket of twigs with half their leaves
            static const std::vector<V2> S{{4900, 3000}, {5000, 3020}, {5300, 3080}, {5500, 3130}, {5760, 3080}, {5760, 3500}, {5500, 3560}, {5300, 3640}, {5100, 3620}, {4950, 3560}, {4800, 3500}, {4750, 3450}, {4850, 3300}}; uint32_t s = 77001; auto rnd = [&] { return h01(s++); };
            for (int i = 0; i < 6800; i++) { V2 q{4740 + 1020 * rnd(), 2990 + 660 * rnd()}; const double z = 28.4 + 1.9 * rnd(); if (!within(S, q)) continue; V3 p = view('A').back(q.x, q.y, z); if (clump(p * 3.3) < .36 || clump(p * 8.5) < .47) continue; V3 out = unit(V3{p.x - t.fork.x, p.y - t.fork.y, .35 * (p.z - t.fork.z) + .25}), g = unit(out + V3{rnd() - .5, rnd() - .5, rnd() - .4} * 1.1); if (rnd() < .26) { k.mat("bark"); draw(k, {hermite(p - out * (.15 + .20 * rnd()), out, p, g, .06), .0042, .0022}, s, .008); } s += 7; if (rnd() < .85) figshoot(k, p - g * .04, g, .054, 4 + int(3 * rnd()), .08, s * 57u); s++; }
            for (V2 q : {V2{5130, 3700}, V2{5150, 3712}, V2{5185, 3735}, V2{5215, 3742}, V2{5240, 3752}, V2{5265, 3700}, V2{5280, 3720}, V2{5290, 3740}, V2{5262, 3790}, V2{5268, 3815}, V2{5250, 3842}, V2{5160, 3690}, V2{5205, 3720}, V2{5300, 3770}}) { V3 p = view('A').back(q.x, q.y, 27.95); figshoot(k, p, unit(V3{rnd() - .5, rnd() - .5, rnd() * .6 - .2}), .058, 5, .15, s * 57u); s++; } } }
    for (auto& h : {V3{15.7, -.95, -6.22}, V3{18.85, -1.95, -6.05}}) { Leafy hedge{h, .75, .55, .32, .5, int(1500 * dense), .050, "leaf", 401 + uint32_t(h.x * 10), 1.4}; crown(k, hedge, true, true); }
    { Leafy ball{{15.51 - 2.86, .045 + 1.68, 1.50 - 6.10}, .30, .30, .31, .30, int(1100 * dense), .030, "box", 411, .8}; crown(k, ball, true, true); k.set = "6."; k.place({15.51, .045, 1.50}); k.mat("trim"); k.lathe({-2.86, 1.68, -6.86}, {0, 0, 1}, {{.16, 0}, {.17, .03}, {.14, .05}, {.16, .09}, {.24, .30}, {.255, .34}, {.29, .355}, {.29, .385}, {.24, .39}, {.22, .36}, {0, .35}}, 24); k.set = ""; k.place({0, 0, 0}); }      // the topiary by the white house's door
    { V3 o{7.66 - 2.26, .013 + .79, .66 - 6.92}; k.mat("*concrete"); k.lathe(o, {0, 0, 1}, {{.11, 0}, {.12, .03}, {.07, .07}, {.08, .11}, {.17, .22}, {.18, .30}, {.21, .32}, {.21, .345}, {.16, .35}, {0, .33}}, 20); Leafy pot{{o.x, o.y, o.z + .50}, .20, .20, .22, .16, int(150 * dense), .055, "plum", 421, 1}; crown(k, pot, false, true); }
    Leafy bush{{-23.75, -4.1, -7.1}, 4.0, 1.12, 2.45, 6.0, int(26000 * dense), .060, "bush", 77, 3.6}; crown(k, bush, true, true); Leafy dark{{-19.4, -3.5, -7.4}, 1.05, .95, 1.55, 4.0, int(2600 * dense), .050, "leaf", 78, 1.4}; crown(k, dark, true, true);
    Leafy plum{{-28.3, -.30, -5.80}, .95, .65, .75, .85, int(560 * dense), .062, "plum", 91, 2.2}; crown(k, plum, false); limbs(k, plum, {-28.3, -.30, -10.5}, {-28.3, -.30, -6.75}, .045, 170, 4);
}
}  // namespace kit
