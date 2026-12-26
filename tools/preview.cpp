// prev.cpp -- a quick look without Arnold: z-buffer, sun shadow map, and sky light from a few dozen more shadow maps.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#ifdef _OPENMP
#include <omp.h>
#endif
#include <cstdio>
#include "../src/street.h"
#include "../src/settle.h"
using namespace kit;
struct Cam { double W, H, f; V3 c, r, d, u; };
static Cam load(const char* path, const std::string& want) {
    FILE* f = fopen(path, "r"); char n[16]; Cam k; while (fscanf(f, "%15s %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf", n, &k.W, &k.H, &k.f, &k.c.x, &k.c.y, &k.c.z, &k.r.x, &k.r.y, &k.r.z, &k.d.x, &k.d.y, &k.d.z, &k.u.x, &k.u.y, &k.u.z) == 16) if (want == n) { fclose(f); return k; }
    fprintf(stderr, "no camera %s\n", want.c_str()); exit(1);
}
struct Tri { float p[9], n[9]; float r; uint16_t m; float c[3]; };
struct Map { int S; float x0, y0, s; V3 a, b, d; std::vector<float> z; };
int main(int argc, char** argv) {
    std::map<std::string, std::string> o; for (int i = 1; i < argc; i++) { std::string s = argv[i]; auto e = s.find('='); if (e != std::string::npos) o[s.substr(0, e)] = s.substr(e + 1); }
    auto num = [&](const char* k, double d) { return o.count(k) ? atof(o[k].c_str()) : d; };
    auto T = [] { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }; double t0 = T();
    Kit K; build(K, o); if (o.count("settle")) settle(K, o["settle"].c_str()); std::vector<Tri> tris; std::vector<std::string> names; size_t nv = 0;
    for (auto& q : K.parts) { if (q.first == "glass") continue; Mesh& m = q.second; nv += m.P.size() / 3; uint16_t id = (uint16_t)names.size(); names.push_back(q.first); for (size_t i = 0; i < m.I.size(); i += 3) { Tri t; for (int k = 0; k < 3; k++) for (int c = 0; c < 3; c++) { t.p[3 * k + c] = m.P[3 * m.I[i + k] + c]; t.n[3 * k + c] = m.N[3 * m.I[i + k] + c]; } t.r = m.U[3 * m.I[i] + 2]; for (int c = 0; c < 3; c++) t.c[c] = m.C.empty() ? -1.f : m.C[3 * m.I[i] + c]; t.m = id; tris.push_back(t); } }
    if (o.count("probe")) {       // what is seen at a pixel, and what stands between it and the sun
        Cam c = load(o.count("cams") ? o["cams"].c_str() : "cams.txt", o.count("cam") ? o["cam"] : "A"); double az = num("az", 32) * PI / 180, el = num("el", 34) * PI / 180; V3 sun{-std::sin(az) * std::cos(el), -std::cos(az) * std::cos(el), std::sin(el)};
        auto cast = [&](V3 a, V3 d, double lo) { std::vector<std::pair<double, int>> h; for (size_t i = 0; i < tris.size(); i++) { const float* q = tris[i].p; V3 A{q[0], q[1], q[2]}, e1 = V3{q[3], q[4], q[5]} - A, e2 = V3{q[6], q[7], q[8]} - A, pv = cross(d, e2); double det = dot(e1, pv); if (std::fabs(det) < 1e-14) continue; V3 tv = a - A; double u = dot(tv, pv) / det; if (u < 0 || u > 1) continue; V3 qv = cross(tv, e1); double v = dot(d, qv) / det; if (v < 0 || u + v > 1) continue; double t = dot(e2, qv) / det; if (t > lo) h.push_back({t, (int)i}); } std::sort(h.begin(), h.end()); return h; };
        std::string all = o["probe"]; size_t at = 0; while (at < all.size()) { size_t e = all.find(':', at); if (e == std::string::npos) e = all.size(); double x, y; sscanf(all.substr(at, e - at).c_str(), "%lf,%lf", &x, &y); at = e + 1; V3 r = unit(c.d + c.r * ((x - c.W / 2) / c.f) - c.u * ((y - c.H / 2) / c.f)); auto h = cast(c.c, r, .5); if (h.empty()) { printf("%.0f,%.0f sky\n", x, y); continue; } V3 p = c.c + r * h[0].first; const Tri& t = tris[h[0].second]; V3 n{t.n[0], t.n[1], t.n[2]}; if (dot(n, r) > 0) n = n * -1; printf("%.0f,%.0f: %s at (%.2f %.2f %.2f) n (%.2f %.2f %.2f) cos %.2f; sun meets", x, y, names[t.m].c_str(), p.x, p.y, p.z, n.x, n.y, n.z, dot(n, sun)); auto g = cast(p + n * .002, sun, .003); int m = 0; for (auto& q : g) if (m++ < 6) { V3 w = p + sun * q.first; printf("  %s @%.2f (%.2f %.2f %.2f)", names[tris[q.second].m].c_str(), q.first, w.x, w.y, w.z); } printf("\n"); }
        return 0;
    }
    double t1 = T(); if (o.count("stats")) for (auto& q : K.parts) printf("%-16s %8zu tris\n", q.first.c_str(), q.second.I.size() / 3);
    Cam c = load(o.count("cams") ? o["cams"].c_str() : "cams.txt", o.count("cam") ? o["cam"] : "A"); int ss = (int)num("ss", 2); double sc = num("scale", .25) * ss;
    double cx0 = num("x0", 0), cy0 = num("y0", 0), cx1 = num("x1", c.W), cy1 = num("y1", c.H); int W = int((cx1 - cx0) * sc) / ss * ss, H = int((cy1 - cy0) * sc) / ss * ss;
    std::vector<float> Z(size_t(W) * H, 1e30f); std::vector<int> id(size_t(W) * H, -1); std::vector<float> B(size_t(W) * H * 2);
    #pragma omp parallel num_threads(2)
    {
        int me = 0, nt = 1;
        #ifdef _OPENMP
        me = omp_get_thread_num(); nt = omp_get_num_threads();
        #endif
        int yA = H * me / nt, yB = H * (me + 1) / nt;
        for (size_t t = 0; t < tris.size(); t++) {
            double sx[3], sy[3], iz[3]; bool ok = true;
            for (int k = 0; k < 3; k++) { V3 p = V3{tris[t].p[3 * k], tris[t].p[3 * k + 1], tris[t].p[3 * k + 2]} - c.c; double q = dot(p, c.d); if (q < .5) { ok = false; break; } iz[k] = 1 / q; sx[k] = (c.W / 2 + c.f * dot(p, c.r) / q - cx0) * sc; sy[k] = (c.H / 2 - c.f * dot(p, c.u) / q - cy0) * sc; }
            if (!ok) continue; int x0 = std::max(0, (int)std::ceil(std::min({sx[0], sx[1], sx[2]}) - .5)), x1 = std::min(W - 1, (int)std::floor(std::max({sx[0], sx[1], sx[2]}) - .5)), y0 = std::max(yA, (int)std::ceil(std::min({sy[0], sy[1], sy[2]}) - .5)), y1 = std::min(yB - 1, (int)std::floor(std::max({sy[0], sy[1], sy[2]}) - .5));
            if (x0 > x1 || y0 > y1) continue; double A = (sx[1] - sx[0]) * (sy[2] - sy[0]) - (sx[2] - sx[0]) * (sy[1] - sy[0]); if (std::fabs(A) < 1e-12) continue; double ia = 1 / A;
            for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
                double px = x + .5, py = y + .5, b1 = ((px - sx[0]) * (sy[2] - sy[0]) - (sx[2] - sx[0]) * (py - sy[0])) * ia, b2 = ((sx[1] - sx[0]) * (py - sy[0]) - (px - sx[0]) * (sy[1] - sy[0])) * ia, b0 = 1 - b1 - b2; if (b0 < 0 || b1 < 0 || b2 < 0) continue;
                double q = b0 * iz[0] + b1 * iz[1] + b2 * iz[2]; float z = float(1 / q); size_t i = size_t(y) * W + x; if (z < Z[i]) { Z[i] = z; id[i] = (int)t; B[2 * i] = float(b1 * iz[1] / q); B[2 * i + 1] = float(b2 * iz[2] / q); }
            }
        }
    }
    double t2 = T();
    // light: the sun, then a dome of directions
    double az = num("az", 32) * PI / 180, el = num("el", 34) * PI / 180; V3 sun{-std::sin(az) * std::cos(el), -std::cos(az) * std::cos(el), std::sin(el)};   // az: from straight on, towards the left
    std::vector<V3> dirs{sun}; int nd = (int)num("dome", 40); for (int i = 0; i < nd; i++) { double z = (i + .5) / nd, p = i * 2.39996323; dirs.push_back({std::sqrt(1 - z * z) * std::cos(p), std::sqrt(1 - z * z) * std::sin(p), z}); }
    V3 lo{-34, -14, -12}, hi{28, 14, 10}; std::vector<Map> maps(dirs.size());
    #pragma omp parallel for schedule(dynamic, 1) num_threads(2)
    for (int k = 0; k < (int)dirs.size(); k++) {
        Map& M = maps[k]; M.d = dirs[k]; M.a = unit(cross(M.d, std::fabs(M.d.z) < .95 ? V3{0, 0, 1} : V3{1, 0, 0})); M.b = cross(M.a, M.d); double ax = 1e9, ay = 1e9, bx = -1e9, by = -1e9;
        for (int i = 0; i < 8; i++) { V3 p{i & 1 ? hi.x : lo.x, i & 2 ? hi.y : lo.y, i & 4 ? hi.z : lo.z}; double u = dot(p, M.a), v = dot(p, M.b); ax = std::min(ax, u); bx = std::max(bx, u); ay = std::min(ay, v); by = std::max(by, v); }
        M.S = k ? 1100 : 6500; M.x0 = (float)ax; M.y0 = (float)ay; M.s = float(M.S / std::max(bx - ax, by - ay)); M.z.assign(size_t(M.S) * M.S, -1e30f);
        for (const Tri& t : tris) {
            if (names[t.m] == "glass" || names[t.m] == "leadglass") continue;
            float sx[3], sy[3], sz[3]; for (int q = 0; q < 3; q++) { V3 p{t.p[3 * q], t.p[3 * q + 1], t.p[3 * q + 2]}; sx[q] = float((dot(p, M.a) - M.x0) * M.s); sy[q] = float((dot(p, M.b) - M.y0) * M.s); sz[q] = (float)dot(p, M.d); }
            int x0 = std::max(0, (int)std::ceil(std::min({sx[0], sx[1], sx[2]}) - .5f)), x1 = std::min(M.S - 1, (int)std::floor(std::max({sx[0], sx[1], sx[2]}) - .5f)), y0 = std::max(0, (int)std::ceil(std::min({sy[0], sy[1], sy[2]}) - .5f)), y1 = std::min(M.S - 1, (int)std::floor(std::max({sy[0], sy[1], sy[2]}) - .5f)); if (x0 > x1 || y0 > y1) continue;
            float A = (sx[1] - sx[0]) * (sy[2] - sy[0]) - (sx[2] - sx[0]) * (sy[1] - sy[0]); if (std::fabs(A) < 1e-9f) continue; float ia = 1 / A;
            for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { float px = x + .5f, py = y + .5f, b1 = ((px - sx[0]) * (sy[2] - sy[0]) - (sx[2] - sx[0]) * (py - sy[0])) * ia, b2 = ((sx[1] - sx[0]) * (py - sy[0]) - (px - sx[0]) * (sy[1] - sy[0])) * ia; if (b1 < 0 || b2 < 0 || b1 + b2 > 1) continue; float z = sz[0] + (sz[1] - sz[0]) * b1 + (sz[2] - sz[0]) * b2, &q = M.z[size_t(y) * M.S + x]; if (z > q) q = z; }
        }
    }
    auto seen = [&](const Map& M, V3 p, V3 n) { double tex = 1.5 / M.s; V3 q = p + n * (tex * 1.2) + M.d * tex; int x = int((dot(q, M.a) - M.x0) * M.s), y = int((dot(q, M.b) - M.y0) * M.s); if (x < 0 || y < 0 || x >= M.S || y >= M.S) return 1.0; return M.z[size_t(y) * M.S + x] < dot(q, M.d) + tex * .6 ? 1.0 : 0.0; };
    double t3 = T(); int w = W / ss, h = H / ss; std::vector<uint8_t> out(size_t(w) * h * 3); std::vector<uint8_t> ids(size_t(w) * h * 2, 255); std::map<std::string, V3> gain; if (FILE* gf = fopen(o.count("cfg") ? o["cfg"].c_str() : "data/scene.cfg", "r")) { char ln[512], nm[64]; double a, b, c0; while (fgets(ln, 512, gf)) if (sscanf(ln, "gain.%63s = %lf , %lf , %lf", nm, &a, &b, &c0) == 4) gain[nm] = {a, b, c0}; fclose(gf); } std::vector<Paint> pal; for (auto& n : names) { Paint p = paint(n); if (gain.count(n)) { p.c[0] *= gain[n].x; p.c[1] *= gain[n].y; p.c[2] *= gain[n].z; } pal.push_back(p); } std::vector<float> dep(size_t(w) * h), lin(size_t(w) * h * 3), sunv(size_t(w) * h);
    double sunE = num("sun", 3.1), skyE = num("sky", .75), exp = num("exp", .36);
    #pragma omp parallel for schedule(dynamic, 8) num_threads(2)
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        double C[3] = {0, 0, 0}, C3 = 0;
        for (int j = 0; j < ss; j++) for (int i = 0; i < ss; i++) {
            size_t k = size_t(y * ss + j) * W + x * ss + i; double L[3];
            V3 ray = unit(c.d + c.r * (((x * ss + i + .5) / sc + cx0 - c.W / 2) / c.f) - c.u * (((y * ss + j + .5) / sc + cy0 - c.H / 2) / c.f));
            if (id[k] < 0) { double t = clamp((ray.z + .02) / .3, 0, 1); L[0] = mix(.42, .16, t); L[1] = mix(.68, .33, t); L[2] = mix(1.02, .72, t); }
            else {
                const Tri& t = tris[id[k]]; double b1 = B[2 * k], b2 = B[2 * k + 1], b0 = 1 - b1 - b2; V3 n = unit({b0 * t.n[0] + b1 * t.n[3] + b2 * t.n[6], b0 * t.n[1] + b1 * t.n[4] + b2 * t.n[7], b0 * t.n[2] + b1 * t.n[5] + b2 * t.n[8]}), p = c.c + ray * (Z[k] / dot(ray, c.d)); if (dot(n, ray) > 0) n = n * -1;
                double s = std::max(0., dot(n, sun)); if (s > 0) s *= seen(maps[0], p, n); C3 += s / (ss * ss); double sk[3] = {0, 0, 0}, wt = 0; for (int q = 1; q < (int)maps.size(); q++) { double a = dot(n, maps[q].d); if (a <= 0) continue; double vis = seen(maps[q], p, n); sk[0] += a * (vis * .62 + (1 - vis) * .35); sk[1] += a * (vis * .85 + (1 - vis) * .33); sk[2] += a * (vis * 1.25 + (1 - vis) * .31); } wt = 2.0 / nd; double low = .5 * (1 - n.z);
                const Paint& P = pal[t.m]; double g = 1 + P.vary * (t.r - .5) * 2; double e[3] = {sunE * s * 1.0 + skyE * (sk[0] * wt + low * .38), sunE * s * .93 + skyE * (sk[1] * wt + low * .36), sunE * s * .82 + skyE * (sk[2] * wt + low * .30)};
                for (int q = 0; q < 3; q++) L[q] = (t.c[0] < 0 ? P.c[q] : t.c[q]) * g * e[q];
                if (P.kind == 'g') { V3 r = ray - n * (2 * dot(ray, n)); double f = .04 + .96 * std::pow(1 - std::fabs(dot(ray, n)), 5), up = smooth(-.02, .06, r.z); L[0] = f * mix(.05, .5, up) + .01; L[1] = f * mix(.07, .8, up) + .01; L[2] = f * mix(.03, 1.2, up) + .01; }
            }
            for (int q = 0; q < 3; q++) C[q] += L[q] / (ss * ss);
        }
        size_t k = size_t(y * ss) * W + x * ss, i = size_t(y) * w + x; uint16_t m = id[k] < 0 ? 65535 : tris[id[k]].m; memcpy(&ids[2 * i], &m, 2); dep[i] = Z[k]; sunv[i] = (float)C3;
        for (int q = 0; q < 3; q++) { lin[3 * i + q] = (float)C[q]; double v = clamp(C[q] * exp, 0, 1); v = v <= .0031308 ? 12.92 * v : 1.055 * std::pow(v, 1 / 2.4) - .055; out[3 * i + q] = uint8_t(v * 255 + .5); }
    }
    std::string base = o.count("out") ? o["out"] : "/tmp/prev"; FILE* f = fopen((base + ".ppm").c_str(), "wb"); fprintf(f, "P6\n%d %d\n255\n", w, h); fwrite(out.data(), 1, out.size(), f); fclose(f);
    f = fopen((base + ".ids").c_str(), "wb"); fwrite(ids.data(), 1, ids.size(), f); fclose(f); f = fopen((base + ".names").c_str(), "w"); for (auto& n : names) fprintf(f, "%s\n", n.c_str()); fclose(f); f = fopen((base + ".sun").c_str(), "wb"); fwrite(sunv.data(), 4, sunv.size(), f); fclose(f); f = fopen((base + ".dep").c_str(), "wb"); fwrite(dep.data(), 4, dep.size(), f); fclose(f);
    printf("%zu tris, %zu verts, %dx%d  build %.1fs  raster %.1fs  light %.1fs  shade %.1fs\n", tris.size(), nv, w, h, t1 - t0, t2 - t1, t3 - t2, T() - t3);
}
