// myriad/core.h -- small, dependency-free helpers shared by the host app and the procedurals.
#pragma once
#include <ai.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace my {

inline AtString S(const char* s) { return AtString(s); }

// ------------------------------------------------------------------ scalars and vectors
inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
inline float mix(float a, float b, float t) { return a + (b - a) * t; }
inline float smoothstep(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0.f, 1.f); return t * t * (3 - 2 * t); }
inline float dot(const AtVector& a, const AtVector& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AtVector cross(const AtVector& a, const AtVector& b) { return AtVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
inline float length(const AtVector& a) { return std::sqrt(dot(a, a)); }
inline AtVector normalize(const AtVector& a) { float l = length(a); return l > 0 ? a * (1.0f / l) : AtVector(0, 1, 0); }

// ------------------------------------------------------------------ random numbers
struct Rng {  // PCG32
    uint64_t s, inc;
    explicit Rng(uint64_t seed, uint64_t seq = 1) : s(0), inc((seq << 1u) | 1u) { next(); s += seed; next(); }
    uint32_t next() {
        uint64_t o = s;
        s = o * 6364136223846793005ULL + inc;
        uint32_t x = uint32_t(((o >> 18u) ^ o) >> 27u), r = uint32_t(o >> 59u);
        return (x >> r) | (x << ((32u - r) & 31u));
    }
    float uni() { return (next() >> 8) * (1.0f / 16777216.0f); }
    float range(float a, float b) { return a + (b - a) * uni(); }
    float gauss() { float u = std::max(uni(), 1e-7f), v = uni(); return std::sqrt(-2 * std::log(u)) * std::cos(6.2831853f * v); }
};

inline uint32_t hash(uint32_t x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }
inline uint32_t hash(int a, int b, uint32_t s) { return hash(uint32_t(a) * 0x8da6b343U ^ hash(uint32_t(b) * 0xd8163841U ^ s)); }
inline uint32_t hash(int a, int b, int c, uint32_t s) { return hash(uint32_t(a) * 0x8da6b343U ^ hash(uint32_t(b) * 0xd8163841U ^ hash(uint32_t(c) * 0xcb1ab31fU ^ s))); }
inline float h01(uint32_t h) { return (h >> 8) * (1.0f / 16777216.0f); }

// Number of events of a Poisson process with mean lam.
inline int poisson(Rng& r, float lam) {
    if (lam <= 0) return 0;
    if (lam < 30) { float L = std::exp(-lam), p = 1; int k = 0; do { k++; p *= r.uni(); } while (p > L); return k - 1; }
    return std::max(0, (int)std::lround(lam + std::sqrt(lam) * r.gauss()));
}

// Radius drawn from a power law n(r) ~ r^-alpha on [a, b].
inline float power_law(float u, float a, float b, float alpha) {
    float k = 1 - alpha, ak = std::pow(a, k), bk = std::pow(b, k);
    return std::pow(ak + u * (bk - ak), 1 / k);
}

// ------------------------------------------------------------------ gradient noise
inline float fade(float t) { return t * t * t * (t * (t * 6 - 15) + 10); }
inline float grad2(uint32_t h, float x, float y) {
    switch (h & 7) {
        case 0: return x + y;  case 1: return -x + y; case 2: return x - y; case 3: return -x - y;
        case 4: return x;      case 5: return -x;     case 6: return y;     default: return -y;
    }
}
inline float noise2(float x, float y, uint32_t seed) {
    float fx0 = std::floor(x), fy0 = std::floor(y);
    int ix = (int)fx0, iy = (int)fy0;
    float fx = x - fx0, fy = y - fy0, u = fade(fx), v = fade(fy);
    float a = grad2(hash(ix, iy, seed), fx, fy), b = grad2(hash(ix + 1, iy, seed), fx - 1, fy);
    float c = grad2(hash(ix, iy + 1, seed), fx, fy - 1), d = grad2(hash(ix + 1, iy + 1, seed), fx - 1, fy - 1);
    return mix(mix(a, b, u), mix(c, d, u), v);
}
inline float grad3(uint32_t h, float x, float y, float z) {
    switch (h % 12) {
        case 0: return x + y;  case 1: return -x + y;  case 2: return x - y;  case 3: return -x - y;
        case 4: return x + z;  case 5: return -x + z;  case 6: return x - z;  case 7: return -x - z;
        case 8: return y + z;  case 9: return -y + z;  case 10: return y - z; default: return -y - z;
    }
}
inline float noise3(float x, float y, float z, uint32_t seed) {
    float x0 = std::floor(x), y0 = std::floor(y), z0 = std::floor(z);
    int ix = (int)x0, iy = (int)y0, iz = (int)z0;
    float fx = x - x0, fy = y - y0, fz = z - z0, u = fade(fx), v = fade(fy), w = fade(fz);
    auto g = [&](int dx, int dy, int dz) { return grad3(hash(ix + dx, iy + dy, iz + dz, seed), fx - dx, fy - dy, fz - dz); };
    return mix(mix(mix(g(0, 0, 0), g(1, 0, 0), u), mix(g(0, 1, 0), g(1, 1, 0), u), v),
               mix(mix(g(0, 0, 1), g(1, 0, 1), u), mix(g(0, 1, 1), g(1, 1, 1), u), v), w);
}
inline float fbm2(float x, float y, int oct, uint32_t seed) {
    float s = 0, a = 1, n = 0;
    for (int i = 0; i < oct; i++) { s += a * noise2(x, y, seed + 1013u * i); n += a; a *= 0.5f; x *= 2.03f; y *= 2.03f; }
    return s / n;
}
inline float ridged2(float x, float y, int oct, uint32_t seed) {
    float s = 0, a = 1, n = 0, w = 1;
    for (int i = 0; i < oct; i++) {
        float r = 1 - std::fabs(noise2(x, y, seed + 7919u * i));
        r = r * r * w;
        w = std::min(1.0f, 2 * r);
        s += a * r; n += a; a *= 0.5f; x *= 2.07f; y *= 2.07f;
    }
    return s / n;
}
inline float fbm3(float x, float y, float z, int oct, uint32_t seed) {
    float s = 0, a = 1, n = 0;
    for (int i = 0; i < oct; i++) { s += a * noise3(x, y, z, seed + 1013u * i); n += a; a *= 0.5f; x *= 2.03f; y *= 2.03f; z *= 2.03f; }
    return s / n;
}

// ------------------------------------------------------------------ matrices
// Arnold matrices act on row vectors (p' = p M); the translation is the last row.
inline AtMatrix frame(const AtVector& X, const AtVector& Y, const AtVector& Z, const AtVector& T) {
    AtMatrix m;
    const AtVector r[4] = {X, Y, Z, T};
    for (int i = 0; i < 4; i++) { m.data[i][0] = r[i].x; m.data[i][1] = r[i].y; m.data[i][2] = r[i].z; m.data[i][3] = i == 3 ? 1.0f : 0.0f; }
    return m;
}
// Local +Y along `up`, turned by `yaw` about it, scaled by s, placed at T.
inline AtMatrix placed(const AtVector& up, float yaw, const AtVector& s, const AtVector& T) {
    AtVector u = normalize(up);
    AtVector ref = std::fabs(u.x) < 0.9f ? AtVector(1, 0, 0) : AtVector(0, 0, 1);
    AtVector a = normalize(cross(ref, u)), b = cross(u, a);
    float c = std::cos(yaw), sn = std::sin(yaw);
    AtVector X = a * c + b * sn;
    AtVector Z = cross(X, u);
    return frame(X * s.x, u * s.y, Z * s.z, T);
}

// ------------------------------------------------------------------ Arnold conveniences
template <class T> inline AtArray* to_array(uint8_t type, const std::vector<T>& v) { return AiArrayConvert((uint32_t)v.size(), 1, type, v.data()); }
inline AtArray* node_array(const std::vector<AtNode*>& v) { return AiArrayConvert((uint32_t)v.size(), 1, AI_TYPE_NODE, v.data()); }
inline AtArray* bytes(size_t n, uint8_t value) {
    AtArray* a = AiArrayAllocate((uint32_t)n, 1, AI_TYPE_BYTE);
    uint8_t* p = (uint8_t*)AiArrayMap(a);
    std::fill(p, p + n, value);
    AiArrayUnmap(a);
    return a;
}
inline void set_shader(AtNode* shape, AtNode* shader) { if (shader) AiNodeSetArray(shape, S("shader"), AiArrayConvert(1, 1, AI_TYPE_NODE, &shader)); }

// Linear Rec.709 to ACEScg (Bradford), for colours written as sRGB-linear values.
inline AtRGB acescg(float r, float g, float b) {
    return AtRGB(0.613097f * r + 0.339523f * g + 0.047379f * b,
                 0.070194f * r + 0.916354f * g + 0.013452f * b,
                 0.020616f * r + 0.109570f * g + 0.869815f * b);
}

struct Timer {
    std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
    double s() const { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); }
};

}  // namespace my
