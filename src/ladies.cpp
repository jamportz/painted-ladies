// ladies.cpp -- San Francisco's Painted Ladies, rebuilt from photographs and rendered through the Arnold C++ API.
//
//   ladies scene.cfg [key=value ...]        later files and key=value arguments win
//
//   view=A|B|<name>  scale=0.25  aa=4  threads=8  out=out/ladies  only=6 (one house)  ass=1  usd=1
//   groups=1   also write what the sun and the sky each contribute, from the one render
//   aovs=1     also write part ids, albedo and normals
//
// The geometry (street.h and below) knows nothing about Arnold and is z up in metres; it is stood on y here.
#define _CRT_SECURE_NO_WARNINGS
#include "myriad/core.h"
#include "street.h"
#include "settle.h"

#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>      // after the Arnold headers: it defines a function-like RGB() macro
#include <psapi.h>
static double peakGB() { PROCESS_MEMORY_COUNTERS m{}; GetProcessMemoryInfo(GetCurrentProcess(), &m, sizeof(m)); return m.PeakWorkingSetSize / 1073741824.0; }
#else
#include <sys/resource.h>
static double peakGB() { rusage u{}; getrusage(RUSAGE_SELF, &u); return u.ru_maxrss / 1048576.0; }
#endif
using namespace my;

// ------------------------------------------------------------------ the numbers
struct Cfg {
    std::map<std::string, std::string> kv;
    static std::string trim(const std::string& s) {
        size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
        return a == std::string::npos ? "" : s.substr(a, b - a + 1);
    }
    void set(const std::string& line) {
        size_t e = line.find('=');
        if (e != std::string::npos) kv[trim(line.substr(0, e))] = trim(line.substr(e + 1));
    }
    void load(const std::string& path) {
        std::ifstream f(path);
        if (!f) { std::printf("can't read %s\n", path.c_str()); std::exit(1); }
        for (std::string l; std::getline(f, l);) set(l.substr(0, l.find('#')));
    }
    bool has(const std::string& k) const { return kv.count(k) != 0; }
    std::string str(const std::string& k, const char* fallback = nullptr) const {
        auto it = kv.find(k);
        if (it != kv.end()) return it->second;
        if (!fallback) { std::printf("the .cfg files don't set %s\n", k.c_str()); std::exit(1); }
        return fallback;
    }
    double num(const std::string& k) const { return std::atof(str(k).c_str()); }
    double num(const std::string& k, double d) const { return has(k) ? num(k) : d; }
    static std::vector<double> numbers(const std::string& s) { std::vector<double> r; std::stringstream ss(s); for (std::string t; std::getline(ss, t, ',');) r.push_back(std::atof(t.c_str())); return r; }
    std::vector<double> row(const std::string& k) const { return numbers(str(k)); }                                                    // "a, b, c"
    AtRGB rgb(const std::string& k) const { std::vector<double> r = row(k); return AtRGB((float)r.at(0), (float)r.at(1), (float)r.at(2)); }
};

// ------------------------------------------------------------------ node helpers
static AtNode* nd(const char* type, const std::string& name) { return AiNode(nullptr, AtString(type), AtString(name.c_str())); }
static void setf(AtNode* n, const char* p, double v) { AiNodeSetFlt(n, S(p), (float)v); }
static void seti(AtNode* n, const char* p, int v) { AiNodeSetInt(n, S(p), v); }
static void setb(AtNode* n, const char* p, bool v) { AiNodeSetBool(n, S(p), v); }
static void sets(AtNode* n, const char* p, const std::string& v) { AiNodeSetStr(n, S(p), AtString(v.c_str())); }
static void setc(AtNode* n, const char* p, const AtRGB& c) { AiNodeSetRGB(n, S(p), c.r, c.g, c.b); }
static AtVector up(double x, double y, double z) { return AtVector((float)x, (float)z, (float)-y); }       // z up to y up
static AtVector up(const std::vector<double>& v, int i) { return up(v.at(i), v.at(i + 1), v.at(i + 2)); }

