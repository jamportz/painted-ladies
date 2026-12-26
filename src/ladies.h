// ladies.h -- 712 to 720 Steiner Street: five houses built to one design, each trimmed its own way.
// Local axes: x = 0 under the ridge, y = 0 the face of the bay window, z = 0 the top of the bay's window.
#pragma once
#include "joinery.h"
namespace kit {

struct Lady {
    const char* id; double x, y, z, mirror;
    double edge, crown, dent, board, inner;             // rake: distances in from the line z = 4.75 - M|x|
    double tymp, pent, top, soffit, mod, frieze, low;   // front cornice, heights: tympanum foot, crown top, crown bottom, blocks, frieze foot, moulding foot
    int carving;                                        // 0 plain, 1 garlands, 2 rosettes and swags, 3 acanthus
    double bl, br;                                      // centres of the bay's pilasters
    double wc;                                          // centre of the recessed window
    double cheek[3], cheekz[2]; int cheeks;             // corner posts: left x, right x, width; foot and head; 1 left only, 2 both
    int finial;                                         // which turning stands on the ridge
    int rail;                                           // balcony: 0 arcade, 1 turned, 2 beam, 3 squares, 4 rings
    int gable;                                          // which window and panels fill the gable
    double transom; int look;                           // bay window
    double skirt[5];                                    // sill, moulding, panel top, panel foot, base foot
};
constexpr double M = 1.0167;                            // the roofs' pitch
static const double RK = std::sqrt(1 + M * M);

inline const std::vector<Lady>& ladies() {
    static const std::vector<Lady> L = {
        //id   x       y     z     mir   edge crown dent board inner  tymp  pent  top   soff  mod   frz   low  carve bl    br    wc
        {"1.", -21.98, -.075, -2.22, -1, .18, .34, .36, .64, .73,   1.05, .92, .92, .74, .65, .30, .19, 0, .53, 2.28, -1.97, {-3.30, 3.42, .17}, {.90, 1.55}, 2, 1, 4, 1, 0, 3, {-2.18, -2.46, -2.52, -2.79, -3.10}},
        {"2.", -15.24, -.085, -1.45,  1, .16, .33, .35, .585, .725, .98, .87, .87, .70, .62, .29, .16, 2, .355, 2.14, -2.06, {-3.39, 3.24, .18}, {.90, 1.58}, 2, 2, 3, 2, 0, 0, {-2.26, -2.46, -2.56, -2.83, -3.14}},
        {"3.",  -7.73, -.025,  -.65,  1, .04, .22, .24, .435, .585, 1.08, .94, .94, .77, .67, .26, .15, 0, .435, 2.22, -1.98, {-3.31, 3.30, .17}, {.92, 1.57}, 2, 3, 2, 3, .33, 0, {-2.26, -2.50, -2.57, -2.83, -3.18}},
        {"4.",      0,    0,     0,  1, .13, .355, .372, .63, .745, .96, .84, .83, .64, .545, .23, .13, 1, .345, 2.14, -2.08, {-3.32, 3.28, .17}, {.62, 1.42}, 2, 4, 1, 4, 0, 1, {-2.28, -2.50, -2.57, -2.84, -3.18}},
        {"5.",   7.66, .013,   .66,  1, .12, .34, 0, .62, .70,     .93, .81, .80, .57, .47, .27, .20, 3, .35, 2.14, -2.03, {-3.27, 0, .18}, {.58, 1.45}, 1, 5, 0, 5, .32, 5, {-2.28, -2.50, -2.57, -2.82, -3.18}},
    };
    return L;
}

// A line of beads along a frame.
inline void beads(Kit& k, V3 a, V3 b, double r, double pitch) { int n = std::max(1, (int)std::lround(len(b - a) / pitch)); for (int i = 0; i < n; i++) { V3 p = a + (b - a) * ((i + .5) / n); k.lathe(p, {0, -1, 0}, {{r, 0}, {r * .92, r * .4}, {r * .55, r * .82}, {0, r}}, 8, 90); } }

inline void finial(Kit& k, int which, double x, double y, double z, double s = 1) {
    static const std::map<int, Loop> F = {
        {1, {{.05, 0}, {.07, .012}, {.07, .035}, {.035, .06}, {.05, .09}, {.075, .15}, {.075, .20}, {.045, .28}, {.028, .36}, {.028, .47}, {.045, .49}, {.045, .505}, {.03, .515}, {.05, .54}, {.063, .58}, {.05, .625}, {.02, .648}, {0, .65}}},
        {2, {{.05, 0}, {.07, .012}, {.07, .03}, {.04, .05}, {.06, .075}, {.068, .11}, {.055, .145}, {.03, .165}, {.032, .22}, {.045, .32}, {.062, .43}, {.068, .52}, {.06, .585}, {.035, .615}, {0, .625}}},
        {3, {{.05, 0}, {.07, .012}, {.07, .03}, {.04, .05}, {.062, .075}, {.068, .105}, {.055, .14}, {.03, .165}, {.03, .22}, {.045, .33}, {.06, .44}, {.064, .53}, {.055, .59}, {.03, .615}, {0, .62}}},
        {4, {{.05, 0}, {.062, .010}, {.062, .030}, {.028, .045}, {.030, .06}, {.052, .075}, {.054, .095}, {.034, .115}, {.040, .15}, {.050, .20}, {.046, .26}, {.031, .33}, {.026, .39}, {.030, .425}, {.046, .435}, {.046, .45}, {.032, .46}, {.040, .485}, {.046, .515}, {.038, .55}, {.016, .57}, {0, .572}}},
        {5, {{.055, 0}, {.076, .012}, {.076, .045}, {.05, .065}, {.046, .095}, {.07, .12}, {.077, .145}, {.05, .175}, {.042, .21}, {.046, .29}, {.062, .41}, {.08, .55}, {.086, .65}, {.076, .73}, {.048, .785}, {0, .80}}},
        {6, {{.045, 0}, {.06, .01}, {.06, .03}, {.035, .05}, {.03, .09}, {.045, .11}, {.05, .13}, {.035, .16}, {.05, .21}, {.058, .27}, {.05, .35}, {.03, .42}, {.012, .465}, {0, .475}}},   // acorn, for a corner
        {7, {{.05, 0}, {.06, .012}, {.045, .03}, {.03, .05}, {.055, .07}, {.082, .115}, {.09, .165}, {.075, .215}, {.045, .245}, {0, .255}}},                                              // ball, for a newel
        {8, {{.055, 0}, {.07, .015}, {.05, .035}, {.04, .05}, {.07, .075}, {.095, .13}, {.092, .19}, {.07, .25}, {.035, .29}, {0, .305}}}};                                               // acorn, for a newel
    Loop p = F.at(which); for (V2& q : p) q = {q.x * s, q.y * s}; k.lathe({x, y, z}, {0, 0, 1}, p, 20, 60);
}

inline void gableWindow(Kit& k, const Lady& L) {        // drawn on the tympanum, y = 0 its face
    const double c = .05; auto rays = [&](double x0, double x1, double z0, double z1, const char* frame, const char* field, bool bead) {   // the two corner panels
        for (int s = -1; s < 2; s += 2) {
            Loop t{{x0, z0}, {x1, z0}, {x0, z1}}; std::vector<V3> p; for (V2 q : t) p.push_back({c + s * q.x, 0, q.y}); k.mat(field); k.fresh(); uint32_t a = k.v(p[0] + V3{0, -.003, 0}, {0, -1, 0}, 0, 0), b = k.v(p[1] + V3{0, -.003, 0}, {0, -1, 0}, 1, 0), d = k.v(p[2] + V3{0, -.003, 0}, {0, -1, 0}, 0, 1); k.m->tri(a, b, d);
            k.mat(frame); if (s < 0) std::swap(p[1], p[2]); std::swap(p[1], p[2]); k.sweep(p, {0, -1, 0}, bead ? Loop{{0, 0}, {0, .012}, {.012, .016}, {.02, .010}, {.05, .010}, {.055, 0}} : Loop{{0, 0}, {0, .016}, {.02, .02}, {.05, .012}, {.055, 0}}, true);
            if (bead) for (int i = 0; i < 3; i++) { V3 g = (p[0] + p[1] + p[2]) * (1. / 3), a1 = p[i] + (g - p[i]) * .075, b1 = p[(i + 1) % 3] + (g - p[(i + 1) % 3]) * .075; beads(k, a1 + V3{0, -.008, 0}, b1 + V3{0, -.008, 0}, .021, .05); }
        }
    };
    auto unit1 = [&](double w0, double w1, double z0, double z1, double headz, double sill, double foot, const char* pil, const Sash& s, double pw) {   // one sash between little pilasters
        k.mat("trim"); k.box(w0 - .06, w0, -.03, .06, z0 - .05, z1 + .06); k.box(w1, w1 + .06, -.03, .06, z0 - .05, z1 + .06); k.box(w0 - .06, w1 + .06, -.03, .06, z1, z1 + .07); k.box(w0 - .07, w1 + .07, -.06, .06, z0 - .07, z0);
        pilaster(k, w0 - .06 - pw * .62, pw, sill, headz, .07, 0, pil, "trim", 4, .10); pilaster(k, w1 + .06 + pw * .62, pw, sill, headz, .07, 0, pil, "trim", 4, .10); double a = w0 - .06 - pw * 1.35, b = w1 + .06 + pw * 1.35; window(k, w0, w1, z0, z1, s, 5);
        k.mat("trim"); k.box(a, b, -.05, .02, headz, headz + .05); k.sweep({{a, 0, headz + .05}, {b, 0, headz + .05}}, {0, 0, 1}, {{0, .16}, {.14, .15}, {.14, .12}, {.12, .10}, {.10, .05}, {.07, .03}, {.07, 0}, {0, 0}});
        k.box(a - .02, b + .02, -.13, .02, sill - .05, sill); k.mat(foot < 0 ? "body" : "trim"); k.box(a, b, -.07, .02, std::fabs(foot), sill - .05);
        return std::pair<double, double>{a, b};
    };
    if (L.gable == 5) {
        k.mat("trim"); double a = -.90, b = .88; k.sweep({{a, 0, 2.55}, {b, 0, 2.55}}, {0, 0, 1}, {{0, .23}, {.17, .22}, {.17, .19}, {.15, .17}, {.13, .12}, {.09, .09}, {.09, .055}, {.06, .05}, {.06, 0}, {0, 0}});
        for (double x : {-.71, .0, .69}) k.box(x + .02 - (x ? .09 : .125), x + .02 + (x ? .09 : .125), -.045, .06, 1.22, 2.55, .008); Sash s; s.meet = .56; s.look = 4; window(k, -.60, -.10, 1.25, 2.53, s, 3); window(k, .145, .62, 1.25, 2.53, s, 4); k.mat("trim");
        k.sweep({{-3.1, 0, 1.12}, {3.1, 0, 1.12}}, {0, 0, 1}, {{0, .085}, {.06, .08}, {.06, .055}, {.035, .04}, {.035, .015}, {.02, 0}, {0, 0}}); k.box(-.86, .84, -.075, 0, 1.13, 1.21); panel(k, -.75, .74, .94, 1.065, .035, "line", "panel");
        k.mat("body"); for (int i = -4; i <= 4; i++) { double x = .02 + i * .165 + .08; k.box(x - .02, x + .02, -.03, 0, 2.77, 3.72 - std::fabs(x) * M, .004); } for (int i = 0; i < 5; i++) { double z = 2.86 + i * .165, h = (3.70 - z) / M; k.box(-h, h, -.028, 0, z - .02, z + .02, .004); }
        rays(1.10, 1.87, 1.47, 2.27, "line", "panel", false);
        k.mat("trim"); for (int s = -1; s < 2; s += 2) {     // filigree in the corner panels: five curls, each throwing off leaves
            static const double S[7][5] = {{1.285, 1.665, .100, .4, 1}, {1.255, 1.880, .076, 2.4, -1}, {1.480, 1.625, .082, 2.6, -1}, {1.222, 2.050, .050, .9, 1}, {1.640, 1.585, .050, .3, 1}, {1.400, 1.790, .056, 4.0, 1}, {1.560, 1.720, .034, 1.2, -1}}; auto P = [&](double x, double z, double h) { return V3{c + s * x, -h, z}; };
            for (const double* q : {S[0], S[1], S[2], S[3], S[4], S[5], S[6]}) { std::vector<V3> p; std::vector<double> r; const int n = 34; for (int j = 0; j <= n; j++) { const double t = double(j) / n, a = q[3] + q[4] * 8.6 * t, R = q[2] * (1 - .86 * t); p.push_back(P(q[0] + R * std::cos(a), q[1] + R * std::sin(a), .014)); r.push_back(q[2] * (.17 - .05 * t)); } k.tube(p, r, 7); k.lathe(P(q[0], q[1], .008), {0, -1, 0}, {{q[2] * .24, 0}, {q[2] * .2, .014}, {0, .02}}, 10, 80);
                for (int j = 0; j < 7; j++) { const double a = q[3] + q[4] * (.55 + .80 * j), R = q[2] * (1 - .10 * j), g = a + q[4] * .75, l = q[2] * (.52 - .03 * j); const double x0 = q[0] + R * std::cos(a), z0 = q[1] + R * std::sin(a); std::vector<V3> f; std::vector<double> w; for (int m = 0; m <= 6; m++) { const double t = m / 6., b = g + q[4] * .9 * t; f.push_back(P(x0 + l * t * std::cos(b), z0 + l * t * std::sin(b), .012 + .006 * std::sin(PI * t))); w.push_back(q[2] * .02 + q[2] * .13 * std::sin(PI * (.15 + .8 * t))); } bool in = true; for (const V3& v : f) { const double X = std::fabs(v.x - c); if (X < 1.165 || v.z < 1.525 || X + v.z * .96 > 3.27) in = false; } if (in) k.tube(f, w, 6); } }
        }
        return;
    }
    Sash s; const char* pil = "trim";
    if (L.gable == 4) { s = {"trim", "attic", .56, 0, 1}; pil = "panel"; s.proud = -.015; auto e = unit1(-.545, .515, 1.52, 2.44, 2.54, 1.42, .95, pil, s, .15); double w = (e.second - e.first - .3) / 2; panel(k, e.first + .1, e.first + .1 + w, 1.06, 1.33, .035, "accent", "panel", -.07); panel(k, e.second - .1 - w, e.second - .1, 1.06, 1.33, .035, "accent", "panel", -.07);
        k.mat("trim"); for (int i = 0; i < 9; i++) { double x = -.43 + i * .1235; k.box(x - .009, x + .009, .02, .05, i > 0 && i < 8 ? 2.36 : 2.10, 2.47, .002); } k.box(-.45, .51, .02, .05, 2.355, 2.372, .002); for (int i = 0; i < 2; i++) { double x = i ? .42 : -.36; k.box(x - .009, x + .009, .02, .05, 2.10, 2.47, .002); } for (double z : {2.18, 2.27}) { k.box(-.45, -.36, .02, .05, z - .008, z + .008, .002); k.box(.42, .51, .02, .05, z - .008, z + .008, .002); }
        rays(.96, 2.03, 1.27, 2.38, "accent", "panel", true); }
    if (L.gable == 3) { s = {"trim", "blind", .52, 0, 2}; auto e = unit1(-.45, .61, 1.68, 2.58, 2.73, 1.51, .98, pil, s, .16); double w = (e.second - e.first - .42) / 2; panel(k, e.first + .16, e.first + .16 + w, 1.23, 1.42, .035, "trim", "accent", -.07); panel(k, e.second - .16 - w, e.second - .16, 1.23, 1.42, .035, "trim", "accent", -.07); rays(1.02, 2.11, 1.35, 2.44, "trim", "accent", true); }
    if (L.gable == 2) { s = {"sash", "blind", .52, 0, 2}; auto e = unit1(-.55, .52, 1.66, 2.60, 2.70, 1.53, -.95, pil, s, .16); panel(k, e.first + .2, e.second - .2, 1.17, 1.40, .035, "trim", "body", -.07); rays(.95, 2.02, 1.29, 2.41, "trim", "body", true);
        k.mat("body"); for (int i = -4; i <= 4; i++) { double x = .05 + i * .165; k.box(x - .022, x + .022, -.03, 0, 2.92, 3.75 - std::fabs(x) * M, .004); } for (int i = 0; i < 5; i++) { double z = 2.95 + i * .165, h = (3.72 - z) / M; k.box(-h, h, -.028, 0, z - .022, z + .022, .004); } k.mat("gold"); for (int j = 0; j < 4; j++) for (int i = -4; i < 4; i++) { double x = .05 + (i + .5) * .165, z = 2.95 + (j + .5) * .165; if (std::fabs(x) * M + z < 3.58) k.lathe({x, 0, z}, {0, -1, 0}, {{.045, 0}, {.04, .012}, {.02, .03}, {0, .034}}, 10); } }
    if (L.gable == 1) { s = {"sash", "shutter", .54, 0, 3}; auto e = unit1(-.61, .47, 1.69, 2.67, 2.77, 1.57, .98, pil, s, .16); panel(k, e.first + .28, e.second - .28, 1.14, 1.37, .035, "accent", "panel", -.07); panel(k, e.first + .06, e.first + .22, 1.14, 1.37, .03, "accent", "panel", -.07); panel(k, e.second - .22, e.second - .06, 1.14, 1.37, .03, "accent", "panel", -.07); rays(.84, 1.95, 1.33, 2.45, "accent", "panel", false); }
}

inline double swag(double t) { return 1 - 4 * (t - .5) * (t - .5); }          // the sag of a hanging garland, 0 at its ends

// One repeat of the running scroll as a height map: a wavy stem, a curl in each hollow, and lobed leaves breaking from both.
struct Scroll {
    static const int U = 160, V = 72; std::vector<double> h;
    double at(double u, double v) const { const double x = u * U, y = clamp(v, 0, .9999) * (V - 1); const int i = (int)x % U, j = (int)y, i2 = (i + 1) % U, j2 = std::min(V - 1, j + 1); const double a = x - std::floor(x), b = y - j; return (h[j * U + i] * (1 - a) + h[j * U + i2] * a) * (1 - b) + (h[j2 * U + i] * (1 - a) + h[j2 * U + i2] * a) * b; }
};
inline const Scroll& scrollwork() {
    static Scroll S; if (!S.h.empty()) return S; const double P = .47, H = .21; struct Stroke { std::vector<V2> p; double w0, w1, top; }; std::vector<Stroke> K;
    auto lobe = [&](V2 a, double ang, double L, double w, double bend, double top) { Stroke s{{}, w * .35, .0022, top}; for (int i = 0; i <= 8; i++) { const double t = i / 8., q = ang + bend * t; s.p.push_back({a.x + L * t * std::cos(q), a.y + L * t * std::sin(q)}); } s.w0 = w; K.push_back(s); };
    { Stroke stem{{}, .0125, .0125, .0165}; for (int i = -4; i <= 44; i++) { const double x = P * i / 40; stem.p.push_back({x, H * .5 + .056 * std::sin(2 * PI * x / P)}); } K.push_back(stem); }
    for (int half = 0; half < 2; half++) { const double f = half ? 1 : -1; const V2 c{P * (half ? .75 : .25), H * (half ? .585 : .415)}; Stroke curl{{}, .0215, .0100, .0195}; std::vector<V2> dirs;       // f: which way the curl winds
        for (int i = 0; i <= 44; i++) { const double t = i / 44., a = f * (-.25 + 2 * PI * 1.22 * t) , r = (.079 * (1 - t) + .017 * t) * (1 + .10 * std::sin(PI * t)); curl.p.push_back({c.x + r * 1.12 * std::cos(a), c.y + r * .98 * std::sin(a)}); } K.push_back(curl);
        { Stroke eye{{{c.x + .004, c.y}, {c.x - .006, c.y + f * .004}}, .0125, .0105, .024}; K.push_back(eye); }
        for (int i = 0; i < 7; i++) { const int q = 5 + i * 4; const V2 a = curl.p[q], b = curl.p[q + 1]; const double tan = std::atan2(b.y - a.y, b.x - a.x), side = -f; lobe(a, tan + side * .95, .052 - .0032 * i, .0135 - .0009 * i, side * -.85, .0155); if (i < 4) lobe(a, tan - side * .55, .034, .0085, side * .6, .0135); }
        const V2 r{P * (half ? 1.0 : .5), H * .5}; for (int i = 0; i < 4; i++) lobe({r.x + (half ? -.012 : .012) * 0, r.y}, (half ? -PI / 2 : PI / 2) + (i - 1.5) * .50, .100 - .008 * std::fabs(i - 1.5), .0145, (i - 1.5) * .45, .0140 + .0012 * (i & 1)); for (int i = 0; i < 3; i++) lobe(r, (half ? PI / 2 : -PI / 2) + (i - 1) * .55, .082 - .012 * std::fabs(i - 1.), .0125, (i - 1) * .5, .0128 + .0012 * (i & 1)); }
    S.h.assign(Scroll::U * Scroll::V, 0.);
    for (int j = 0; j < Scroll::V; j++) for (int i = 0; i < Scroll::U; i++) { const double y = H * j / (Scroll::V - 1); double h = 0; for (int wrap = -1; wrap < 2; wrap++) { const double x = P * (double(i) / Scroll::U + wrap); for (const Stroke& s : K) { double best = 1e9, wd = 0; const int n = (int)s.p.size(); for (int q = 0; q + 1 < n; q++) { const V2 a = s.p[q], b = s.p[q + 1]; const double dx = b.x - a.x, dy = b.y - a.y, l = dx * dx + dy * dy, t = clamp(((x - a.x) * dx + (y - a.y) * dy) / l, 0, 1), d = std::hypot(x - a.x - dx * t, y - a.y - dy * t), g = (q + t) / (n - 1), w = 1.22 * mix(s.w0, s.w1, g) * (n < 12 ? .45 + 1.1 * std::sin(PI * std::min(1., .18 + g * .80)) : 1); if (d / w < best) { best = d / w; wd = w; } } if (best < 1) { const double edge = clamp((1 - best) * wd / .0042, 0, 1), body = s.top * (.80 + .20 * std::sqrt(1 - best * best)) - .0028 * std::exp(-best * best * 26); h = std::max(h, body * std::sqrt(edge * (2 - edge))); } } } S.h[j * Scroll::U + i] = h; }
    return S;
}
inline void carve(Kit& k, const Lady& L, double x0, double x1, double z0, double z1, double y) {
    double W = x1 - x0, H = z1 - z0; int nu = int(W / .009), nv = int(H / .009); if (L.carving == 1) {     // laurel garlands hung from bows
        int n = (int)std::lround(W / .60); double p = W / n; k.mat("trim"); struct Lf { double x, z, c, s, a, b, h; }; std::vector<Lf> lf; uint32_t sd = 4400; auto rnd = [&] { return h01(sd++); };      // every leaf laid on by itself
        auto lay = [&](double x, double z, double ang, double a1, double b1, double h1) { lf.push_back({x, z, std::cos(ang), std::sin(ang), a1, b1, h1}); };
        for (int i = 0; i < 46; i++) { double t = (i + .5) / 46, m = std::atan2(-H * .56 * (-8 * (t - .5)), p), w = .010 + .030 * swag(t); for (int s = -1; s < 2; s++) lay(t * p, H * .84 - H * .56 * swag(t) + s * w * (.7 + .5 * rnd()), m + s * (.5 + .6 * rnd()) + (rnd() - .5) * .9, .021 + .012 * rnd(), .0085 + .005 * rnd(), .020 + .018 * rnd() + (s ? 0 : .010)); }
        for (int e = 0; e < 2; e++) for (int i = 0; i < 11; i++) { double a1 = 6.28 * i / 11 + rnd(); lay(e * p + .022 * std::cos(a1), H * .84 + .022 * std::sin(a1), a1, .022 + .008 * rnd(), .011, .026 + .012 * rnd()); }
        for (int e = 0; e < 2; e++) for (int i = 0; i < 9; i++) lay(e * p + (e ? -1 : 1) * (.012 + .010 * std::sin(i * 1.9)), H * (.74 - .065 * i), PI / 2 + (rnd() - .5) * 1.4, .017, .008 - .0004 * i, .018);
        k.relief({x0, y, z0}, {1, 0, 0}, {0, 0, 1}, {0, -1, 0}, W, H, int(W / .0068), int(H / .0068), [&](double u, double v) { double x = u - p * std::floor(u / p), h = 0; for (const Lf& q : lf) { double dx = x - q.x, dz = v - q.z; if (std::fabs(dx) > .036 || std::fabs(dz) > .036) continue; double a1 = (dx * q.c + dz * q.s) / q.a, b1 = (-dx * q.s + dz * q.c) / q.b, r = a1 * a1 + b1 * b1; if (r < 1) h = std::max(h, q.h * std::sqrt(1 - r) * (.80 + .20 * std::min(1., std::fabs(b1) * 3))); } return h; });
    } else if (L.carving == 2) {                       // rosettes joined by pearl swags, touched with gold
        int n = (int)std::lround(W / .475); double p = W / n; k.mat("body"); k.box(x0, x1, y - .002, y + .02, z0, z1, 0); k.mat("trim");
        for (int i = 0; i <= n; i++) { double x = x0 + i * p, z = z0 + H * .62; if (i < n || true) { k.mat("trim"); k.lathe({x, y, z}, {0, -1, 0}, {{.082, 0}, {.08, .014}, {.066, .02}, {.055, .012}, {.05, .010}, {0, .010}}, 18, 60); for (int j = 0; j < 10; j++) { double a = 2 * PI * j / 10; k.lathe({x + .067 * std::cos(a), y - .012, z + .067 * std::sin(a)}, {0, -1, 0}, {{.02, 0}, {.013, .014}, {0, .018}}, 6, 90); } k.mat("gold"); k.lathe({x, y - .008, z}, {0, -1, 0}, {{.036, 0}, {.03, .012}, {0, .022}}, 10, 90); }
            if (i < n) { k.mat("trim"); for (int j = 0; j < 13; j++) { double t = (j + .5) / 13; if (t * p < .085 || (1 - t) * p < .085) continue; k.lathe({x + t * p, y - .004, z0 + H * .52 - H * .34 * swag(t)}, {0, -1, 0}, {{.017, 0}, {.013, .013}, {0, .018}}, 7, 90); } k.mat("gold"); k.lathe({x + p / 2, y - .004, z0 + H * .15}, {0, -1, 0}, {{.026, 0}, {.02, .016}, {0, .024}}, 8, 90); } }
    } else if (L.carving == 3) {                       // a flat-carved running scroll: white leaves standing off a blue ground
        const int n = std::max(1, (int)std::lround(W / .47)); const double P = W / n, cell = .0032; k.mat("body"); k.box(x0, x1, y, y + .02, z0, z1, 0); const Scroll& S = scrollwork(); k.mat("trim");
        k.relief({x0, y + .004, z0}, {1, 0, 0}, {0, 0, 1}, {0, -1, 0}, W, H, int(W / cell), int(H / cell), [&](double u, double v) { const double t = u / P; return 1.75 * S.at(t - std::floor(t), v / H); });
    } else { k.mat("body"); k.box(x0, x1, y - .001, y + .02, z0, z1, 0); }
}

// The curved boxes that close the ends of the gable's overhang.
inline void cheek(Kit& k, const Lady& L, double x, double w, int side) {
    double z0 = L.cheekz[0], z1 = L.cheekz[1]; k.mat("trim"); Loop p{{-.47, z1}, {-.47, z0}}; p = join(p, curve({{-.44, z0 - .04}, {-.45, z0 - .10}, {-.40, z0 - .20}, {-.27, z0 - .32}, {-.17, z0 - .44}, {-.13, L.low + .02}, {-.13, L.low - .02}}, 5)); p = join(p, {{.10, L.low - .02}, {.10, z1}});
    k.plate({x - w / 2, 0, 0}, {0, 1, 0}, {0, 0, 1}, {1, 0, 0}, {p}, w, 50); panel(k, x - w * .34, x + w * .34, z0 + .08, z1 - .07, .022, "trim", "trim", -.47); k.box(x - w / 2 - .012, x + w / 2 + .012, -.485, .11, z0 - .02, z0 + .015);
    k.mat(L.finial == 4 ? "*flash" : "trim"); k.box(x - w / 2 - .014, x + w / 2 + .014, -.485, .115, z1, z1 + .035); if (L.finial != 3 && L.finial != 1) { k.mat(L.finial == 4 ? "accent" : "trim"); finial(k, L.finial == 5 ? 6 : L.finial, x, -.45, z1 + .035, L.finial == 5 ? 1 : .72); }
    if (L.finial == 3) { k.mat("trim"); for (int i = 0; i < 3; i++) k.box(x - w / 2 - .02, x + w / 2 + .02, -.49 + i * .03, -.36 + i * .03, z0 - .07 - i * .07, z0 - .02 - i * .07, .012); }
    (void)side;
}

inline void roofs(Kit& k, const Lady& L, double back) {
    double lift = L.edge * RK, z0 = 4.75 - lift, xe = (z0 - .93) / M, H = xe * RK; k.mat("roof"); auto keep = [&](double u, double v) { return u > .60 || L.gable == 5 || xe - v / RK < 3.22; };      // the gable's corner posts interrupt the eave
    shingles(k, {xe, -.455, z0 - M * xe}, {0, 1, 0}, {-1, 0, M}, back + .455, H, .143, .31, .010, 11 + int(L.x), keep, L.gable == 3); shingles(k, {-xe, -.455, z0 - M * xe}, {0, 1, 0}, {1, 0, M}, back + .455, H, .143, .31, .010, 12 + int(L.x), keep, L.gable == 3);
    for (int i = 0; i * .14 < back + .45; i++) { double y = -.455 + i * .14; k.fresh(); k.rnd = .3 + .4 * k.rnd; for (int s = -1; s < 2; s += 2) k.quad({0, y, z0 + .036}, {0, y + .20, z0 + .026}, {s * .13, y + .20, z0 + .026 - .13 * M}, {s * .13, y, z0 + .036 - .13 * M}, unit({s * M, 0, 1.})); k.quad({-.13, y, z0 + .036 - .13 * M}, {0, y, z0 + .036}, {0, y, z0 - .01}, {-.13, y, z0 - .01 - .13 * M}, {0, -1, 0}); k.quad({.13, y, z0 + .036 - .13 * M}, {0, y, z0 + .036}, {0, y, z0 - .01}, {.13, y, z0 - .01 - .13 * M}, {0, -1, 0}); }
    k.mat("roof"); k.rnd = .5; for (int s = -1; s < 2; s += 2) { double xf = L.gable == 5 ? xe : 3.2; k.face({0, -.45, z0 - .03}, {0, back, z0 - .03}, {s * xf, back, z0 - .03 - M * xf}, {s * xf, -.45, z0 - .03 - M * xf}); k.face({s * xf, .12, z0 - .03 - M * xf}, {s * xf, back, z0 - .03 - M * xf}, {s * xe, back, z0 - .03 - M * xe}, {s * xe, .12, z0 - .03 - M * xe}); }
    k.mat("trim"); for (int s = -1; s < (L.gable == 5 ? 0 : 2); s += 2) k.sweep(s > 0 ? std::vector<V3>{{xe - .16, .1, .80}, {xe - .16, back, .80}} : std::vector<V3>{{-xe + .16, back, .80}, {-xe + .16, .1, .80}}, {0, 0, 1}, {{-.1, .22}, {.14, .22}, {.14, .19}, {.12, .16}, {.11, .10}, {.07, .05}, {.06, 0}, {-.1, 0}});
}

// The run of mouldings round the balcony and the bay: from the wall, along the front, back along the bay's side.
constexpr double SPLAY = .70;                         // how far a bay's side opens out over its metre of depth
inline std::vector<V3> frontRun(const Lady& L, double z, bool recess = true) { double cl = L.bl - .15, cr = L.br + .15; if (recess) return {{-3.12, 1.0, z}, {-3.12, 0, z}, {cr, 0, z}, {cr + SPLAY, 1.0, z}}; return {{cl - SPLAY, 1.0, z}, {cl, 0, z}, {cr, 0, z}, {cr + SPLAY, 1.0, z}}; }

inline void balcony(Kit& k, const Lady& L) {
    double cl = L.bl - .15, cr = L.br + .15; const double* s = L.skirt; const char* field = L.rail == 1 ? "trim" : "body"; auto run = frontRun(L, 0);
    k.mat(L.rail == 3 ? "body" : "trim"); k.sweep(frontRun(L, 0, false), {0, 0, 1}, {{-.05, s[0]}, {.055, s[0]}, {.06, s[0] - .015}, {.06, s[1] + .115}, {.13, s[1] + .105}, {.13, s[1] + .08}, {-.05, s[1] + .08}});   // the bay's sill
    k.mat("trim"); k.sweep(run, {0, 0, 1}, {{-.06, s[1] + .115}, {.13, s[1] + .115}, {.135, s[1] + .095}, {.125, s[1] + .08}, {.095, s[1] + .06}, {.09, s[1] + .035}, {.075, s[1] + .02}, {.07, s[1]}, {-.06, s[1]}});     // hand rail
    if (L.rail == 3) { k.mat("body"); k.sweep(run, {0, 0, 1}, {{-.06, s[1] + .15}, {.12, s[1] + .15}, {.12, s[1] + .115}, {-.06, s[1] + .115}}); }
    double foot = s[3] - .06; k.mat(field); k.box(cl, cr, -.065, .05, foot, s[1] + .01, 0); { auto w = k.in({cr, 0, 0}, unit({SPLAY, 1.0, 0}), unit({-1.0, SPLAY, 0}), {0, 0, 1}); k.box(-.02, 1.30, -.065, .05, foot, s[1] + .01, 0);          // the bay's panelled skirt
        if (L.rail == 0 || L.rail == 1) panel(k, .12, 1.18, s[3], s[2], .045, L.rail ? "accent" : "line", "panel", -.065); if (L.rail == 3) panel(k, .12, 1.18, s[3], s[2], .045, "trim", "body", -.065); if (L.rail == 2) for (int i = 0; i < 4; i++) { double x = .19 + i * .30; panel(k, x - .11, x + .11, s[3], s[2], .055, "trim", "accent", -.065); } if (L.rail == 4) for (int i = 0; i < 4; i++) { double x = .19 + i * .30; panel(k, x - .12, x + .12, s[3], s[2], .055, "accent", "panel", -.065); } k.to(w); }
    double w = cr - cl; if (L.rail == 0) { panel(k, cl + .13, cl + .37, s[3], s[2], .045, "line", "panel", -.065); panel(k, cl + .45, cr - .45, s[3], s[2], .045, "line", "panel", -.065); panel(k, cr - .37, cr - .13, s[3], s[2], .045, "line", "panel", -.065); }
    if (L.rail == 3) { panel(k, cl + .15, cl + .42, s[3], s[2], .045, "trim", "body", -.065); panel(k, cl + .49, cr - .40, s[3], s[2], .045, "trim", "body", -.065); panel(k, cr - .33, cr - .06, s[3], s[2], .045, "trim", "body", -.065); }
    if (L.rail == 1 || L.rail == 2 || L.rail == 4) for (int i = 0; i < 6; i++) { double x = cl + .26 + i * (w - .52) / 5 * 1.02; double h = L.rail == 2 ? .11 : .13; panel(k, x - h, x + h, s[3], s[2], .055, L.rail == 2 ? "trim" : "accent", L.rail == 2 ? "accent" : "panel", -.065); }
    // the open part, over the porch
    double a = -3.17, b = cl; if (L.rail == 2) { k.mat("body"); k.box(a - .03, b + .12, -.13, .02, s[1] - .19 - .03, s[1] - .19 + .17); k.mat("trim"); k.box(a - .05, b + .12, -.14, .03, s[4] + .06, s[1] - .22); k.mat("*tar"); k.face({a, .02, s[1] - .06}, {b + .1, .02, s[1] - .06}, {b + .1, 1.0, s[1] - .04}, {a, 1.0, s[1] - .04}); }
    else {
        auto newel = [&](double x, bool ball) { k.mat("body"); if (L.rail == 1) k.mat("trim"); k.box(x - .085, x + .085, -.09, .08, foot, s[1] + .02); panel(k, x - .05, x + .05, s[3] - .02, s[2] + .03, .022, L.rail == 0 ? "line" : L.rail == 3 ? "trim" : "accent", "panel", -.09, .008, .01); k.mat("trim"); k.box(x - .12, x + .12, -.125, .11, s[1] + .02, s[1] + .055); k.box(x - .135, x + .135, -.14, .125, s[1] + .055, s[1] + .10, .01); k.box(x - .10, x + .10, -.105, .09, s[1] + .10, s[1] + .14, .008); if (ball) finial(k, L.rail == 0 ? 8 : 7, x, -.01, s[1] + .14, L.rail == 0 ? 1 : .8); };
        double nx = L.rail == 0 ? -1.12 : L.rail == 3 ? -1.17 : -1.12; bool two = L.rail != 1; newel(-3.12, two); if (two) newel(nx, true);
        auto bay = [&](double p, double q) {
            if (L.rail == 0) { int n = (int)std::lround((q - p) / .185); double w1 = (q - p) / n; Loops o{rect(p, foot, q, s[1] + .01)}; for (int i = 0; i < n; i++) { double c = p + (i + .5) * w1; o.push_back(join(join(arc({c, s[1] - .115}, w1 * .40, 0, PI, 8), {{c - w1 * .40, s[1] - .14}, {c - w1 * .31, s[1] - .15}, {c - w1 * .31, foot + .08}, {c - w1 * .40, foot + .05}, {c - w1 * .40, foot + .015}}), {{c + w1 * .40, foot + .015}, {c + w1 * .40, foot + .05}, {c + w1 * .31, foot + .08}, {c + w1 * .31, s[1] - .15}, {c + w1 * .40, s[1] - .14}})); } k.mat("body"); k.plate({0, .015, 0}, {1, 0, 0}, {0, 0, 1}, {0, -1, 0}, o, .05, 40); }
            if (L.rail == 1) { int n = (int)std::lround((q - p) / .128); double w1 = (q - p) / n, h = s[1] - foot; k.mat("trim"); Loop t{{.028, 0}, {.03, .02}, {.022, .035}, {.028, .05}, {.046, .12}, {.05, .17}, {.040, .22}, {.026, .26}, {.022, .29}, {.032, .305}, {.022, .32}, {.024, .345}, {.03, .36}, {.03, .38}}; for (V2& v : t) v.y *= h / .38; for (int i = 0; i < n; i++) k.lathe({p + (i + .5) * w1, -.01, foot}, {0, 0, 1}, t, 12); }
            if (L.rail == 3) { int n = (int)std::lround((q - p) / .185); double w1 = (q - p) / n; k.mat("trim"); for (int i = 0; i <= n; i++) k.box(p + i * w1 - .018, p + i * w1 + .018, -.03, .02, foot, s[1] + .01, .004); for (int i = 0; i < n; i++) for (int j = 0; j < 2; j++) { double z = foot + (s[1] - foot) * (j ? .70 : .36) + (i & 1 ? .035 : -.02); k.box(p + i * w1, p + (i + 1) * w1, -.026, .016, z - .018, z + .018, .004); } }
            if (L.rail == 4) { int n = std::max(1, (int)std::lround((q - p) / .37)); double w1 = (q - p) / n, zc = (foot + s[1]) / 2; k.mat("trim"); for (int i = 0; i <= n; i++) { double x = p + i * w1; if (i < n) { double c = x + w1 / 2; Loops o{disc({c, zc}, .118, 8), disc({c, zc}, .062, 14)}; k.plate({0, .01, 0}, {1, 0, 0}, {0, 0, 1}, {0, -1, 0}, o, .045); for (int j = -1; j < 2; j++) { k.box(c + j * .06 - .016, c + j * .06 + .016, -.03, .01, zc + (j ? .09 : .11), s[1] + .01, .003); k.box(c + j * .06 - .016, c + j * .06 + .016, -.03, .01, foot, zc - (j ? .09 : .11), .003); } k.box(c - w1 / 2, c - .11, -.03, .01, zc - .016, zc + .016, .003); k.box(c + .11, c + w1 / 2, -.03, .01, zc - .016, zc + .016, .003); } k.box(x - .022, x + .022, -.032, .012, foot, s[1] + .01, .003); } }
        };
        if (two) { bay(-3.03, nx - .09); bay(nx + .09, b); } else bay(-3.03, b);
        k.mat("trim"); k.box(-3.17, -3.07, .05, 1.0, foot, foot + .06); auto w0 = k.in({-3.12, 0, 0}, {0, 1, 0}, {1, 0, 0}, {0, 0, 1}); bay(.10, .98); k.to(w0);
        k.mat("*tar"); k.face({-3.1, 0, foot + .01}, {b, 0, foot + .01}, {b, 1.0, foot + .03}, {-3.1, 1.0, foot + .03});
    }
    // the base below, then the cornice over the ground floor
    k.mat(L.rail == 3 ? "body" : "trim"); k.sweep(run, {0, 0, 1}, {{-.05, foot + .005}, {.085, foot + .005}, {.10, foot - .015}, {.10, s[4] + .06}, {.125, s[4] + .045}, {.13, s[4] + .01}, {-.05, s[4] + .01}}); if (L.rail == 3) { k.mat("trim"); k.sweep(run, {0, 0, 1}, {{0, foot + .008}, {.11, foot + .008}, {.11, foot - .06}, {0, foot - .06}}); }
    double t = s[4]; k.mat(L.rail == 3 ? "body" : "trim"); k.sweep(run, {0, 0, 1}, {{-.05, t + .05}, {.16, t + .035}, {.285, t - .005}, {.285, t - .03}, {.27, t - .045}, {.245, t - .085}, {.21, t - .10}, {.21, t - .115}}, false, false); k.mat("trim"); k.sweep(run, {0, 0, 1}, {{.18, t - .10}, {.215, t - .10}, {.215, t - .165}, {.05, t - .17}, {.045, t - .22}, {-.05, t - .22}}, false, false);
    k.mat("trim"); auto r2 = frontRun(L, 0); for (int q = 1; q < 3; q++) { V3 u = unit(r2[q + 1] - r2[q]), o = cross(u, {0, 0, 1}); double Ln = len(r2[q + 1] - r2[q]); for (double x = .03; x < Ln - .03; x += .062) { V3 c = r2[q] + u * x; auto w2 = k.in(c, u, o * -1, {0, 0, 1}); k.box(0, .034, -.075, 0, t - .205, t - .172, 0); k.to(w2); } }
}

inline void upper(Kit& k, const Lady& L, const Lady&) {
    double cl = L.bl - .15, cr = L.br + .15, foot = L.skirt[1]; const double yw = 1.0;
    // the wall behind the balcony, and its window
    double w0 = L.wc - .45, w1 = L.wc + .45, z0 = -2.24, z1 = -.02; k.mat("body"); siding(k, -3.33, cl - SPLAY + .05, foot - .4, .12, .235, {{w0 - .02, w1 + .02, z0 - .02, z1 + .02}}, yw, .12); siding(k, cr + SPLAY - .05, 3.34, -3.25, .12, .235, {}, yw, .12);
    { auto w = k.in({0, yw, 0}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}); Sash s; s.look = L.look == 5 ? 0 : L.look; s.inside = L.look == 1 ? "shade" : L.look == 3 ? "shutter" : "curtain"; s.frame = L.gable == 4 || L.gable == 3 ? "trim" : "sash"; window(k, w0, w1, z0, z1, s, 21); const char* pc = L.gable == 4 ? "panel" : "trim"; pilaster(k, w0 - .085, .165, z0 - .06, .05, .05, 1, pc, "trim", 4, .12); pilaster(k, w1 + .085, .165, z0 - .06, .05, .05, 1, pc, "trim", 4, .12);
      k.mat(L.gable == 2 ? "body" : "trim"); k.box(w0 - .24, w1 + .24, -.13, .02, z0 - .11, z0 - .05); k.box(w0 - .19, w1 + .19, -.08, .02, z0 - .16, z0 - .11); k.mat("trim"); fluted(k, -3.36, -3.17, foot - .4, .12, .05, 4); k.to(w); }
    // the bay: front, then its two sides
    Sash s; s.lead = L.gable == 3 ? 2 : 1; s.look = L.look; s.transom = L.transom; s.inside = L.look == 1 ? "shade" : L.look == 3 ? "shutter" : "curtain"; s.frame = L.gable == 4 || L.gable == 3 ? "trim" : "sash"; double a = L.bl + .115, b = L.br - .115, sill = L.skirt[0] - .02, head = L.gable == 5 ? .09 : .03, in = L.gable == 5 ? .115 : .13;
    k.mat(L.gable == 3 ? "body" : L.gable == 5 ? "body" : "trim"); k.box(cl, a + in, -.004, .10, sill, .13, 0); k.box(b - in, cr, -.004, .10, sill, .13, 0); k.box(a + in, b - in, -.004, .10, head, .13, 0);
    k.mat(L.gable == 2 ? "sash" : "trim"); if (L.gable != 5) { k.box(a + .02, a + in, -.028, .02, sill, head + .05); k.box(b - in, b - .02, -.028, .02, sill, head + .05); k.box(a + .02, b - .02, -.032, .02, head, head + .05); k.box(a + in - .045, a + in, -.042, .02, sill, head + .02); k.box(b - in, b - in + .045, -.042, .02, sill, head + .02); }
    window(k, a + in, b - in, sill, head, s, 31); const char* shaft = L.gable == 4 ? "panel" : "trim"; const char* ring = L.gable == 5 ? "gold" : "trim"; int cap = L.gable == 3 ? 1 : 0; pilaster(k, L.bl, .23, sill - .05, L.low - .01, .05, cap, shaft, ring, 6); pilaster(k, L.br, .23, sill - .05, L.low - .01, .05, cap, shaft, ring, 6);
    for (int side = 0; side < 2; side++) {
        auto w = side ? k.in({cr, 0, 0}, unit({SPLAY, 1.0, 0}), unit({-1.0, SPLAY, 0}), {0, 0, 1}) : k.in({cl - SPLAY, 1.0, 0}, unit({SPLAY, -1.0, 0}), unit({1.0, SPLAY, 0}), {0, 0, 1}); double LS = std::hypot(SPLAY, 1.0), p = side ? .20 : LS - .93, q = side ? .93 : LS - .20; Sash t = s; t.transom = 0; t.look = L.look; t.proud = .062; t.front = .030; double hh = .02;
        k.mat("body"); if (L.gable == 4) k.mat("trim"); k.box(0, p, -.002, .10, sill, .13, 0); k.box(q, LS, -.002, .10, sill, .13, 0); k.box(p, q, -.002, .10, hh, .13, 0); k.mat("trim"); for (double x : {p - .10, q}) { k.box(x, x + .10, -.03, .02, sill, hh + .08); k.box(x + (x < p ? .055 : 0), x + (x < p ? .10 : .045), -.045, .02, sill, hh + .03); } k.box(p - .10, q + .10, -.03, .02, hh, hh + .08);
        for (double x : {.012, LS - .09}) k.box(x, x + .070, -.026, .02, sill, .13); window(k, p, q, sill, hh, t, 41 + side); k.mat("trim"); k.box(p - .13, q + .13, -.07, .02, sill - .03, sill + .02); k.to(w);
    }
    // the soffit over the recess and round the bay, and the side walls
    k.mat("trim"); k.box(-3.3, 3.3, -.10, 1.05, .10, .15, 0); k.box(-3.28, 3.28, .0, .05, .10, L.low + .05, 0); k.mat("body"); for (int side = 0; side < 2; side++) { auto w = side ? k.in({3.33, 0, 0}, {0, 1, 0}, {-1, 0, 0}, {0, 0, 1}) : k.in({-3.33, 11, 0}, {0, -1, 0}, {1, 0, 0}, {0, 0, 1}); if (side) { siding(k, .08, 11, .10, 1.05, .235, {}, 0, .12); siding(k, 1.0, 11, -10, .10, .235, {}, 0, .02); k.mat("trim"); fluted(k, .99, 1.16, -9.6, .10, .035, 4); } else { siding(k, 0, 10.9, .10, 1.05, .235); siding(k, 0, 10, -10, .10, .235); } k.mat("body"); k.to(w); }
    // hanging posts, brackets and fretwork under the front cornice
    struct V { double pl, pr, zl, zr, f0, w0, p1, a, b, p2, f1, w1, w2, z; bool dl, dr; }; static const std::map<int, V> T = {{5, {-3.25, 3.30, -.22, -.20, -3.13, .78, -2.29, -2.22, -.63, -.57, .22, .72, .80, .17, 1, 1}}, {4, {-3.29, 3.30, -.22, -.20, 0, 0, 0, -3.17, -.82, -.76, .24, .92, .90, .09, 1, 1}}, {3, {-3.25, 3.36, -.42, -.42, -3.16, .74, -2.36, -2.29, -.49, -.41, .32, .66, .88, .12, 1, 1}}, {2, {-3.36, 3.22, -.36, -.14, -3.27, .76, -2.45, -2.38, -.58, -.50, .22, .64, .84, .15, 1, 0}}, {1, {-3.23, 3.35, -.36, -.36, -3.14, .70, -2.33, -2.25, -.45, -.40, .40, .68, .80, .15, 1, 1}}};
    const V& v = T.at(L.gable); const char* rays = L.gable == 5 ? "panel" : L.gable == 4 ? "panel" : L.gable == 3 ? "body" : L.gable == 2 ? "gold" : "panel"; const char* board = L.gable == 2 ? "body" : "trim"; double pw = .17, zt = v.z;
    auto post = [&](double x, double zz, bool d, double pd) { k.mat("trim"); k.box(x - pw / 2, x + pw / 2, -.085, .085, zz, zt + .02, .008); if (L.gable == 5) { k.mat("gold"); k.box(x - pw / 2 - .01, x + pw / 2 + .01, -.095, .095, zt - .19, zt - .175, .003); k.mat("trim"); volute(k, x - pw / 2, -.085, zt - .085, .046, .04); volute(k, x + pw / 2, -.085, zt - .085, .046, .04); auto w = k.in({x + pw / 2, 0, 0}, {0, 1, 0}, {-1, 0, 0}, {0, 0, 1}); volute(k, -.085, 0, zt - .085, .046, .04); volute(k, .085, 0, zt - .085, .046, .04); k.to(w); k.mat("gold"); k.box(x - pw / 2 - .035, x + pw / 2 + .035, -.13, .13, zt - .04, zt - .025, .003); k.mat("trim"); k.box(x - pw / 2 - .04, x + pw / 2 + .04, -.135, .135, zt - .025, zt + .02, .006); } k.mat("trim"); if (d && L.gable == 5) k.lathe({x, 0, zz}, {0, 0, 1}, {{0, -.205}, {.060, -.202}, {.078, -.185}, {.083, -.160}, {.080, -.142}, {.046, -.136}, {.042, -.122}, {.060, -.104}, {.062, -.092}, {.074, -.084}, {.076, -.070}, {.088, -.060}, {.090, -.046}, {.102, -.034}, {.106, -.012}, {.100, .004}, {0, .004}}, 22, 40); else if (d) drop(k, x, 0, zz, pd); };
    post(v.pl, v.zl, v.dl, 1); post(v.pr, v.zr, v.dr, 1); auto mini = [&](double x) { k.mat("trim"); k.box(x - .052, x + .052, -.055, .045, -.20, zt, .006); drop(k, x, -.005, -.20, .78); };
    if (v.w0 > 0) { fan(k, v.f0, zt, 1, v.w0, .29, .06, rays, board, .03, .05); mini(v.p1); } mini(v.p2); fan(k, v.f1, zt, -1, v.w1, L.gable == 4 ? .36 : .30, L.gable == 4 ? .14 : .03, rays, board, .03, .05); fan(k, cr + .01, zt, 1, v.w2, L.gable == 4 ? .36 : .30, L.gable == 4 ? .10 : .06, rays, board, .03, .05);
    if (L.gable == 5) { k.mat("trim"); k.box(v.a, v.b, -.035, .02, -.005, .05); int n = 10; for (int i = 0; i < n; i++) { double x = v.a + (i + .5) * (v.b - v.a) / n; k.lathe({x, -.005, -.10}, {0, 0, 1}, {{0, 0}, {.016, .012}, {.012, .03}, {.02, .042}, {.013, .055}, {.013, .235}, {.030, .245}, {.034, .26}, {.034, .27}}, 10); } }
    else { weave(k, v.a, v.b, -.14, zt, .01, L.gable == 4 ? .098 : .117); k.mat(L.gable == 2 ? "body" : "trim"); k.box(v.a, v.b, -.05, .03, -.19, -.14); }
    // side brackets from the hanging post back to the wall, with a ladder frieze over the bay's side
    for (int side = 0; side < 2; side++) {
        double x = side ? v.pr : v.pl; auto w = k.in({x, 0, 0}, {0, 1, 0}, {-1, 0, 0}, {0, 0, 1}); k.mat("trim"); double z = zt, W = .98; Loop o; bool ladder = side && L.gable != 5; double q = ladder ? .24 : .03;
        if (ladder) { Loops lad{rect(.085, z - q, W, z)}; for (int i = 0; i < 3; i++) { double c = .30 + i * .235; lad.push_back(rect(c - .075, z - .185, c + .075, z - .055)); } k.plate({0, 0, 0}, {1, 0, 0}, {0, 0, 1}, {0, -1, 0}, lad, .05); }
        o = join(curve({{.10, z - q}, {.30, z - q - .03}, {.50, z - q - .07}, {.70, z - q - .20}, {.82, z - q - .40}, {.87, z - q - .62}, {.90, z - q - .70}, {.90, z - q - .80}, {.95, z - q - .86}, {.965, z - q - 1.0}}, 5), {{W + .02, z - q - 1.0}, {W + .02, z - q}}); k.plate({0, 0, 0}, {1, 0, 0}, {0, 0, 1}, {0, -1, 0}, {o}, .06);
        if (L.gable != 5) { auto w2 = k.in({W - .02, -.06, z - q - .02}, {-1, 0, 0}, {0, 1, 0}, {0, 0, 1}); k.mat(rays); for (int i = 0; i < 5; i++) { double a0 = PI / 2 * (i + .1) / 5, a1 = PI / 2 * (i + .9) / 5, R = .20; k.plate({0, 0, 0}, {1, 0, 0}, {0, 0, 1}, {0, -1, 0}, {{{.03 * std::cos(a0), -.03 * std::sin(a0)}, {R * std::cos(a0), -R * std::sin(a0)}, {R * std::cos(a1), -R * std::sin(a1)}, {.03 * std::cos(a1), -.03 * std::sin(a1)}}}, .008, 35, false); } k.to(w2); }
        k.to(w);
    }
}

