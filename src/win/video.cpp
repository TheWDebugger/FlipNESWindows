#include "video.h"
#include <algorithm>
#include <cmath>
#include <cstring>

FlipSettings FN;
static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
void FlipSettings::clean() { bri = clampi(bri, -100, 100); con = clampi(con, -100, 100); col = clampi(col, 0, 160); hue = clampi(hue, -180, 180); str = clampi(str, 0, 100); pat = clampi(pat, 0, 3); }

const FilterDef FILTERS[] = {
    {"none", "None", 0, -1, false}, {"flip", "Flipnote (dithered)", 1, -1, false}, {"flipSolid", "Flipnote (solid)", 2, -1, false}, {"flip3d", "Flipnote 3D", 3, -1, false},
    {"scan", "CRT scanlines", 0, 1, false}, {"grille", "CRT aperture grille", 0, 2, false}, {"crt", "CRT composite (colour bleed + scanlines)", 8, 1, false},
    {"ntsc", "NTSC colour bleed", 8, -1, false}, {"lcd", "LCD grid", 0, 3, false}, {"gb", "Game Boy", 7, 4, false}, {"vb", "Virtual Boy", 6, -1, false},
    {"grey", "Greyscale", 4, -1, false}, {"sepia", "Sepia", 5, -1, false}, {"soft", "Soft (sharp bilinear)", 0, -1, true},
};
int filterCount() { return (int)(sizeof FILTERS / sizeof FILTERS[0]); }
int filterIndex(const char* id) { for (int i = 0; i < filterCount(); i++) if (!strcmp(FILTERS[i].id, id)) return i; return 0; }