static AtNode* mesh(const std::string& name, const kit::Mesh& m, AtNode* shader, unsigned id) {
    const size_t n = m.P.size() / 3; std::vector<AtVector> P(n), N(n); std::vector<AtVector2> uv(n); std::vector<float> rnd(n);
    for (size_t i = 0; i < n; i++) { P[i] = up(m.P[3 * i], m.P[3 * i + 1], m.P[3 * i + 2]); N[i] = up(m.N[3 * i], m.N[3 * i + 1], m.N[3 * i + 2]); uv[i] = AtVector2(m.U[3 * i], m.U[3 * i + 1]); rnd[i] = m.U[3 * i + 2]; }
    AtNode* s = nd("polymesh", name);
    AiNodeSetArray(s, S("nsides"), to_array(AI_TYPE_UINT, std::vector<uint32_t>(m.I.size() / 3, 3)));
    for (const char* a : {"vidxs", "nidxs", "uvidxs"}) AiNodeSetArray(s, S(a), to_array(AI_TYPE_UINT, m.I));
    AiNodeSetArray(s, S("vlist"), to_array(AI_TYPE_VECTOR, P)); AiNodeSetArray(s, S("nlist"), to_array(AI_TYPE_VECTOR, N)); AiNodeSetArray(s, S("uvlist"), to_array(AI_TYPE_VECTOR2, uv));
    setb(s, "smoothing", true); AiNodeDeclare(s, S("rnd"), "varying FLOAT"); AiNodeSetArray(s, S("rnd"), to_array(AI_TYPE_FLOAT, rnd));
    if (!m.C.empty()) { std::vector<AtRGB> c(n); for (size_t i = 0; i < n; i++) c[i] = AtRGB(m.C[3 * i], m.C[3 * i + 1], m.C[3 * i + 2]); AiNodeDeclare(s, S("tint"), "varying RGB"); AiNodeSetArray(s, S("tint"), to_array(AI_TYPE_RGB, c)); }
    AiNodeSetUInt(s, S("id"), id); set_shader(s, shader); return s;
}

// ------------------------------------------------------------------ paint, glass, slate and leaves
static AtNode* times(const std::string& name, AtNode* a, AtNode* b) { AtNode* m = nd("multiply", name); AiNodeLink(a, S("input1"), m); AiNodeLink(b, S("input2"), m); return m; }
static AtNode* mottled(const std::string& name, const AtRGB& c, double lo, double hi, double scale, int octaves) { AtNode* n = nd("noise", name); seti(n, "octaves", octaves); AiNodeSetVec(n, S("scale"), (float)scale, (float)scale, (float)scale); setc(n, "color1", c * (float)lo); setc(n, "color2", c * (float)hi); return n; }
static AtNode* by_piece(const std::string& name, double lo, double hi) { AtNode* u = nd("user_data_float", name + "_rnd"); sets(u, "attribute", "rnd"); AtNode* r = nd("range", name + "_piece"); AiNodeLink(u, S("input"), r); setf(r, "output_min", lo); setf(r, "output_max", hi); return r; }

