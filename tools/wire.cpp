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
struct Tri { float p[9]; int own; };
struct Map { int S; float x0, y0, s; V3 a, b, d; std::vector<float> z; };
int main(int argc, char** argv) {
    std::map<std::string, std::string> o; for (int i = 1; i < argc; i++) { std::string s = argv[i]; auto e = s.find('='); if (e != std::string::npos) o[s.substr(0, e)] = s.substr(e + 1); }
    auto num = [&](const char* k, double d) { return o.count(k) ? atof(o[k].c_str()) : d; };
    auto T = [] { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }; double t0 = T();
    Kit K; build(K, o); if (o.count("settle")) settle(K, o["settle"].c_str()); std::map<const Mesh*, std::vector<int>> own; { std::map<std::string, int> cnt; int np = pieces(K, [&](int i, Mesh& m, size_t a, size_t b, const std::string& p) { auto& w = own[&m]; w.resize(m.P.size() / 3, -1); for (size_t j = a; j < b; j++) w[j] = i; cnt[p]++; }); printf("%d pieces\n", np); if (o.count("list")) { FILE* f = fopen(o["list"].c_str(), "w"); for (auto& c : cnt) fprintf(f, "%s %d\n", c.first.c_str(), c.second); fclose(f); } if (o.count("stats")) for (auto& c : cnt) printf("%s:%d ", c.first.c_str(), c.second); } std::vector<Tri> tris; std::vector<std::string> names; size_t nv = 0;
    { size_t c = 0; for (auto& q : K.parts) c += q.second.I.size() / 3; tris.reserve(c); }
    for (auto& q : K.parts) { if (q.first.find("glass") != std::string::npos) continue; Mesh& m = q.second; for (size_t i = 0; i < m.I.size(); i += 3) { Tri t; { auto it = own.find(&m); t.own = it == own.end() || it->second.empty() ? -1 : it->second[m.I[i]]; } for (int k = 0; k < 3; k++) for (int c = 0; c < 3; c++) t.p[3 * k + c] = m.P[3 * m.I[i + k] + c]; tris.push_back(t); } m = Mesh(); }
    double t1 = T(); if (o.count("stats")) for (auto& q : K.parts) printf("%-16s %8zu tris\n", q.first.c_str(), q.second.I.size() / 3);
    Cam c = load(o.count("cams") ? o["cams"].c_str() : "cams.txt", o.count("cam") ? o["cam"] : "A"); int ss = (int)num("ss", 2); double sc = num("scale", .25) * ss;
    double cx0 = num("x0", 0), cy0 = num("y0", 0), cx1 = num("x1", c.W), cy1 = num("y1", c.H); int W = int((cx1 - cx0) * sc) / ss * ss, H = int((cy1 - cy0) * sc) / ss * ss;
    std::vector<float> Z(size_t(W) * H, 1e30f); std::vector<int> id(size_t(W) * H, -1);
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
                double q = b0 * iz[0] + b1 * iz[1] + b2 * iz[2]; float z = float(1 / q); size_t i = size_t(y) * W + x; if (z < Z[i]) { Z[i] = z; id[i] = (int)t; }
            }
        }
    }

    if (o.count("zout")) { FILE* f = fopen(o["zout"].c_str(), "wb"); fwrite(Z.data(), 4, Z.size(), f); for (int& q : id) q = q < 0 ? -2 : tris[q].own; fwrite(id.data(), 4, id.size(), f); fclose(f); printf("%d %d\n", W, H); return 0; }
    int w = W / ss, h = H / ss; double half = num("half", .6), full = num("full", 7); std::vector<uint8_t> out(size_t(w) * h);
    #pragma omp parallel for schedule(dynamic, 8) num_threads(2)
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { double a = 0;
        for (int j = 0; j < ss; j++) for (int i = 0; i < ss; i++) { int t = id[size_t(y * ss + j) * W + x * ss + i]; if (t < 0) continue; double sx[3], sy[3];
            for (int k = 0; k < 3; k++) { V3 p = V3{tris[t].p[3 * k], tris[t].p[3 * k + 1], tris[t].p[3 * k + 2]} - c.c; double q = dot(p, c.d); sx[k] = (c.W / 2 + c.f * dot(p, c.r) / q - cx0) * sc / ss; sy[k] = (c.H / 2 - c.f * dot(p, c.u) / q - cy0) * sc / ss; }
            double A = std::fabs((sx[1] - sx[0]) * (sy[2] - sy[0]) - (sx[2] - sx[0]) * (sy[1] - sy[0])), px = x + (i + .5) / ss, py = y + (j + .5) / ss, d = 1e9, L = 0;
            for (int k = 0; k < 3; k++) { int n = (k + 1) % 3; double ex = sx[n] - sx[k], ey = sy[n] - sy[k], l = std::hypot(ex, ey) + 1e-9; L = std::max(L, l); d = std::min(d, std::fabs(ex * (py - sy[k]) - ey * (px - sx[k])) / l); }
            if (d < half) a += std::min(1., .22 + .78 * (A / L) / full); }      // triangles only a few pixels tall are drawn fainter, or they would fill in solid
        out[size_t(y) * w + x] = (uint8_t)(255 * a / (ss * ss) + .5); }
    FILE* f = fopen(o["out"].c_str(), "wb"); fprintf(f, "P5\n%d %d\n255\n", w, h); fwrite(out.data(), 1, out.size(), f); fclose(f); printf("%zu tris %d x %d %.0f s\n", tris.size(), w, h, T() - t0); return 0;
}