static std::vector<int> bayerM(int n) {
    std::vector<int> m = {0}; static const int T[4] = {0, 2, 3, 1};
    for (int q = 1; q < n; q *= 2) { int w = q * 2; std::vector<int> N(w * w); for (int y = 0; y < w; y++) for (int x = 0; x < w; x++) N[y * w + x] = m[(y % q) * q + x % q] * 4 + T[(y >= q ? 2 : 0) + (x >= q ? 1 : 0)]; m = N; }
    return m;
}
static uint32_t abgr(uint32_t rgb) { return 0xFF000000u | (rgb & 255) << 16 | (rgb >> 8 & 255) << 8 | (rgb >> 16 & 255); }
static void flipnote(const uint32_t* a, uint32_t* o, bool dither, bool v3) {
    FN.clean();
    const uint32_t K = abgr(FN.k), P = abgr(FN.paper), IR = abgr(FN.r), IB = abgr(FN.b), IG = abgr(FN.g), IY = abgr(FN.y);
    double cf = std::pow(2.0, FN.con / 50.0), bo = FN.bri / 200.0; int thr = FN.col, hs = FN.hue;
    std::vector<int> m; int n; if (FN.pat == 0) { n = 2; m = bayerM(2); } else if (FN.pat == 2) { n = 8; m = bayerM(8); } else if (FN.pat == 3) { n = 2; m = {0, 3, 3, 0}; } else { n = 4; m = bayerM(4); }
    int nn = n * n; double str = FN.str / 100.0; std::vector<float> tt(nn); for (int i = 0; i < nn; i++) tt[i] = (float)(.5 + ((m[i] + .5) / nn - .5) * str);
    for (int y = 0; y < 240; y++) for (int x = 0; x < 256; x++) {
        int i = y * 256 + x; uint32_t p = a[i]; int r = p & 255, g = p >> 8 & 255, b = p >> 16 & 255, mx = std::max(r, std::max(g, b)), mn = std::min(r, std::min(g, b)), d = mx - mn;
        double ink = std::min(1.0, (1 - (.299 * r + .587 * g + .114 * b) / 255) * 1.1); uint32_t c = K;
        if (d > thr) {
            double h = (mx == r ? std::fmod((double)(g - b) / d + 6, 6) : mx == g ? (double)(b - r) / d + 2 : (double)(r - g) / d + 4) * 60 + hs; h = std::fmod(std::fmod(h, 360) + 360, 360);
            if (v3) { c = (h >= 300 || h < 28) ? IR : h < 75 ? IY : h < 165 ? IG : IB; ink = std::max(ink, (double)d / mx * .8); }
            else c = (h < 90 || h >= 282) ? IR : IB;
        }
        ink = (ink - .5) * cf + .5 - bo;
        o[i] = ink > (dither ? tt[(y & (n - 1)) * n + (x & (n - 1))] : .5) ? c : P;
    }
}
static double lum(int r, int g, int b) { return .299 * r + .587 * g + .114 * b; }
static void ntscBlur(const uint32_t* a, uint32_t* o) {
    auto cl = [](double v) { return v < 0 ? 0u : v > 255 ? 255u : (uint32_t)v; };
    float nY[256], nI[256], nQ[256], pI[257], pQ[257];
    for (int y = 0; y < 240; y++) {
        int r0 = y * 256; pI[0] = pQ[0] = 0;
        for (int x = 0; x < 256; x++) { uint32_t p = a[r0 + x]; int r = p & 255, g = p >> 8 & 255, b = p >> 16 & 255; nY[x] = (float)(.299 * r + .587 * g + .114 * b); nI[x] = (float)(.596 * r - .274 * g - .322 * b); nQ[x] = (float)(.211 * r - .523 * g + .312 * b); pI[x + 1] = pI[x] + nI[x]; pQ[x + 1] = pQ[x] + nQ[x]; }
        for (int x = 0; x < 256; x++) {
            int l = x > 0 ? x - 1 : 0, h = x < 255 ? x + 1 : 255; double Y = nY[l] * .25 + nY[x] * .5 + nY[h] * .25; int lo = x > 3 ? x - 3 : 0, hi = x < 252 ? x + 3 : 255, n = hi - lo + 1; double I = (pI[hi + 1] - pI[lo]) / n, Q = (pQ[hi + 1] - pQ[lo]) / n;
            o[r0 + x] = 0xFF000000u | cl(Y - 1.106 * I + 1.703 * Q) << 16 | cl(Y - .272 * I - .647 * Q) << 8 | cl(Y + .956 * I + .621 * Q);
        }
    }
}
static void stage1(int kind, const uint32_t* a, uint32_t* o) {
    static const uint32_t GBC[4] = {0xFF0F380F, 0xFF306230, 0xFF0FAC8B, 0xFF0FBC9B};
    switch (kind) {
        case 1: flipnote(a, o, true, false); break;
        case 2: flipnote(a, o, false, false); break;
        case 3: flipnote(a, o, FN.d3, true); break;
        case 4: for (int i = 0; i < 61440; i++) { uint32_t p = a[i]; uint32_t v = (uint32_t)lum(p & 255, p >> 8 & 255, p >> 16 & 255); o[i] = 0xFF000000u | v << 16 | v << 8 | v; } break;
        case 5: for (int i = 0; i < 61440; i++) { uint32_t p = a[i]; double r = p & 255, g = p >> 8 & 255, b = p >> 16 & 255, R = std::min(255.0, .393 * r + .769 * g + .189 * b), G = std::min(255.0, .349 * r + .686 * g + .168 * b), B = std::min(255.0, .272 * r + .534 * g + .131 * b); o[i] = 0xFF000000u | (uint32_t)B << 16 | (uint32_t)G << 8 | (uint32_t)R; } break;
        case 6: for (int i = 0; i < 61440; i++) { uint32_t p = a[i]; double L = lum(p & 255, p >> 8 & 255, p >> 16 & 255) / 255; uint32_t v = (uint32_t)std::min(255.0, std::pow(L, .8) * 255 * 1.1); o[i] = 0xFF000000u | v; } break;
        case 7: for (int i = 0; i < 61440; i++) { uint32_t p = a[i]; double L = lum(p & 255, p >> 8 & 255, p >> 16 & 255) / 255; o[i] = GBC[L < .2 ? 0 : L < .45 ? 1 : L < .72 ? 2 : 3]; } break;
        case 8: ntscBlur(a, o); break;
        default: memcpy(o, a, 61440 * 4);
    }
}
void videoStage1(const uint32_t* fb, int filter, std::vector<uint32_t>& out) { out.resize(61440); stage1(FILTERS[filter].stage1, fb, out.data()); }