static AtNode* material(const Cfg& c, const std::string& part) {
    const bool shabby = part.rfind("4.", 0) == 0;           // the fourth house was waiting for its painters
    static AtNode* soils[2] = {nullptr, nullptr}; AtNode*& dirt = soils[shabby];
    if (!dirt && c.num("dirt", 1) > 0) { dirt = nd("ambient_occlusion", shabby ? "dirt4" : "dirt"); AiNodeSetUInt(dirt, S("samples"), 2); setf(dirt, "spread", .85); setf(dirt, "far_clip", c.num("dirt.reach", .10)); setc(dirt, "black", shabby ? AtRGB(.60f, .54f, .46f) : AtRGB(.80f, .76f, .70f)); setc(dirt, "white", AtRGB(1, 1, 1)); }
    const kit::Paint p = kit::paint(part); const std::string bare = part.substr(part.find('.') == std::string::npos || !isdigit(part[0]) ? 0 : part.find('.') + 1);
    AtRGB col((float)p.c[0], (float)p.c[1], (float)p.c[2]); if (c.has("gain." + part)) col *= c.rgb("gain." + part); for (float* v : {&col.r, &col.g, &col.b}) *v = std::min(*v, .92f);
    if (p.kind == 'l') {                                 // leaves pass some light through
        AtNode* m = nd("standard_surface", "m_" + part); AtNode* b = times("c_" + part, mottled("n_" + part, col, .80, 1.25, 1.6, 2), by_piece(part, 1 - p.vary, 1 + p.vary)); setf(m, "base", .85); AiNodeLink(b, S("base_color"), m); setf(m, "specular", c.num("leaf.shine", .7)); setf(m, "specular_roughness", c.num("leaf.rough", .36)); setf(m, "specular_IOR", 1.5);
        setb(m, "thin_walled", true); setf(m, "subsurface", c.num("leaf.through", .30)); setc(m, "subsurface_color", AtRGB(std::min(.9f, col.r * 1.9f), std::min(.9f, col.g * 2.1f), col.b * .7f)); return m;
    }
    if (bare == "curtain" || bare == "shade") {          // thin cloth: some of the sun comes through each fold
        AtNode* m = nd("standard_surface", "m_" + part); AtNode* folds = mottled("n_" + part, col, bare == "curtain" ? .70 : .95, bare == "curtain" ? 1.14 : 1.03, 14, bare == "curtain" ? 2 : 3); if (bare == "curtain") AiNodeSetVec(folds, S("scale"), 21.f, .9f, 21.f); AtNode* b = times("c_" + part, folds, by_piece(part, 1 - p.vary, 1 + p.vary)); setf(m, "base", .95); AiNodeLink(b, S("base_color"), m); setf(m, "specular", 0); setb(m, "thin_walled", true); setf(m, "subsurface", c.num("cloth.through", .14)); AiNodeLink(b, S("subsurface_color"), m); return m;
    }
    AtNode* m = nd("openpbr_surface", "m_" + part);
    if (p.kind == 'g') {                                 // old window glass: thin, clear and not quite flat
        setf(m, "base_weight", 0); setf(m, "transmission_weight", 1); setf(m, "specular_ior", 1.52); setf(m, "specular_roughness", 0); setb(m, "geometry_thin_walled", true); setc(m, "transmission_color", AtRGB(.93f, .96f, .95f));
        AtNode* n = mottled("n_glass", AtRGB(1, 1, 1), 0, 1, 1.5, 2); AtNode* b = nd("bump3d", "b_glass"); AiNodeLink(n, S("bump_map"), b); setf(b, "bump_height", c.num("glass.wave", .006)); setf(b, "epsilon", .01); AiNodeLink(b, S("geometry_normal"), m); return m;
    }
    if (bare.rfind("city", 0) == 0 || bare == "hill") {        // far away: painted point by point, and paled by the air in between
        const double air = bare == "city0" ? .05 : bare == "city1" ? .13 : bare == "city2" ? .20 : .80; const AtRGB haze = c.has("haze") ? c.rgb("haze") : AtRGB(.14f, .21f, .30f); setf(m, "base_weight", (1 - air) * (bare == "city0" ? .86 : bare == "city1" ? .89 : 1)); setf(m, "specular_weight", 0); setf(m, "emission_luminance", 1000 * air); setc(m, "emission_color", haze);
        if (bare == "hill") { setc(m, "base_color", AtRGB(0, 0, 0)); setf(m, "emission_luminance", 1000); setc(m, "emission_color", c.has("hill") ? c.rgb("hill") : AtRGB(.095f, .108f, .130f)); } else { AtNode* u = nd("user_data_rgb", "u_" + part); sets(u, "attribute", "tint"); AiNodeLink(u, S("base_color"), m); } return m;
    }
    if (bare == "leadglass") { AtNode* u = nd("user_data_rgb", "u_lead"); sets(u, "attribute", "tint"); AiNodeLink(u, S("base_color"), m); setf(m, "specular_roughness", .12); return m; }
    if (p.kind == 'm') { AiNodeLink(times("c_" + part, mottled("n_" + part, col, .82, 1.12, 9, 3), dirt ? dirt : by_piece(part, 1, 1)), S("base_color"), m); setf(m, "base_metalness", c.num("gilt.metal", .75)); setf(m, "specular_roughness", c.num("gilt.rough", .34)); return m; }
    if (bare == "bark") {                                // fig bark: smooth and grey, in blotches, with fine bands across and a few dark scars
        AtNode* blot = mottled("n_bark", col, .70, 1.18, 4.5, 4), *band = mottled("n_bands", AtRGB(1, 1, 1), .88, 1.08, 1, 3), *scar = mottled("n_scars", AtRGB(1, 1, 1), .62, 1.10, 13, 2); AiNodeSetVec(band, S("scale"), 7.f, 62.f, 7.f); AiNodeLink(times("c_bark", times("v_bark", blot, band), scar), S("base_color"), m);
        AtNode* h = mottled("n_barkbump", AtRGB(1, 1, 1), 0, 1, 1, 3), *b = nd("bump3d", "b_bark"); AiNodeSetVec(h, S("scale"), 16.f, 95.f, 16.f); AiNodeLink(h, S("bump_map"), b); setf(b, "bump_height", c.num("bark.bump", .006)); setf(b, "epsilon", .002); AiNodeLink(b, S("geometry_normal"), m); setf(m, "specular_roughness", .62); setf(m, "specular_weight", .4); return m;
    }
    if (p.kind == 'r') { AiNodeLink(times("c_" + part, mottled("n_" + part, col, .72, 1.28, 38, 3), by_piece(part, 1 - 1.9 * p.vary, 1 + 1.9 * p.vary)), S("base_color"), m); setf(m, "specular_roughness", .62); setf(m, "specular_weight", .55); return m; }
    AtNode* b = times("v_" + part, bare == "stone" || bare == "step" ? mottled("n_" + part, col, .45, 1.45, 120, 2) : mottled("n_" + part, col, .945, 1.05, 1.3, 4), by_piece(part, 1 - p.vary, 1 + p.vary));
    if (part == "4.trim" || part == "4.body" || part == "4.pent" || part == "4.panel") {       // this house was waiting for its painters: flakes gone down to the grey wood
        auto cut = [&](const std::string& n, double scale, int oct, double lo, double hi) { AtNode* a = mottled(n + "_n", AtRGB(1, 1, 1), 0, 1, scale, oct); AtNode* r = nd("range", n); AiNodeLink(a, S("input"), r); setf(r, "input_min", lo); setf(r, "input_max", hi); setf(r, "output_min", 0); setf(r, "output_max", 1); setb(r, "smoothstep", true); return r; };
        AtNode* flake = cut("pb_" + part, 1, 5, c.num("peel.size", .565), c.num("peel.size", .565) + .045), *grain = nullptr; { AtNode* q = nd("noise", "pb_" + part + "_long"); seti(q, "octaves", 5); AiNodeSetVec(q, S("scale"), 5.5f, 21.f, 5.5f); setc(q, "color1", AtRGB(0, 0, 0)); setc(q, "color2", AtRGB(1, 1, 1)); setf(q, "distortion", .6); AiNodeLink(q, S("input"), flake); grain = mottled("pw_" + part, AtRGB(.47f, .42f, .36f), .62, 1.15, 40, 3); }      // paint lifts in strips along the boards, down to weathered wood
        AtNode* where = times("peel_" + part, cut("pa_" + part, 1.7, 2, c.num("peel.where", .60) + (part == "4.body" ? .04 : 0), c.num("peel.where", .60) + .14), flake); AtNode* x = nd("mix_rgba", "px_" + part); AiNodeLink(where, S("mix"), x); AiNodeLink(b, S("input1"), x); AiNodeLink(grain, S("input2"), x); b = x;
    } if (bare != "dark" && bare != "core" && bare != "grass" && bare != "road" && bare.rfind("grove", 0) != 0) { AtNode* st = mottled("s_" + part, AtRGB(1, 1, 1), shabby ? .86 : .955, 1.035, 1, 4); AiNodeSetVec(st, S("scale"), 5.f, .8f, 5.f); b = times("w_" + part, b, st); }
    if (dirt && bare != "dark" && bare != "core" && bare != "grass" && bare != "road") b = times("c_" + part, b, dirt); AiNodeLink(b, S("base_color"), m);
    const bool cloth = bare == "curtain" || bare == "shade", flat = cloth || bare == "wall" || bare == "park" || bare == "bark" || bare == "grass" || bare == "road" || bare == "concrete" || bare == "pavement" || bare == "step" || bare == "stone" || bare == "core" || bare.rfind("grove", 0) == 0; setf(m, "specular_roughness", flat ? .8 : c.num("paint.rough", .36)); setf(m, "specular_weight", flat ? .3 : 1); if (bare == "button" || bare == "fan") { setf(m, "base_metalness", .25); setf(m, "specular_roughness", .42); }
    return m;
}

