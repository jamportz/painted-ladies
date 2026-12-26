// joinery.h -- the parts a Victorian builder would have ordered: sashes, pilasters, brackets, balusters, siding, shingles.
// Each is drawn on a wall: x along it, z up, y going into it, so what stands proud has negative y.
#pragma once
#include "kit.h"
namespace kit {

inline double soft(double x, double r) { return x < 0 ? 0 : x > r ? 1 : std::sqrt(1 - (1 - x / r) * (1 - x / r)); }   // a rounded edge

// Boards with a cove along the top, so that each joint throws a line of shadow. Openings are {x0, x1, z0, z1}.
struct Hole { double x0, x1, z0, z1; };
inline void siding(Kit& k, double x0, double x1, double z0, double z1, double e, const std::vector<Hole>& holes = {}, double y = 0, double off = 0, double deep = 1) {
    for (double z = z0 - off; z < z1; z += e) {
        double a = std::max(z, z0), b = std::min(z + e, z1); if (b - a < .012) continue; std::vector<std::pair<double, double>> run{{x0, x1}};
        for (const Hole& h : holes) if (h.z0 < b - .01 && h.z1 > a + .01) { std::vector<std::pair<double, double>> next; for (auto r : run) { if (h.x1 <= r.first || h.x0 >= r.second) { next.push_back(r); continue; } if (h.x0 > r.first) next.push_back({r.first, h.x0}); if (h.x1 < r.second) next.push_back({h.x1, r.second}); } run = next; }
        double c = std::min(.028, .4 * (b - a));
        for (auto r : run) k.sweep({{r.first, y, 0}, {r.second, y, 0}}, {0, 0, 1}, {{-.02, b}, {.003 * deep, b}, {.004 * deep, b - c * .35}, {.010 * deep, b - c * .75}, {.017 * deep, b - c}, {.0185 * deep, b - c * 1.3}, {.0185 * deep, a}, {-.02, a}}, false, true, 50);
    }
}
// Curtains hang in uneven folds.
inline void drape(Kit& k, double x0, double x1, double z0, double z1, double y, double fold = .075, double deep = .022, uint32_t s = 1) {
    int nu = std::max(8, int((x1 - x0) / fold * 9)), nv = 10; k.relief({x0, y, z0}, {1, 0, 0}, {0, 0, 1}, {0, -1, 0}, x1 - x0, z1 - z0, nu, nv, [&](double u, double v) { double f = u / fold * 2 * PI, t = v / (z1 - z0); return deep * (.55 + .45 * (1 - t)) * (std::sin(f + 1.3 * std::sin(f * .31 + s) + .35 * std::sin(v * 3 + u * 7)) + .35 * std::sin(f * 2.17 + s)); });
}
// Slats: blinds (flat, closely spaced) or shutters.
inline void slats(Kit& k, double x0, double x1, double z0, double z1, double y, double pitch, double tilt) { for (double z = z0 + pitch / 2; z < z1; z += pitch) { double c = pitch * .55 * std::cos(tilt), s = pitch * .55 * std::sin(tilt); k.fresh(); k.quad({x0, y - s, z - c}, {x1, y - s, z - c}, {x1, y + s, z + c}, {x0, y + s, z + c}, unit({0, -c, s})); } }

// Stained glass, painted on a fine grid. 1: amber with blue lozenges; 2: pale scrolls on dark; 3: a violet flower among leaves.
inline V3 stained(int kind, double x, double z, double W, double H) {     // x, z from the centre
    double ax = std::fabs(x); V3 c; double lead = 1; auto line = [&](double d, double w) { lead = std::min(lead, smooth(w * .6, w * 1.3, std::fabs(d))); };
    if (kind == 1) {                                     // grey-violet ground, brown scrolls, three lozenges in the middle
        double p = H * .66, u = std::fmod(ax + p * .5, p) - p * .5, r = std::hypot(u, z + H * .16), q = std::sin(ax * 70 + 3 * std::sin(z * 50)) * .5 + .5; c = V3{.46, .43, .49} * (.75 + .5 * q);
        if (r > p * .30 && r < p * .47 && z > -H * .40) c = V3{.31, .19, .10} * (.7 + .8 * q); line(r - p * .47, .004); line(r - p * .30, .0035); double e = std::hypot(u * 1.0, (z + H * .16) * 1.5); if (e < p * .15) c = V3{.36, .22, .12}; line(e - p * .15, .003); double s = std::fabs(z - H * .30 - H * .10 * std::sin(ax / p * 2 * PI)); if (s < H * .055) c = V3{.30, .18, .09} * (.8 + .5 * q); line(s - H * .055, .003);
        for (int k = -1; k < 2; k++) { double d = std::fabs(x - k * H * .36) / (H * .20) + std::fabs(z) / (H * .34); if (d < 1) c = d < .45 ? (k ? V3{.62, .38, .28} : V3{.20, .44, .66}) : V3{.66, .66, .70}; line((d - 1) * H * .16, .0035); line((d - .45) * H * .16, .003); }
        if (std::fabs(z) > H * .45) c = {.04, .07, .24}; line(std::fabs(z) - H * .45, .003);
    }
    else if (kind == 2) { c = V3{.045, .05, .055}; double s = 1e9; for (int i = 0; i <= 40; i++) { double t = i / 40., a = -2.4 + 5.6 * t, r = H * (.30 - .20 * t), cx = W * .27 + r * std::cos(a), cz = H * .10 + r * std::sin(a); for (int k = -1; k < 2; k += 2) s = std::min(s, std::hypot(ax - cx, z - k * cz)); double bx = W * .05 + W * .22 * t, bz = H * .32 * std::sin(PI * t); for (int k = -1; k < 2; k += 2) s = std::min(s, std::hypot(ax - bx, z - k * bz)); } if (s < .014) c = {.42, .52, .56}; double d = ax / (H * .20) + std::fabs(z) / (H * .34); if (d < 1) c = {.20, .46, .52}; if (ax > W * .40) { double f = std::fmod(std::fabs(std::atan2(z, ax - W * .37)) * 5, 1.); c = f < .22 ? V3{.03, .03, .035} : V3{.17, .19, .20}; } line(s - .016, .0025); }
    else {
        double pale = 0; auto cane = [&](double d, double w) { pale = std::max(pale, 1 - smooth(w * .55, w * 1.25, std::fabs(d))); }; auto cell = [&](double s) { double best = 9, next = 9; int i0 = (int)std::floor(x / s), j0 = (int)std::floor(z / s); for (int j = -1; j < 2; j++) for (int i = -1; i < 2; i++) { uint32_t h = hash((i0 + i) * 73856093u ^ (j0 + j) * 19349663u); double d = std::hypot((i0 + i + .15 + .7 * h01(h)) * s - x, (j0 + j + .15 + .7 * h01(h + 1)) * s - z); if (d < best) { next = best; best = d; } else next = std::min(next, d); } return (next - best) * .5; };
        c = ax > W * .15 && ax < W * .43 && std::fabs(z) < H * .36 ? V3{.085, .070, .048} : V3{.045, .042, .075}; c = c * (.8 + .4 * std::sin(x * 41 + 5 * std::sin(z * 29))); cane(cell(.068), .0030);
        double ring = std::hypot(x / (H * .44), (z + H * .02) / (H * .47)); if (ring < 1) { c = {.030, .034, .040}; pale = 0; } cane((ring - 1) * H * .44, .0042); cane((ring - .86) * H * .40, .003);
        for (int i = -4; i <= 4; i++) { double t = PI / 2 + i * .50, px = x * std::cos(t) + (z + H * .10) * std::sin(t) - H * .27, py = -x * std::sin(t) + (z + H * .10) * std::cos(t), e = std::hypot(px / (H * .155), py / (H * .066 * (1.15 - .5 * px / (H * .155)))); if (e < 1) { c = V3{.25, .15, .33} * (.75 + .5 * (px / (H * .155) * .5 + .5)); pale = 0; } cane((e - 1) * H * .066, .0032); }
        double bowl = std::hypot(x / (H * .10), (z + H * .10) / (H * .15)); if (bowl < 1) c = {.16, .22, .24}; cane((bowl - 1) * H * .10, .0032);
        static const double L[7][2] = {{.085, .40}, {.155, .41}, {.215, .36}, {.225, .12}, {.250, -.06}, {.300, -.16}, {.335, -.34}}, Q[8][2] = {{.03, -.42}, {.10, -.44}, {.17, -.28}, {.27, -.14}, {.38, -.12}, {.455, -.24}, {.445, -.40}, {.405, -.36}}, B[5][2] = {{.13, -.40}, {.155, -.10}, {.175, .20}, {.150, .33}, {.125, .28}};
        auto stroke = [&](const double (*p)[2], int n, double wd) { double s = 1e9; for (int i = 0; i + 1 < n; i++) { V2 a{p[i][0] * W, p[i][1] * H}, b{p[i + 1][0] * W, p[i + 1][1] * H}, d = b - a, q{ax - a.x, z - a.y}; double t = clamp((q.x * d.x + q.y * d.y) / (d.x * d.x + d.y * d.y), 0, 1), w = wd * (1 - .45 * std::fabs((i + t) / (n - 1) * 2 - 1)); s = std::min(s, std::hypot(q.x - d.x * t, q.y - d.y * t) - w); } return s; };
        double l = stroke(L, 7, H * .052), q = stroke(Q, 8, H * .040), b = stroke(B, 5, H * .028); if (q < 0) { c = V3{.26, .20, .17} * (.7 + .6 * std::fabs(std::sin(ax * 60))); pale = 0; } cane(q, .0032); if (b < 0) { c = {.22, .24, .16}; pale = 0; } cane(b, .003); if (l < 0) { c = V3{.42, .40, .60} * (.85 + .3 * std::sin(z * 40)); pale = 0; } cane(l, .0032);
        return c * (1 - pale) + V3{.30, .30, .30} * pale;
    }
    return c * (.12 + .88 * lead) + V3{.012, .012, .013} * (1 - lead);
}
inline void leaded(Kit& k, double x0, double x1, double z0, double z1, double y, int kind) {
    int nu = int((x1 - x0) / .0026), nv = int((z1 - z0) / .0026); k.mat("*leadglass"); k.fresh(); std::vector<uint32_t> id((nu + 1) * (nv + 1)); double W = x1 - x0, H = z1 - z0; for (int j = 0; j <= nv; j++) for (int i = 0; i <= nu; i++) { double u = W * i / nu, v = H * j / nv; uint32_t q = id[j * (nu + 1) + i] = k.v({x0 + u, y, z0 + v}, unit({.03 * std::sin(u * 71 + v * 13), -1, .03 * std::sin(v * 83 + u * 9)}), u, v); k.tint(q, stained(kind, u - W / 2, v - H / 2, W, H)); }
    for (int j = 0; j < nv; j++) for (int i = 0; i < nu; i++) { uint32_t a = id[j * (nu + 1) + i], b = id[j * (nu + 1) + i + 1], c = id[(j + 1) * (nu + 1) + i + 1], d = id[(j + 1) * (nu + 1) + i]; k.m->tri(a, b, c); k.m->tri(a, c, d); }
}
struct Sash { const char* frame = "sash"; const char* inside = "curtain"; double meet = .52, transom = 0; int look = 0; double stile = .05; int lead = 1; double proud = .045; double cut = .22; double front = 0; };
// A sash window filling the opening. look: 0 folds, 1 roller shade, 2 blinds, 3 shutters, 4 bare, 5 shade above folds.
inline void window(Kit& k, double x0, double x1, double z0, double z1, const Sash& s, uint32_t seed = 1) {
    double r = s.stile, top = z1 - s.transom, mz = z0 + (top - z0) * s.meet; auto was = k.in({0, -s.proud, 0}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1});
    k.mat(s.frame); k.box(x0, x0 + .022, s.front, .15, z0, z1, 0); k.box(x1 - .022, x1, s.front, .15, z0, z1, 0); k.box(x0, x1, s.front, .15, z1 - .022, z1, 0); k.box(x0, x1, -.01, .15, z0, z0 + .03, .003);
    auto pane = [&](double a, double b, double c, double d, double y, double bottom, const char* glass) {
        k.mat(s.frame); k.box(a, a + r, y, y + .035, c, d, .004); k.box(b - r, b, y, y + .035, c, d, .004); k.box(a + r, b - r, y, y + .035, d - r, d, .004); k.box(a + r, b - r, y, y + .035, c, c + bottom, .004);
        if (!glass) { leaded(k, a + r - .005, b - r + .005, c + bottom - .005, d - r + .005, y + .015, s.lead); return; } k.mat(glass); k.fresh(); double t = .002 * (k.rnd - .5); k.quad({a + r, y + .018 + t, c + bottom}, {b - r, y + .018 - t, c + bottom}, {b - r, y + .018 - t, d - r}, {a + r, y + .018 + t, d - r}, {0, -1, 0});
    };
    if (s.transom > 0) { pane(x0 + .02, x1 - .02, top, z1 - .02, .03, r, nullptr); }
    if (s.lead == -2) { pane(x0 + .02, x1 - .02, mz - .02, top - .02, .035, .035, "*dark"); } else if (s.lead >= 0) pane(x0 + .02, x1 - .02, mz - .02, top - (s.transom > 0 ? 0 : .02), .035, .035, "*glass"); else { k.mat(s.frame); k.box(x0, x1, .035, .07, mz - .02, mz + .03, .004); } pane(x0 + .02, x1 - .02, z0 + .03, mz + .02, .075, .085, s.lead == -2 ? "*dark" : "*glass");
    double a = x0 + .012, b = x1 - .012, y = s.look == 2 ? .118 : .106; k.mat(s.inside);
    if (s.look == 0) drape(k, a, b, z0, z1, y + .008, .085, .0065, seed);
    if (s.look == 5) { double cut = z1 - s.transom - s.cut * (z1 - z0); drape(k, a, b, z0, cut + .05, y + .012, .075, .0065, seed); k.mat("shade"); k.quad({a, y, cut}, {b, y, cut}, {b, y, z1}, {a, y, z1}, {0, -1, 0}); k.box(a, b, y - .004, y + .006, cut - .012, cut + .012, .003); }
    if (s.look == 1) k.quad({a, y, z0}, {b, y, z0}, {b, y, z1}, {a, y, z1}, {0, -1, 0});
    if (s.look == 2) slats(k, a, b, z0, z1, y, .035, .5);
    if (s.look == 3) { int n = std::max(2, (int)std::lround((b - a) / .21)); double w = (b - a) / n; for (int i = 0; i < n; i++) for (int j = 0; j < 2; j++) { double u = a + i * w, c = j ? mz : z0, d = j ? top : mz; k.mat(s.inside); k.box(u, u + .035, y, y + .025, c, d, .003); k.box(u + w - .035, u + w, y, y + .025, c, d, .003); k.box(u, u + w, y, y + .025, c, c + .06, .003); k.box(u, u + w, y, y + .025, d - .06, d, .003); slats(k, u + .03, u + w - .03, c + .06, d - .06, y + .015, .032, .7); } }
    k.mat("*dark"); double yb = s.look == 4 ? 1.2 : .45; k.face({x0, yb, z0}, {x1, yb, z0}, {x1, yb, z1}, {x0, yb, z1}); k.face({x0, .15, z0}, {x0, yb, z0}, {x0, yb, z1}, {x0, .15, z1}); k.face({x1, .15, z0}, {x1, yb, z0}, {x1, yb, z1}, {x1, .15, z1}); k.face({x0, .15, z1}, {x1, .15, z1}, {x1, yb, z1}, {x0, yb, z1}); k.face({x0, .15, z0}, {x1, .15, z0}, {x1, yb, z0}, {x0, yb, z0}); k.to(was);
}
// A fluted shaft: x0..x1 wide, standing `deep` off the wall.
inline void fluted(Kit& k, double x0, double x1, double z0, double z1, double deep, int flutes, double yback = 0) {
    double w = x1 - x0, rim = std::min(.022, w * .14), f = (w - 2 * rim) / std::max(1, flutes), r = f * .36; Loop p{{x0, yback}, {x0, -deep}};
    for (int i = 0; i < flutes; i++) { double c = x0 + rim + (i + .5) * f; for (int j = 0; j <= 4; j++) { double a = PI * j / 4; p.push_back({c - r * std::cos(a), -deep + r * .8 * std::sin(a)}); } }
    p.push_back({x1, -deep}); p.push_back({x1, yback}); Loop q; for (V2 v : p) q.push_back({v.x, -v.y});
    k.sweep({{0, 0, z0}, {0, 0, z1}}, {0, -1, 0}, q, false, false, 30);
}
// Scroll of an Ionic capital, seen face on.
inline void volute(Kit& k, double x, double y, double z, double r, double t) { k.lathe({x, y, z}, {0, -1, 0}, {{r, 0}, {r, t * .8}, {r * .86, t}, {r * .74, t * .82}, {r * .6, t * .8}, {r * .5, t * .98}, {r * .38, t * .8}, {r * .26, t * .85}, {r * .2, t * 1.1}, {0, t * 1.15}}, 14, 60); }
// A pilaster with base, fluted shaft and capital. cap: 0 Ionic, 1 plain with drilled holes, 2 none. line: colour of the rings.
inline void pilaster(Kit& k, double xc, double w, double z0, double z1, double deep, int cap, const char* shaft = "trim", const char* line = "trim", int flutes = 5, double base = .16) {
    double h = w / 2; k.mat(shaft); k.box(xc - h - .018, xc + h + .018, -deep - .02, .02, z0, z0 + base * .72); k.box(xc - h - .008, xc + h + .008, -deep - .01, .02, z0 + base * .72, z0 + base, .008);
    double ch = cap == 2 ? 0 : .17; fluted(k, xc - h, xc + h, z0 + base, z1 - ch, deep, flutes);
    if (cap == 0) {
        k.mat(line); k.box(xc - h - .008, xc + h + .008, -deep - .012, .02, z1 - ch - .012, z1 - ch + .008, .003); k.mat("trim"); k.box(xc - h, xc + h, -deep, .02, z1 - ch, z1 - ch + .05, 0); k.box(xc - h - .012, xc + h + .012, -deep - .035, .02, z1 - .098, z1 - .055, .01);
        volute(k, xc - h - .002, -deep, z1 - .088, .046, .045); volute(k, xc + h + .002, -deep, z1 - .088, .046, .045); k.mat(line); k.box(xc - h - .03, xc + h + .03, -deep - .05, .02, z1 - .045, z1 - .03, .004); k.mat("trim"); k.box(xc - h - .036, xc + h + .036, -deep - .058, .02, z1 - .03, z1, .008);
    }
    if (cap == 1) { k.mat("trim"); k.box(xc - h - .006, xc + h + .006, -deep - .012, .02, z1 - ch, z1 - ch + .02); k.box(xc - h, xc + h, -deep, .02, z1 - ch, z1 - .05, .004); k.box(xc - h - .02, xc + h + .02, -deep - .028, .02, z1 - .05, z1 - .025, .006); k.box(xc - h - .03, xc + h + .03, -deep - .04, .02, z1 - .025, z1, .006); k.mat("*dark"); for (int i = -1; i < 2; i++) k.lathe({xc + i * w * .27, -deep - .001, z1 - .09}, {0, -1, 0}, {{.013, 0}, {0, .001}}, 8); }
}
// A frame moulding round a panel, and the panel itself.
inline void panel(Kit& k, double x0, double x1, double z0, double z1, double w, const char* frame, const char* field, double y = 0, double sunk = .012, double proud = .014) {
    k.mat(field); k.face({x0, y - .002, z0}, {x1, y - .002, z0}, {x1, y - .002, z1}, {x0, y - .002, z1}); k.mat(frame);
    k.sweep({{x0, y, z0}, {x0, y, z1}, {x1, y, z1}, {x1, y, z0}}, {0, -1, 0}, {{0, 0}, {0, proud}, {w * .3, proud * 1.15}, {w * .55, proud * .7}, {w * .8, proud * .75}, {w, sunk * .25}, {w, 0}}, true);
}
// A fretwork bracket with a sunburst: the plate's corner is at (0, 0), its long side runs along +x, W wide and H deep, on a wall at x = 0.
inline void fan(Kit& k, double xc, double ztop, double dir, double W, double H, double tail, const char* rays, const char* board = "trim", double y = 0, double t = .05) {
    auto was = k.in({xc, y, ztop}, {dir, 0, 0}, {0, 1, 0}, {0, 0, 1}); double q = H * .72;
    Loop low = curve({{0, -H - tail}, {.035, -H - tail * .75}, {.05, -H - tail * .1}, {.09, -H - .005}, {W * .26, -H * .93}, {W * .42, -H * .70}, {W * .55, -H * .40}, {W * .66, -H * .22}, {W * .80, -H * .17}, {W * .90, -H * .30}, {W * .955, -H * .50}, {W, -H * .55}}, 5);
    Loop out = join(low, {{W, 0}, {0, 0}}); k.mat(board); k.plate({0, 0, 0}, {1, 0, 0}, {0, 0, 1}, {0, -1, 0}, {out}, t);
    // the sunburst: ridges fanning from the corner next to the wall
    double R = q * 1.18, ox = .03, oz = -.035; int n = 7; k.mat("*line"); { Loop f{{ox, oz}}; f = join(f, arc({ox, oz}, R, 0, -PI / 2, 18)); k.plate({0, -t, 0}, {1, 0, 0}, {0, 0, 1}, {0, -1, 0}, {f}, .002, 35, false); }
    k.mat(rays); for (int i = 0; i < n; i++) { double a0 = -PI / 2 * (i + .08) / n, a1 = -PI / 2 * (i + .92) / n, am = (a0 + a1) / 2; auto P = [&](double a, double r, double h) { return V3{ox + r * std::cos(a), -t - h, oz + r * std::sin(a)}; }; k.fresh(); V3 o = P(am, .05, .004), a = P(a0, R * .97, .003), b = P(am, R * .99, .02), c = P(a1, R * .97, .003); k.quad(o, a, b, b, unit(cross(b - o, a - o) * (cross(b - o, a - o).y > 0 ? -1 : 1))); k.quad(o, b, c, c, unit(cross(c - o, b - o) * (cross(c - o, b - o).y > 0 ? -1 : 1))); k.quad(a, b, {b.x, -t, b.z}, {a.x, -t, a.z}, {std::cos(am), 0, std::sin(am)}); k.quad(b, c, {c.x, -t, c.z}, {b.x, -t, b.z}, {std::cos(am), 0, std::sin(am)}); }
    k.to(was);
}
inline const Loop& dropShape() { static Loop p{{0, 0}, {.03, .006}, {.045, .03}, {.045, .05}, {.03, .068}, {.026, .085}, {.05, .1}, {.055, .115}, {.05, .13}, {.036, .15}, {.05, .17}, {.058, .18}, {.058, .2}}; return p; }
// The turned drop below a hanging post; ztop is the underside of the post.
inline void drop(Kit& k, double x, double y, double ztop, double s = 1) { Loop p = dropShape(); for (V2& q : p) q = {q.x * s, (q.y - .2) * s}; k.lathe({x, y, ztop}, {0, 0, 1}, p, 14); }
// Woven slats: three courses of little blocks, stepped like a basket, over thin uprights.
inline void weave(Kit& k, double x0, double x1, double z0, double z1, double y, double pitch, const char* mat = "trim") {
    int n = (int)std::lround((x1 - x0) / pitch); pitch = (x1 - x0) / n; k.mat(mat); double h = z1 - z0;
    for (int i = 0; i < n; i++) { double x = x0 + (i + .5) * pitch; for (int s = -1; s < 2; s += 2) k.box(x + s * pitch * .25 - .010, x + s * pitch * .25 + .010, y - .012, y + .012, z0, z1, .003);
        for (int j = 0; j < 3; j++) if ((i + j) % 2 == 0) { double c = z0 + h * (.16 + .235 * j), a = std::max(x0, x - pitch * .62), b = std::min(x1, x + pitch * .62); k.sweep({{a, y, 0}, {b, y, 0}}, {0, 0, 1}, {{-.004, c + h * .12}, {.022, c + h * .12}, {.031, c + h * .085}, {.034, c}, {.031, c - h * .085}, {.022, c - h * .10}, {-.004, c - h * .10}}, false, true, 50); } }
}
// Asphalt shingles on a slope: o the lower corner, u along the eave, up the slope. Laminated ones have a second layer of teeth of uneven width; three-tab ones are even, with slots between.
inline void shingles(Kit& k, V3 o, V3 u, V3 up, double W, double H, double row = .143, double tab = .31, double thick = .011, uint32_t seed = 7, const std::function<bool(double, double)>& keep = nullptr, bool threetab = false, const std::function<V2(double)>& span = nullptr) {     // span: how far a course may run at each height, where a hip cuts it
    u = unit(u); up = unit(up); V3 n = unit(cross(u, up)); if (n.z < 0) n = n * -1; int rows = (int)std::ceil(H / row); thick *= .62;
    auto piece = [&](double a, double b, double v0, double v1, double t, double r) {
        if (v1 - v0 < .02) return;
        a = std::max(a, 0.); b = std::min(b, W); if (span) { const V2 c = span(v0 + row * .4); a = std::max(a, c.x); b = std::min(b, c.y); } if (b - a < .015 || (keep && !keep((a + b) / 2, (v0 + v1) / 2))) return; k.rnd = r * k.calm; V3 p = o + u * a + up * v0, q = o + u * b + up * v0, e = o + u * b + up * v1, c = o + u * a + up * v1, h0 = n * (t + .004), h1 = n * (t > thick ? .004 : .001);
        k.quad(p + h0, q + h0, e + h1, c + h1, n); k.quad(p + h0, q + h0, q, p, unit(up * -1 + n * .1)); k.quad(p + h0, c + h1, c, p, n); k.quad(q + h0, e + h1, e, q, n); };      // the cut sides are thinner than a shadow, so they're lit like the face
    for (int j = 0; j < rows; j++) {
        double v0 = j * row, v1 = std::min(H, (j + 1) * row + .03), sag = .004 * std::sin(j * 1.7);
        if (threetab) { double x = -tab * ((j & 1) ? .5 : 0) - .02 * h01(seed + j * 7u); for (int i = 0; x < W; i++, x += tab) { uint32_t s = hash(seed + j * 7919u + i * 104729u); piece(x, x + tab - .011, v0 - .005 * h01(s + 1) + sag, v1, thick * (1 + .5 * h01(s + 3)), h01(s + 4)); } continue; }
        double x = -.9 * h01(seed + j * 131u); for (int i = 0; x < W; i++, x += .99) { uint32_t s = hash(seed + j * 7919u + i * 104729u); piece(x, x + .986, v0 + sag, v1, thick, .08 + .38 * h01(s + 4)); }     // the backing course
        x = -.4 * h01(seed + j * 137u); for (int i = 0; x < W; i++) { uint32_t s = hash(seed + j * 6089u + i * 98207u); double w = .13 + .24 * h01(s) * h01(s + 2), g = .06 + .17 * h01(s + 1); piece(x, x + w, v0 - .006 + .005 * h01(s + 5) + sag, std::min(H, v0 + row * .97), thick * 2.3, .38 + .62 * std::pow(h01(s + 4), 1.4)); x += w + g; }     // the teeth over it
    }
}
// Round-ended wooden shingles.
inline void scales(Kit& k, V3 o, V3 u, V3 up, double W, double H, double row, double wide, uint32_t seed = 3, const std::function<bool(double, double)>& keep = nullptr) {
    u = unit(u); up = unit(up); V3 n = unit(cross(u, up)); if (n.y > 0 || (std::fabs(n.y) < 1e-6 && n.z < 0)) n = n * -1; int rows = (int)std::ceil(H / row), cols = (int)std::ceil(W / wide) + 1;
    for (int j = 0; j < rows; j++) for (int i = -1; i < cols; i++) {
        uint32_t s = hash(seed + j * 7919u + i * 104729u); double x = (i + (j & 1) * .5) * wide, z = j * row + .006 * (h01(s) - .5), r = wide * .485, t = .010 + .004 * h01(s + 1); if (x + r < 0 || x - r > W || (keep && !keep(x, z + row * .5))) continue; k.rnd = h01(s + 2);
        Loop p; for (int q = 0; q <= 10; q++) { double a = PI + PI * q / 10; p.push_back({std::cos(a) * r, std::sin(a) * r * .8 + r * .8}); } double top = std::min(H - z, row * 1.9 + .01); if (top < r * .9) continue;
        auto at = [&](double a, double b, bool lift) { return o + u * clamp(x + a, 0, W) + up * (z + b) + n * (lift ? mix(t + .005, .001, clamp(b / top, 0, 1)) : 0); };
        std::vector<uint32_t> id; V3 nn = unit(n + up * (-(t + .004) / top * -1 * -1)); uint32_t c = k.v(at(0, top * .5, true), nn, 0, 0); p.push_back({r, top}); p.push_back({-r, top}); for (V2 q : p) id.push_back(k.v(at(q.x, q.y, true), nn, q.x, q.y)); for (size_t q = 0; q < id.size(); q++) k.m->tri(c, id[q], id[(q + 1) % id.size()]);
        for (size_t q = 0; q + 3 < p.size(); q++) { V2 a = p[q], b = p[q + 1]; V3 e = unit(u * (a.x + b.x) + up * ((a.y + b.y) / 2 - r * .8)); k.quad(at(a.x, a.y, true), at(b.x, b.y, true), at(b.x, b.y, false), at(a.x, a.y, false), e); }
    }
}
}  // namespace kit
