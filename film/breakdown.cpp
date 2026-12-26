// breakdown.cpp -- the making-of shots, drawn without Arnold: pieces assembling, an exploded house, a tree growing, the street as mesh.
//   breakdown shot=build|explode|tree|street from=0 to=150 [w=1920 h=1080 ss=2]  > raw rgb24 frames
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <omp.h>
#include "../src/street.h"
#include "../src/settle.h"
using namespace kit;
struct Piece { V3 c; float t, spin; int part; };
struct Tri { uint32_t v[3]; int piece; };
int main(int argc, char** argv) {
    std::map<std::string, std::string> o; for (int i = 1; i < argc; i++) { std::string s = argv[i]; auto e = s.find('='); if (e != std::string::npos) o[s.substr(0, e)] = s.substr(e + 1); }
    auto num = [&](const char* k, double d) { return o.count(k) ? atof(o[k].c_str()) : d; }; const std::string shot = o["shot"]; const int W = (int)num("w", 1920), H = (int)num("h", 1080), ss = (int)num("ss", 2), F0 = (int)num("from", 0), F1 = (int)num("to", 1), N = (int)num("n", 150), step = (int)num("step", 1);
    std::map<std::string, std::string> b; b["view"] = "A"; if (shot == "build" || shot == "explode") b["only"] = "6"; if (shot == "tree") b["only"] = "t"; if (shot == "street") b["only"] = "01234568g7"; Kit K; build(K, b); if (shot != "tree") settle(K, "data/settle.bin");
    std::vector<V3> P, Nn; std::vector<float> R; std::vector<Tri> T; std::vector<Piece> Q; std::vector<Paint> pal; std::vector<int> kind; std::map<std::string, V3> gain;
    if (FILE* gf = fopen("data/scene.cfg", "r")) { char ln[512], nm[64]; double a, c, d; while (fgets(ln, 512, gf)) if (sscanf(ln, "gain.%63s = %lf , %lf , %lf", nm, &a, &c, &d) == 4) gain[nm] = {a, c, d}; fclose(gf); }
    V3 lo{1e9, 1e9, 1e9}, hi{-1e9, -1e9, -1e9}; const V3 foot{20.55, -5.9, 0};
    for (auto& q : K.parts) { const std::string& nm = q.first; if (nm.find("glass") != std::string::npos && nm != "leadglass" || shot == "tree" && nm == "core") continue; Mesh& m = q.second; if (m.I.empty()) continue; const size_t n = m.P.size() / 3, base = P.size(); const int part = (int)pal.size(); Paint p = paint(nm); if (gain.count(nm)) { p.c[0] *= gain[nm].x; p.c[1] *= gain[nm].y; p.c[2] *= gain[nm].z; } pal.push_back(p);
        kind.push_back(nm.find("leaf") == 0 || nm.find("box") == 0 || nm.find("bush") == 0 || nm.find("plum") == 0 ? 2 : nm.find("gold") != std::string::npos || nm.find("button") != std::string::npos || nm.find("knob") != std::string::npos || nm.find("fan") != std::string::npos || nm.find("curtain") != std::string::npos || nm.find("shade") != std::string::npos || nm.find("blind") != std::string::npos || nm == "leadglass" ? 1 : 0);
        std::vector<int> own(n); for (size_t a = 0; a < n;) { size_t e = a + 1; while (e < n && m.U[3 * e + 2] == m.U[3 * a + 2]) e++; V3 l{1e9, 1e9, 1e9}, h = l * -1; for (size_t j = a; j < e; j++) { V3 x = m.p((uint32_t)j); l = {std::min(l.x, x.x), std::min(l.y, x.y), std::min(l.z, x.z)}; h = {std::max(h.x, x.x), std::max(h.y, x.y), std::max(h.z, x.z)}; own[j] = (int)Q.size(); } Q.push_back({(l + h) * .5, 0, m.U[3 * a + 2], part}); a = e; }
        for (size_t j = 0; j < n; j++) { P.push_back(m.p((uint32_t)j)); Nn.push_back(m.n((uint32_t)j)); }
        for (size_t i = 0; i < m.I.size(); i += 3) { Tri t{{uint32_t(m.I[i] + base), uint32_t(m.I[i + 1] + base), uint32_t(m.I[i + 2] + base)}, own[m.I[i]]}; if (shot == "tree") { V3 c = P[t.v[0]] - foot; if (std::hypot(c.x, c.y) > 3.6 || kind.back() == 2 && c.z < -5.2) continue; } T.push_back(t); }
        m = Mesh(); }
    if (shot != "street") for (auto& t : T) for (int k = 0; k < 3; k++) { V3 x = P[t.v[k]]; lo = {std::min(lo.x, x.x), std::min(lo.y, x.y), std::min(lo.z, x.z)}; hi = {std::max(hi.x, x.x), std::max(hi.y, x.y), std::max(hi.z, x.z)}; } else lo = {-22, -6, -8}, hi = {24, 10, 6};
    if (shot == "build" || shot == "explode") { lo.y = std::max(lo.y, -4.); hi.y = std::min(hi.y, 5.); } const V3 mid = (lo + hi) * .5; fprintf(stderr, "%zu triangles, %zu pieces, box %.1f %.1f %.1f to %.1f %.1f %.1f\n", T.size(), Q.size(), lo.x, lo.y, lo.z, hi.x, hi.y, hi.z);
    for (auto& q : Q) { V3 r = q.c - lo; r = {r.x / (hi.x - lo.x), r.y / (hi.y - lo.y), r.z / (hi.z - lo.z)}; q.t = float(shot == "tree" ? 0 : clamp(.72 * r.z + .10 * r.x + .12 * (1 - clamp(r.y, 0, 1)) + .10 * h01(uint32_t(q.spin * 1e6)), 0, 1)); }
    if (shot == "tree") for (auto& q : Q) { V3 c = q.c - V3{foot.x, foot.y, lo.z}; q.t = float(kind[q.part] == 2 ? .34 + .5 * clamp(std::hypot(c.x, c.y) / 3.2, 0, 1) + .12 * h01(uint32_t(q.spin * 1e6)) : 0); }
    const int w = W * ss, h = H * ss, SM = 3000; std::vector<float> Z(size_t(w) * h), S(size_t(SM) * SM); std::vector<int> id(size_t(w) * h); std::vector<V3> A(P.size()), E(P.size()); std::vector<uint8_t> out(size_t(W) * H * 3); std::vector<int> pv(P.size(), -1); for (auto& t : T) for (int k : t.v) pv[k] = t.piece;
    for (int fr = F0; fr < F1; fr += step) { const double t = double(fr) / (N - 1); double e = 0, col = 0, wire = .8, yaw = 0, pitch = 0, dist = 0, fov = 30, grow = 2; V3 at = mid;
        if (shot == "build") { grow = -.05 + 1.25 * smooth(0, .92, t); yaw = mix(24, -20, t); pitch = mix(5, 10, smooth(0, 1, t)); dist = 50; wire = .85; }
        if (shot == "explode") { e = smooth(.06, .40, t) * (1 - smooth(.66, .95, t)); yaw = mix(-20, 36, smooth(0, 1, t)); pitch = mix(10, 15, std::sin(PI * t)); dist = 50 + 25 * e; col = smooth(.44, .62, t); wire = mix(.85, .16, col); }
        if (shot == "tree") { grow = -.02 + 1.12 * smooth(.02, .85, t); yaw = mix(-50, 25, t); pitch = 7; dist = 17; wire = mix(.9, .25, smooth(.8, 1, t)); col = smooth(.82, 1, t); at.z = lo.z + .52 * (hi.z - lo.z); }
        if (shot == "street") { double q = smooth(0, 1, t); yaw = mix(60, 24, q); pitch = mix(8, 15, q); dist = mix(42, 62, q); at = {mix(4, 1, q), 0, mix(-1.2, 1.2, q)}; fov = 38; wire = .8; }
        const double cy = std::cos(yaw * PI / 180), sy = std::sin(yaw * PI / 180), cp = std::cos(pitch * PI / 180), sp = std::sin(pitch * PI / 180); V3 dir{-sy * cp, cy * cp, -sp}, eye = at - dir * dist, r = unit(cross(dir, {0, 0, 1})), u = cross(r, dir); if (shot == "build" || shot == "explode") eye = eye + r * (dist * .10 * -1); if (shot == "tree") eye = eye + r * (dist * .07 * -1); const double f = w / 2 / std::tan(fov * PI / 360);
        #pragma omp parallel for num_threads(omp_get_max_threads())
        for (long i = 0; i < (long)P.size(); i++) { if (pv[i] < 0) continue; const Piece& q = Q[pv[i]]; V3 x = P[i];
            if (e > 0) { V3 d = q.c - mid; x = x + V3{d.x * .75, (d.y - .8) * 2.6 - .4, d.z * .55} * e; }
            if (grow < 1.5) { double a = clamp((grow - q.t) / .13, 0, 1); a = 1 - (1 - a) * (1 - a) * (1 - a); if (a <= 0) { A[i] = {0, 0, -1}; E[i] = {1e9, 0, 0}; continue; } if (shot == "tree") x = q.c + (x - q.c) * a; else x = x + V3{(q.spin - .5) * 1.4, -2.2, 2.6} * (1 - a) + (q.c - x) * (.5 * (1 - a)); }
            E[i] = x; V3 v = x - eye; double z = dot(v, dir); A[i] = {w / 2 + f * dot(v, r) / z, h / 2 - f * dot(v, u) / z, z}; }
        std::fill(Z.begin(), Z.end(), 1e30f); std::fill(id.begin(), id.end(), -1); std::fill(S.begin(), S.end(), 1e30f); const V3 L = unit(V3{-.55, -.62, .62}), la = unit(cross(L, {0, 0, 1})), lb = cross(la, L); const double span = shot == "street" ? 60 : shot == "tree" ? 8.5 : 17 + 14 * e, ls = SM / span; auto sh = [&](V3 x) { V3 d = x - at; return V3{SM / 2 + dot(d, la) * ls, SM / 2 + dot(d, lb) * ls, -dot(d, L)}; };
        #pragma omp parallel
        { const int me = omp_get_thread_num(), nt = omp_get_num_threads();
            auto draw = [&](V3 a, V3 b, V3 c, int X, int Y, std::vector<float>& B, std::vector<int>* I, int ti, bool persp) { const int ya = int(long(Y) * me / nt), yb = int(long(Y) * (me + 1) / nt); int y0 = std::max(ya, (int)std::ceil(std::min({a.y, b.y, c.y}) - .5)), y1 = std::min(yb - 1, (int)std::floor(std::max({a.y, b.y, c.y}) - .5)); if (y0 > y1) return; int x0 = std::max(0, (int)std::ceil(std::min({a.x, b.x, c.x}) - .5)), x1 = std::min(X - 1, (int)std::floor(std::max({a.x, b.x, c.x}) - .5)); if (x0 > x1) return;
                double G = (b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y); if (std::fabs(G) < 1e-9) return; G = 1 / G; const double za = persp ? 1 / a.z : a.z, zb = persp ? 1 / b.z : b.z, zc = persp ? 1 / c.z : c.z;
                for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { double p = x + .5 - a.x, q = y + .5 - a.y, v = (p * (c.y - a.y) - (c.x - a.x) * q) * G, g = ((b.x - a.x) * q - p * (b.y - a.y)) * G; if (v < 0 || g < 0 || v + g > 1) continue; double z = za + (zb - za) * v + (zc - za) * g; if (persp) z = 1 / z; size_t k = size_t(y) * X + x; if (z < B[k]) { B[k] = (float)z; if (I) (*I)[k] = ti; } } };
            for (size_t i = 0; i < T.size(); i++) { const uint32_t* v = T[i].v; if (A[v[0]].z < .3 || A[v[1]].z < .3 || A[v[2]].z < .3) continue; draw(A[v[0]], A[v[1]], A[v[2]], w, h, Z, &id, (int)i, true); draw(sh(E[v[0]]), sh(E[v[1]]), sh(E[v[2]]), SM, SM, S, nullptr, 0, false); }
        }
        #pragma omp parallel for schedule(dynamic, 8)
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { double C[3] = {0, 0, 0};
            for (int j = 0; j < ss; j++) for (int i = 0; i < ss; i++) { const int X = x * ss + i, Y = y * ss + j, ti = id[size_t(Y) * w + X]; double c[3]; if (ti < 0) { double g = double(Y) / h, d = std::hypot(double(X) / w - .6, g - .55); c[0] = .050 + .030 * g - .03 * d; c[1] = .088 + .055 * g - .05 * d; c[2] = .108 + .062 * g - .055 * d; for (int q = 0; q < 3; q++) C[q] += c[q]; continue; }
                const Tri& tr = T[ti]; const V3 &a = A[tr.v[0]], &bb = A[tr.v[1]], &cc = A[tr.v[2]]; double px = X + .5, py = Y + .5, G = (bb.x - a.x) * (cc.y - a.y) - (cc.x - a.x) * (bb.y - a.y), v = ((px - a.x) * (cc.y - a.y) - (cc.x - a.x) * (py - a.y)) / G, g = ((bb.x - a.x) * (py - a.y) - (px - a.x) * (bb.y - a.y)) / G, z = Z[size_t(Y) * w + X], m0 = (1 - v - g) / a.z * z, m1 = v / bb.z * z, m2 = g / cc.z * z;
                V3 n = unit(Nn[tr.v[0]] * m0 + Nn[tr.v[1]] * m1 + Nn[tr.v[2]] * m2), X3 = E[tr.v[0]] * m0 + E[tr.v[1]] * m1 + E[tr.v[2]] * m2, vd = unit(X3 - eye); if (dot(n, vd) > 0) n = n * -1;
                double lit = 0; V3 s = sh(X3 + n * .02 + L * .015); for (int q = 0; q < 4; q++) { int sx = int(s.x + (q & 1) * 1.4 - .7), syy = int(s.y + (q >> 1) * 1.4 - .7); lit += sx < 0 || syy < 0 || sx >= SM || syy >= SM || S[size_t(syy) * SM + sx] > s.z - .01 ? .25 : 0; }
                const double key = std::max(0., dot(n, L)) * lit, rim = std::pow(clamp(1 + dot(n, vd), 0, 1), 3), sky = .5 + .5 * n.z, hl = std::pow(std::max(0., dot(n, unit(L - vd))), 40) * lit; const Piece& pc = Q[tr.piece]; const int kd = kind[pc.part]; const Paint& pt = pal[pc.part];
                const double jit = .92 + .16 * pc.spin; double cl[3]; if (kd == 1) { cl[0] = .30 + .62 * key + .10 * sky + .35 * hl; cl[1] = .17 + .43 * key + .06 * sky + .3 * hl; cl[2] = .02 + .10 * key + .02 * sky + .15 * hl; } else if (kd == 2) { cl[0] = .04 + .11 * key + .02 * sky; cl[1] = .16 + .34 * key + .08 * sky; cl[2] = .17 + .33 * key + .09 * sky; } else { cl[0] = (.035 + .13 * key + .035 * sky) * jit + .22 * rim * .6 + .22 * hl; cl[1] = (.13 + .34 * key + .09 * sky) * jit + .5 * rim * .6 + .28 * hl; cl[2] = (.16 + .38 * key + .11 * sky) * jit + .55 * rim * .6 + .3 * hl; }
                for (int q = 0; q < 3; q++) { double al = pt.c[q] * (1 + pt.vary * (pc.spin - .5) * 2), ln = al * (key * (q == 0 ? 1.05 : q == 1 ? .97 : .84) + (.24 + .20 * sky) * (q == 0 ? .82 : q == 1 ? .95 : 1.18)) + .03 * hl, sr = std::pow(clamp(ln, 0, 1), 1 / 2.2); c[q] = mix(cl[q], sr, col); }
                double d = 1e9, Lm = 0; const V3* V[3] = {&a, &bb, &cc}; for (int q = 0; q < 3; q++) { const V3 &p = *V[q], &p2 = *V[(q + 1) % 3]; double ex = p2.x - p.x, ey = p2.y - p.y, l = std::hypot(ex, ey) + 1e-9; Lm = std::max(Lm, l); d = std::min(d, std::fabs(ex * (py - p.y) - ey * (px - p.x)) / l); }
                if (d < .55 * ss) { double q = wire * std::min(1., .10 + .9 * std::fabs(G) / Lm / (7. * ss)); const double lc[3] = {kd == 1 ? 1. : .80, kd == 1 ? .93 : .96, kd == 1 ? .72 : 1.}; for (int k = 0; k < 3; k++) c[k] = mix(c[k], lc[k], q); }
                for (int q = 0; q < 3; q++) C[q] += c[q]; }
            for (int q = 0; q < 3; q++) out[(size_t(y) * W + x) * 3 + q] = (uint8_t)(clamp(C[q] / (ss * ss), 0, 1) * 255 + .5); }
        fwrite(out.data(), 1, out.size(), stdout); fflush(stdout); }
}