// ------------------------------------------------------------------ sun and sky, camera, settings
static void lights(const Cfg& c) {
    const std::vector<double> s = c.row("sun");             // azimuth (from straight on, towards the left), elevation, r, g, b, width in degrees
    const double az = s.at(0) * AI_PI / 180, el = s.at(1) * AI_PI / 180; AtNode* l = nd("distant_light", "sun"); const AtVector d = up(std::sin(az) * std::cos(el), std::cos(az) * std::cos(el), -std::sin(el));
    AiNodeSetVec(l, S("direction"), d.x, d.y, d.z); setc(l, "color", AtRGB((float)s.at(2), (float)s.at(3), (float)s.at(4))); setf(l, "intensity", 1); setf(l, "angle", s.size() > 5 ? s[5] : .53); sets(l, "aov", "sun"); seti(l, "samples", (int)c.num("light_samples", 1));
    AtNode* im = nd("image", "sky_image"); sets(im, "filename", c.str("sky.image")); sets(im, "color_space", "linear"); setc(im, "multiply", c.has("sky.gain") ? c.rgb("sky.gain") : AtRGB(1, 1, 1)); AtNode* k = nd("skydome_light", "sky"); AiNodeLink(im, S("color"), k); AiNodeSetStr(k, S("format"), S("latlong")); seti(k, "resolution", 1024); sets(k, "aov", "sky"); seti(k, "samples", (int)c.num("light_samples", 1)); setf(k, "camera", c.has("backdrop.image") ? 0 : 1);
    if (c.has("backdrop.image")) {                           // what the camera sees of the sky is its own picture, and lights nothing
        AtNode* b = nd("image", "backdrop_image"); sets(b, "filename", c.str("backdrop.image")); sets(b, "color_space", "linear"); AtNode* q = nd("skydome_light", "backdrop"); AiNodeLink(b, S("color"), q); AiNodeSetStr(q, S("format"), S("latlong")); setf(q, "camera", 1); for (const char* r : {"transmission", "diffuse", "specular", "sss", "indirect", "volume"}) setf(q, r, 0); sets(q, "aov", "backdrop");
    }
}
static void camera(const Cfg& c, AtNode* o) {
    const std::string view = c.str("view", "A"); const std::vector<double> v = c.row("camera." + view); AtNode* cam = nd("persp_camera", "cam"); double W, H, f; AtMatrix m;
    if (v.size() >= 15) { W = v[0]; H = v[1]; f = v[2]; const AtVector fwd = up(v, 9); m = frame(up(v, 6), up(v, 12), fwd * -1.f, up(v, 3)); }        // solved from a photograph: size, focal length in pixels, position, right, forward, up
    else { W = v.at(7); H = v.at(8); const AtVector eye = up(v, 0), z = normalize(eye - up(v, 3)), x = normalize(cross(AtVector(0, 1, 0), z)); f = W / 2 / std::tan(v.at(6) * AI_PI / 360); m = frame(x, cross(z, x), z, eye); }                // eye, target, horizontal angle, size
    AiNodeSetMatrix(cam, S("matrix"), m); setf(cam, "fov", 2 * std::atan(W / 2 / f) * 180 / AI_PI); setf(cam, "near_clip", .1); setf(cam, "far_clip", 10000); AiNodeSetPtr(o, S("camera"), cam);
    const double k = c.num("scale", .25); const int w = (int)std::lround(W * k), h = (int)std::lround(H * k); seti(o, "xres", w); seti(o, "yres", h);
    std::string crop = c.str("crop", c.has("crop." + view) ? c.str("crop." + view).c_str() : ""); if (!crop.empty()) { const std::vector<double> r = Cfg::numbers(crop); seti(o, "region_min_x", int(r.at(0) * k)); seti(o, "region_min_y", int(r.at(1) * k)); seti(o, "region_max_x", int(r.at(2) * k) - 1); seti(o, "region_max_y", int(r.at(3) * k) - 1); }   // in the photograph's pixels
}
static void settings(const Cfg& c, AtNode* o, const std::string& out) {
    seti(o, "AA_samples", (int)c.num("aa", 4)); seti(o, "AA_seed", (int)c.num("seed", 1)); seti(o, "GI_diffuse_depth", (int)c.num("diffuse_depth", 4)); seti(o, "GI_specular_depth", 3); seti(o, "GI_transmission_depth", 6); seti(o, "GI_total_depth", 10); seti(o, "threads", (int)c.num("threads", 8));
    for (auto& p : c.kv) if (p.first.rfind("options.", 0) == 0) seti(o, p.first.substr(8).c_str(), std::atoi(p.second.c_str()));
    setf(o, "low_light_threshold", .001); setb(o, "texture_auto_generate_tx", false); setb(o, "texture_use_existing_tx", false); if (c.has("clamp")) { setf(o, "AA_sample_clamp", c.num("clamp")); setb(o, "AA_sample_clamp_affects_aovs", false); }
    AtNode* soft = nd("box_filter", "soft"); nd("closest_filter", "closest"); std::vector<std::string> lines;      // each pixel keeps to its own samples, which the denoiser needs
    auto file = [&](const char* name, const std::string& path, bool half) { AtNode* d = nd("driver_exr", name); sets(d, "filename", path); setb(d, "half_precision", half); setb(d, "tiled", false); AiNodeSetArray(d, S("compression"), AiArray(1, 1, AI_TYPE_STRING, AtString("zip"))); };
    file("beauty", out + ".exr", true); lines.push_back("RGBA RGBA soft beauty");
    if (c.num("groups", 0)) { file("groups", out + "_groups.exr", true); lines.push_back("RGBA_sun RGBA soft groups"); lines.push_back("RGBA_sky RGBA soft groups"); }
    if (c.num("aovs", 0)) { file("aux", out + "_aux.exr", true); lines.push_back("diffuse_albedo RGB soft aux"); lines.push_back("N VECTOR soft aux"); lines.push_back("Z FLOAT soft aux"); file("ids", out + "_id.exr", false); lines.push_back("ID UINT closest ids"); }
    AtArray* a = AiArrayAllocate((uint32_t)lines.size(), 1, AI_TYPE_STRING); for (uint32_t i = 0; i < lines.size(); i++) AiArraySetStr(a, i, AtString(lines[i].c_str())); AiNodeSetArray(o, S("outputs"), a);
}