inline void gable(Kit& k, const Lady& L) {
    const double Z = 4.75, X = 3.45; std::vector<V3> path{{-X, 0, Z - M * X}, {0, 0, Z}, {X, 0, Z - M * X}}; V3 F{0, -1, 0}; double e = L.edge, c = L.crown, b = L.board, i = L.inner, lv = L.tymp - .06, sd = L.gable == 5 ? 3.40 : 3.27;
    const char* rb = L.gable == 1 ? "trim" : L.gable == 3 || L.gable == 2 ? "body" : "panel";
    k.mat("trim"); if (L.gable == 4) { k.mat("*flash"); k.sweep(path, F, {{e, .1}, {e, .485}, {e + .07, .485}, {e + .07, .1}}, false, true, 38, lv, sd); k.mat("accent"); e += .07; } if (L.gable == 1) { k.mat("line"); k.sweep(path, F, {{e, .1}, {e, .47}, {e + .08, .45}, {e + .08, .1}}, false, true, 38, lv, sd); k.mat("trim"); e += .08; }
    if (L.gable == 4) { k.sweep(path, F, {{e, .1}, {e, .474}, {e + .075, .468}, {e + .082, .45}, {e + .082, .1}}, false, true, 38, lv, sd); k.mat("trim"); e += .082; }
    double h = c - e; if (L.gable == 5) k.sweep(path, F, {{e, .1}, {e, .448}, {e + h * .13, .456}, {e + h * .18, .444}, {e + h * .30, .438}, {e + h * .46, .422}, {e + h * .60, .405}, {e + h * .66, .402}, {e + h * .68, .412}, {e + h * .96, .408}, {c, .388}, {c, .1}}, false, true, 30, lv, sd); else k.sweep(path, F, {{e, .1}, {e, .455}, {e + h * .10, .460}, {e + h * .20, .450}, {e + h * .23, .436}, {e + h * .46, .430}, {e + h * .49, .416}, {e + h * .72, .410}, {e + h * .75, .394}, {c, .388}, {c, .1}}, false, true, 30, lv, sd);
    k.mat(rb); k.sweep(path, F, {{c - .005, .1}, {c - .005, .33}, {b, .33}, {b, .1}}, false, true, 38, lv, sd); k.mat("trim");
    if (L.dent > 0) for (int s = -1; s < 2; s += 2) { V3 u = unit({double(s), 0, -M}), n = unit({s * M, 0, 1}); auto w = k.in(V3{0, 0, Z} - n * (c + .017), u, {0, 1, 0}, n); for (double x = .20; x < 4.55; x += .130) { double z = Z - (c / (1 / RK)) - x * M / RK; if (z > L.tymp + .05) k.box(x, x + .078, -.356, -.30, -.031, .026, .006); } k.to(w); }
    if (L.gable == 5) { k.mat("line"); for (double a : {c, b - .006}) k.sweep(path, F, {{a, .30}, {a, .336}, {a + .012, .336}, {a + .012, .30}}, false, false, 38, lv, sd); k.mat("trim"); }
    k.sweep(path, F, {{b, .1}, {b, .345}, {b + (i - b) * .25, .352}, {b + (i - b) * .5, .338}, {b + (i - b) * .55, .325}, {i - .012, .32}, {i, .305}, {i, L.gable == 5 ? .02 : .09}}, false, true, 38, lv, sd);
    if (L.gable == 5) for (int s = -1; s < 2; s += 2) for (int j = 0; j < 8; j++) {      // rosettes on the barge board
        double x = .26 + j * .375, z = 4.017 - M * x; k.mat("trim"); k.lathe({s * x, -.33, z}, F, {{.088, 0}, {.087, .014}, {.078, .028}, {.066, .034}}, 28, 70); k.mat("gold"); k.lathe({s * x, -.33, z}, F, {{.067, .033}, {.062, .037}, {.055, .034}, {.053, .024}}, 28, 70); k.mat("body"); k.lathe({s * x, -.33, z}, F, {{.054, .024}, {.030, .022}}, 28, 70); k.mat("trim"); k.lathe({s * x, -.33, z}, F, {{.031, .018}, {.029, .032}, {.018, .043}, {0, .046}}, 20, 70); }
    // the ornament at the peak
    double y0 = L.gable == 5 ? -.50 : -.61; k.mat("trim"); double pt = L.gable == 5 ? 4.86 : L.gable == 3 ? 4.68 : 4.62; { double pw = L.gable == 5 ? .060 : .050, pd = L.gable == 5 ? .125 : .10; k.box(-pw, pw, y0, y0 + pd, L.gable == 5 ? 4.12 : 4.44, pt, .008); } k.mat(L.finial == 4 ? "*flash" : "trim"); k.box(-.068, .068, y0 - .010, y0 + .125, pt, pt + .03); k.mat(L.finial == 4 ? "accent" : "trim"); finial(k, L.finial, 0, y0 + .058, pt + .03, L.gable == 5 ? .98 : L.gable == 1 ? 1.03 : 1.12); k.mat("trim");
    if (L.gable == 5) { k.box(-.072, .072, y0 - .012, y0 + .14, 4.10, 4.15); k.box(-.055, .055, y0 + .03, -.33, 3.98, 4.12); auto w = k.in({0, -.33, 0}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}); fluted(k, -.08, .08, 3.63, 4.14, .09, 4); k.to(w); }
    else {                                              // a post, a scroll, a web that leans back to the wall, and a slim curved tail
        double end = L.gable == 4 ? 2.90 : L.gable == 3 ? 3.10 : L.gable == 2 ? 3.42 : 3.22; const double w0 = .042; auto side = [&](const Loop& q, double hw) { k.plate({-hw, 0, 0}, {0, 1, 0}, {0, 0, 1}, {1, 0, 0}, {q}, 2 * hw, 40); };
        side({{y0 + .02, 4.44}, {y0 + .015, 4.36}, {y0 + .05, 4.31}, {y0 + .055, 4.27}, {y0 + .02, 4.24}, {y0 + .025, 4.20}, {y0 + .075, 4.17}, {y0 + .09, 4.12}, {y0 + .27, 4.12}, {y0 + .14, 4.44}}, w0 + .004); k.box(-w0 - .010, w0 + .010, y0 + .075, y0 + .28, 4.10, 4.125, .006);
        side({{y0 + .090, 4.10}, {y0 + .100, 3.95}, {y0 + .135, 3.74}, {y0 + .205, 3.52}, {y0 + .225, 3.46}, {y0 + .40, 3.46}, {y0 + .40, 3.60}, {y0 + .30, 4.10}}, w0); k.box(-w0 - .012, w0 + .012, y0 + .205, y0 + .42, 3.425, 3.46, .008);
        if (L.gable == 2) k.lathe({0, -.36, 3.21}, {0, 0, 1}, {{0, 0}, {.05, .02}, {.066, .06}, {.055, .10}, {.03, .13}, {.05, .15}, {.055, .19}, {.05, .23}}, 14);
        else side(join(curve({{-.375, 3.425}, {-.365, mix(3.425, end, .22)}, {-.315, mix(3.425, end, .50)}, {-.255, mix(3.425, end, .76)}, {-.250, end}}, 5), curve({{-.165, end}, {-.170, mix(3.425, end, .72)}, {-.215, mix(3.425, end, .50)}, {-.262, mix(3.425, end, .24)}, {-.265, 3.425}}, 5)), w0 - .006);
    }
    // the tympanum
    double yt = L.gable == 5 ? -.03 : -.10, base = L.tymp - .12; auto w = k.in({0, yt, 0}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}); double tz = Z - (i - .05) * RK, half = (tz - base) / M; double a0, a1, b0, b1; if (L.gable == 5) { a0 = -.60; a1 = .62; b0 = 1.25; b1 = 2.53; } else if (L.gable == 4) { a0 = -.545; a1 = .515; b0 = 1.52; b1 = 2.44; } else if (L.gable == 3) { a0 = -.45; a1 = .61; b0 = 1.68; b1 = 2.58; } else if (L.gable == 2) { a0 = -.55; a1 = .52; b0 = 1.66; b1 = 2.60; } else { a0 = -.61; a1 = .47; b0 = 1.69; b1 = 2.67; }
    k.mat(L.gable == 4 ? "trim" : L.gable == 1 ? "body" : "body"); k.plate({0, .05, 0}, {1, 0, 0}, {0, 0, 1}, {0, -1, 0}, {{{-half, base}, {half, base}, {0, tz}}, rect(a0, b0, a1, b1)}, .05); gableWindow(k, L); k.to(w);
    // front cornice: the sloping top, crown, blocks, frieze and the moulding below
    double xl = L.gable == 5 ? -3.18 : -3.22, xr = L.gable == 5 ? 3.32 : 3.22; std::vector<V3> run{{xl, 0, 0}, {xr, 0, 0}}; if (L.gable == 5) run.push_back({xr, 9, 0}); double t = L.top, f = L.soffit, q = t - f;
    k.mat(L.gable == 5 ? "trim" : "pent"); k.sweep({{xl, 0, 0}, {xr, 0, 0}}, {0, 0, 1}, {{.03, L.tymp}, {.12, L.tymp - .005}, {.45, L.pent + .012}, {.455, L.pent - .01}, {.40, L.pent - .01}}, false, true); k.mat(L.gable == 2 ? "body" : "trim");
    k.sweep(run, {0, 0, 1}, {{0, t}, {.44, t}, {.445, t - .02}, {.43, t - .035}, {.41, t - q * .36}, {.375, t - q * .55}, {.36, t - q * .58}, {.36, t - q * .60}}, false, false); k.mat("trim"); k.sweep(run, {0, 0, 1}, {{.34, t - q * .60}, {.362, t - q * .60}, {.362, f + .01}, {.35, f}, {.10, f}}, false, false);
    if (L.gable == 5) { for (int g = 0; g < 2; g++) { V3 u = g ? V3{0, 1, 0} : V3{1, 0, 0}, o{g ? xr : xl, 0, 0}; auto w3 = k.in(o, u, cross(u, {0, 0, 1}) * -1, {0, 0, 1}); double Ln = g ? 6 : xr - xl + .1; k.box(0, Ln, -.16, 0, f - .06, f + .002); for (double x = g ? -.12 : .02; x < Ln; x += .083) k.box(x, x + .046, -.20, -.10, f - .05, f + .002, .003); k.to(w3); } }
    else { int n = 14; double p = .435, x0 = -(n - 1) * p / 2 + (L.gable == 3 ? .0 : L.gable == 2 ? .0 : .0); k.box(xl, xr, -.17, 0, f - .035, f + .002); for (int j = 0; j < n; j++) { double x = x0 + j * p; k.box(x - .058, x + .058, -.31, -.12, L.mod, f - .03, .012); k.box(x - .066, x + .066, -.32, -.12, f - .035, f - .012, .004); } }
    double fz1 = L.gable == 5 ? f - .055 : f; if (L.carving == 0 || L.carving == 1) { k.mat(L.carving ? "trim" : "body"); k.box(xl, xr, -.10, 0, L.frieze - .01, fz1, 0); } if (L.carving == 1) carve(k, L, -3.05, 3.05, L.frieze + .005, L.frieze + .225, -.10); if (L.carving == 2) carve(k, L, xl, xr, L.frieze, L.frieze + .23, -.10); if (L.carving == 2) { k.mat("body"); k.box(xl, xr, -.10, 0, L.frieze + .23, fz1, 0); }
    if (L.carving == 3) { k.mat("body"); k.sweep(run, {0, 0, 1}, {{.099, fz1}, {.099, L.frieze - .01}}, false, false); carve(k, L, xl, xr + .1, L.frieze, L.frieze + .21, -.10); auto w3 = k.in({xr, 0, 0}, {0, 1, 0}, {-1, 0, 0}, {0, 0, 1}); carve(k, L, -.1, 5, L.frieze, L.frieze + .21, -.10); k.to(w3); }
    double z = L.frieze, lo = L.low, r = z - lo; k.mat("trim"); std::vector<V3> run2 = run; if (L.gable != 5) run2 = {{-3.3, 0, 0}, {3.3, 0, 0}}; k.sweep(run2, {0, 0, 1}, {{.09, z + .004}, {.15, z - .004}, {.16, z - r * .18}, {.15, z - r * .30}, {.128, z - r * .42}, {.125, z - r * .62}, {.115, z - r * .66}, {.112, lo}, {.09, lo - .003}, {-.02, lo - .003}}, false, true);
    if (L.cheeks) cheek(k, L, L.cheek[0], L.cheek[2], 0); if (L.cheeks > 1) cheek(k, L, L.cheek[1], L.cheek[2], 1);
}
}  // namespace kit
