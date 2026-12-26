// settle.h -- small corrections measured from the first photograph: every piece of timber may shift, stretch and lean a little, but stays straight.
#pragma once
#include <cstdio>
#include <functional>
#include "trees.h"
namespace kit {
inline bool settles(const std::string& p) { for (const char* s : {"leaf", "bush", "box", "plum", "bark", "grass", "park", "road", "line", "mark", "pavement", "floor", "deck", "flash", "core", "dark"}) if (p.compare(0, strlen(s), s) == 0) return false; return true; }
inline bool sheet(const std::string& p) { for (const char* s : {"roof", "pent", "scale", "body", "glass", "wall"}) if (p.find(s) != std::string::npos) return true; return false; }   // boards and shingles move as one
// calls f(piece, first vertex, end) for every piece, always in the same order; returns how many there are
inline int pieces(Kit& k, std::function<void(int, Mesh&, size_t, size_t, const std::string&)> f) {
    int id = 0; for (auto& q : k.parts) { if (!settles(q.first)) continue; Mesh& m = q.second; size_t n = m.P.size() / 3, a = 0; const bool one = sheet(q.first) && isdigit(q.first[0]);
        while (a < n) { size_t b = a + 1; while (b < n && (one || m.U[3 * b + 2] == m.U[3 * a + 2])) b++; f(id++, m, a, b, q.first); a = b; } }
    return id;
}
inline void settle(Kit& k, const char* path) {          // the file: for each part its name, how many pieces it had, and 11 numbers for each
    FILE* f = fopen(path, "rb"); if (!f) { fprintf(stderr, "no %s: nothing settled\n", path); return; } std::map<std::string, std::vector<float>> T; int parts = 0; if (fread(&parts, 4, 1, f) != 1) parts = 0;
    for (int i = 0; i < parts; i++) { char nm[32]; int n; if (fread(nm, 1, 32, f) != 32 || fread(&n, 4, 1, f) != 1) break; auto& t = T[nm]; t.resize(size_t(n) * 11); if (fread(t.data(), 4, t.size(), f) != t.size()) { t.clear(); break; } } fclose(f);
    const View& v = view('A'); const double s = .7; std::map<std::string, int> at; long moved = 0;
    pieces(k, [&](int, Mesh& m, size_t a, size_t b, const std::string& nm) { int i = at[nm]++; auto it = T.find(nm); if (it == T.end() || size_t(i) * 11 >= it->second.size()) return; const float* g = &it->second[size_t(i) * 11]; if (g[2] <= 0) return; moved++;      // centre, size, reach in x and y, then dx(1, x, y), dy(1, x, y)
        for (size_t j = a; j < b; j++) { V3 p{m.P[3 * j], m.P[3 * j + 1], m.P[3 * j + 2]}, e = p - v.c; double z = dot(e, v.d); if (z < 2) continue; double X = (v.cx + v.f * dot(e, v.r) / z) * s, Y = (v.cy - v.f * dot(e, v.u) / z) * s, x = clamp((X - g[0]) / g[2], -g[3], g[3]), y = clamp((Y - g[1]) / g[2], -g[4], g[4]);
            X += g[5] + g[6] * x + g[7] * y; Y += g[8] + g[9] * x + g[10] * y; V3 q = v.d + v.r * ((X / s - v.cx) / v.f) - v.u * ((Y / s - v.cy) / v.f); if (std::fabs(q.y) < .05) continue;
            p = v.c + q * (e.y / q.y); m.P[3 * j] = (float)p.x; m.P[3 * j + 2] = (float)p.z; } });                                     // slid along the street front, never into the wall
    fprintf(stderr, "settle: %ld pieces moved\n", moved);
}
}