int main(int argc, char** argv) {
    Cfg c; for (int i = 1; i < argc; i++) { const std::string a = argv[i]; if (a.size() > 4 && a.substr(a.size() - 4) == ".cfg" && a.find('=') == std::string::npos) c.load(a); else c.set(a); }
    if (argc < 2) { std::printf("usage: ladies scene.cfg [key=value ...]\n"); return 1; }
    const std::string out = c.str("out", "out/ladies"); if (std::filesystem::path(out).has_parent_path()) std::filesystem::create_directories(std::filesystem::path(out).parent_path());
    AiBegin(AI_SESSION_BATCH); AiMsgSetConsoleFlags(nullptr, AI_LOG_WARNINGS | AI_LOG_ERRORS); AiMsgSetLogFileName((out + ".log").c_str()); AiMsgSetLogFileFlags(nullptr, AI_LOG_INFO | AI_LOG_WARNINGS | AI_LOG_ERRORS | AI_LOG_STATS | AI_LOG_PROGRESS | AI_LOG_TIMESTAMP | AI_LOG_MEMORY);
    Timer build; AtNode* options = AiUniverseGetOptions(nullptr); size_t tris = 0; int parts = 0;
    { kit::Kit k; kit::build(k, c.kv); if (c.num("settled", 1) > 0) kit::settle(k, "data/settle.bin"); std::ofstream names(out + "_parts.txt"); unsigned id = 1; for (auto& p : k.parts) { if (p.second.I.empty()) continue; AtNode* s = mesh(p.first, p.second, material(c, p.first), id); if (p.first == "glass") AiNodeSetByte(s, S("visibility"), (uint8_t)(AI_RAY_ALL & ~(AI_RAY_SHADOW | AI_RAY_DIFFUSE_REFLECT | AI_RAY_DIFFUSE_TRANSMIT))); tris += p.second.I.size() / 3; parts++; names << id++ << " " << p.first << "\n"; } }
    lights(c); camera(c, options); settings(c, options, out);
    if (c.num("ass", 0)) AiSceneWrite(nullptr, (out + ".ass").c_str(), nullptr); if (c.num("usd", 0)) AiSceneWrite(nullptr, (out + ".usdc").c_str(), nullptr); const double build_s = build.s();
    Timer render; AtRenderSession* rs = AiRenderSession(nullptr, AI_SESSION_BATCH); const AtRenderErrorCode err = c.num("render", 1) ? AiRender(rs, AI_RENDER_MODE_CAMERA) : AI_SUCCESS; const double render_s = render.s(); AiRenderSessionDestroy(rs);
    std::printf("ladies: %s, %.1f million triangles in %d parts, build %.1fs, render %.1fs, peak %.2f GB -> %s.exr\n", err == AI_SUCCESS ? "ok" : "failed", tris / 1e6, parts, build_s, render_s, peakGB(), out.c_str()); AiEnd(); return err == AI_SUCCESS ? 0 : 2;
}