static const float* maskOf(int mode) {
    static float near_[27], scan[27], grille[27], lcd[27], lcdGb[27]; static bool init = false;
    if (!init) {
        init = true; for (int i = 0; i < 27; i++) near_[i] = 1;
        const float sm[3] = {.8f, 1.15f, .8f}; for (int dy = 0; dy < 3; dy++) for (int i = 0; i < 9; i++) scan[dy * 9 + i] = sm[dy];
        const float gm[3] = {.85f, 1.1f, .85f}; const float gc[3][3] = {{1.7f, .5f, .5f}, {.5f, 1.7f, .5f}, {.5f, .5f, 1.7f}};
        for (int dy = 0; dy < 3; dy++) for (int dx = 0; dx < 3; dx++) for (int c = 0; c < 3; c++) grille[(dy * 3 + dx) * 3 + c] = gc[dx][c] * gm[dy];
        for (int dy = 0; dy < 3; dy++) for (int dx = 0; dx < 3; dx++) for (int c = 0; c < 3; c++) { float v = (dy == 2 || dx == 2) ? .45f : 1; lcd[(dy * 3 + dx) * 3 + c] = v; v = (dy == 2 || dx == 2) ? .8f : 1; lcdGb[(dy * 3 + dx) * 3 + c] = v; }
    }
    switch (mode) { case 0: return near_; case 1: return scan; case 2: return grille; case 3: return lcd; default: return lcdGb; }
}
static inline uint32_t swapRB(uint32_t c) { return (c & 0xFF00FF00u) | (c & 255) << 16 | (c >> 16 & 255); }
void videoRender(const uint32_t* fb, int filter, int cL, int cT, int cR, int cB, VideoFrame& out) {
    const FilterDef& F = FILTERS[filter]; static std::vector<uint32_t> s1; std::vector<uint32_t> tmp; const uint32_t* s = fb;
    if (F.stage1) { s1.resize(61440); stage1(F.stage1, fb, s1.data()); s = s1.data(); }
    int cw = 256 - cL - cR, ch = 240 - cT - cB; out.soft = F.soft;
    if (F.mask >= 0) {
        const float* m = maskOf(F.mask); out.w = cw * 3; out.h = ch * 3; out.bgra.resize((size_t)out.w * out.h);
        for (int y = 0; y < ch; y++) for (int x = 0; x < cw; x++) {
            uint32_t p = s[(y + cT) * 256 + x + cL]; int r = p & 255, g = p >> 8 & 255, b = p >> 16 & 255;
            for (int dy = 0; dy < 3; dy++) { uint32_t* row = &out.bgra[(size_t)(y * 3 + dy) * out.w + x * 3]; for (int dx = 0; dx < 3; dx++) { int k = (dy * 3 + dx) * 3; float R = r * m[k], G = g * m[k + 1], B = b * m[k + 2]; row[dx] = 0xFF000000u | (B > 255 ? 255u : (uint32_t)B) << 16 | (G > 255 ? 255u : (uint32_t)G) << 8 | (R > 255 ? 255u : (uint32_t)R); } }
        }
        for (auto& c : out.bgra) c = swapRB(c);
    } else {
        out.w = cw; out.h = ch; out.bgra.resize((size_t)cw * ch);
        for (int y = 0; y < ch; y++) for (int x = 0; x < cw; x++) out.bgra[(size_t)y * cw + x] = swapRB(s[(y + cT) * 256 + x + cL]);
    }
}
void scaleBilinear(const uint32_t* src, int sw, int sh, uint32_t* dst, int dw, int dh, bool sharp) {
    double sx = (double)dw / sw, sy = (double)dh / sh, kx = sharp ? sx / std::max(1.0, std::floor(sx)) : 1, ky = sharp ? sy / std::max(1.0, std::floor(sy)) : 1;
    std::vector<int> x0(dw), x1(dw); std::vector<float> fx(dw);
    for (int x = 0; x < dw; x++) { double p = (x + .5) / sx, ip = std::floor(p), f = p - ip; f = sharp ? std::min(1.0, std::max(0.0, (f - .5) * kx + .5)) : f; if (!sharp) { p -= .5; ip = std::floor(p); f = p - ip; } int a = (int)ip; x0[x] = std::max(0, std::min(sw - 1, a)); x1[x] = std::max(0, std::min(sw - 1, a + 1)); fx[x] = (float)f; }
    for (int y = 0; y < dh; y++) {
        double p = (y + .5) / sy, ip = std::floor(p), f = p - ip; f = sharp ? std::min(1.0, std::max(0.0, (f - .5) * ky + .5)) : f; if (!sharp) { p -= .5; ip = std::floor(p); f = p - ip; }
        int a = (int)ip, y0 = std::max(0, std::min(sh - 1, a)), y1 = std::max(0, std::min(sh - 1, a + 1)); float fy = (float)f; const uint32_t *r0 = src + (size_t)y0 * sw, *r1 = src + (size_t)y1 * sw; uint32_t* d = dst + (size_t)y * dw;
        for (int x = 0; x < dw; x++) {
            uint32_t p00 = r0[x0[x]], p01 = r0[x1[x]], p10 = r1[x0[x]], p11 = r1[x1[x]]; float u = fx[x]; uint32_t o = 0xFF000000u;
            for (int sh_ = 0; sh_ < 24; sh_ += 8) { float t0 = (float)(p00 >> sh_ & 255) * (1 - u) + (float)(p01 >> sh_ & 255) * u, t1 = (float)(p10 >> sh_ & 255) * (1 - u) + (float)(p11 >> sh_ & 255) * u; o |= (uint32_t)(t0 * (1 - fy) + t1 * fy + .5f) << sh_; }
            d[x] = o;
        }
    }
}
