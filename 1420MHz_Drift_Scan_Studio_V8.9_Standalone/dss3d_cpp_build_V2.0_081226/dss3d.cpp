// =============================================================================
//  dss3d V2.0 (081226) - fast 3-D renderer for 1420MHz Drift Scan Studio
//  Copyright (c) 2026 Andrew Thornett (astronomy.me.uk)
//  Licensed under the GNU General Public License version 3.  BETA - no warranty.
//
//  Plain C interface, loaded from Python with ctypes (no Python headers needed).
//  Software rasteriser: z-buffer, Gouraud colour, simple lighting, multi-threaded
//  by horizontal bands of the image.
//
//  Two parts:
//   1. dss3d_render  - the Drift Scan tab's surface / wireframe / lines / points
//      view of a grid (same interface as V1.4).  V2.0: a grid cell that covers
//      less than a pixel is drawn as one pixel; triangles are filled with
//      incremental edge functions (several times faster than V1.4).
//   2. ezr3d_*       - Graph3D Plotter's fast view while the plot is rotated or
//      zoomed: points, line segments and triangles of any shape, projected with
//      the 4x4 matrix matplotlib itself uses, so the picture matches matplotlib's.
//
//  Build (Linux):    g++ -O3 -std=c++17 -shared -fPIC -pthread -o libdss3d.so dss3d.cpp
//  Build (Windows):  g++ -O3 -std=c++17 -shared -static -s -o dss3d.dll dss3d.cpp      (MSYS2 / MinGW)
//                    cl /O2 /MT /EHsc /std:c++17 /LD dss3d.cpp /Fe:dss3d.dll          (Visual C++)
//                    python -m ziglang c++ -target x86_64-windows-gnu -O2 -std=c++17 -shared -s -o dss3d.dll dss3d.cpp
// =============================================================================
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
#include <thread>
#include <algorithm>

#ifdef _WIN32
#define DSS_API extern "C" __declspec(dllexport)
#else
#define DSS_API extern "C" __attribute__((visibility("default")))
#endif

static const int DSS3D_VERSION = 200;   // 2.0

// ----------------------------------------------------------------- colour maps (as V1.4)
struct RGB { float r, g, b; };

static RGB lerp_table(const float (*t)[3], int n, float v) {
    if (!(v >= 0.f)) v = 0.f;
    if (v > 1.f) v = 1.f;
    float p = v * (n - 1);
    int i = (int)p;
    if (i >= n - 1) return {t[n - 1][0], t[n - 1][1], t[n - 1][2]};
    float f = p - i;
    return {t[i][0] + f * (t[i + 1][0] - t[i][0]),
            t[i][1] + f * (t[i + 1][1] - t[i][1]),
            t[i][2] + f * (t[i + 1][2] - t[i][2])};
}

static const float VIRIDIS[][3] = {{0.267f,0.005f,0.329f},{0.283f,0.141f,0.458f},{0.254f,0.265f,0.530f},
    {0.207f,0.372f,0.553f},{0.164f,0.471f,0.558f},{0.128f,0.567f,0.551f},{0.135f,0.659f,0.518f},
    {0.267f,0.749f,0.441f},{0.478f,0.821f,0.318f},{0.741f,0.873f,0.150f},{0.993f,0.906f,0.144f}};
static const float PLASMA[][3] = {{0.050f,0.030f,0.528f},{0.255f,0.014f,0.615f},{0.417f,0.001f,0.658f},
    {0.562f,0.051f,0.642f},{0.692f,0.165f,0.565f},{0.798f,0.280f,0.470f},{0.881f,0.392f,0.383f},
    {0.949f,0.517f,0.295f},{0.988f,0.652f,0.211f},{0.988f,0.808f,0.145f},{0.940f,0.975f,0.131f}};
static const float INFERNO[][3] = {{0.001f,0.000f,0.014f},{0.087f,0.045f,0.225f},{0.258f,0.039f,0.406f},
    {0.416f,0.090f,0.433f},{0.578f,0.148f,0.404f},{0.735f,0.216f,0.330f},{0.865f,0.317f,0.226f},
    {0.955f,0.459f,0.102f},{0.988f,0.645f,0.040f},{0.964f,0.843f,0.273f},{0.988f,0.998f,0.645f}};
static const float TURBO[][3] = {{0.190f,0.072f,0.232f},{0.276f,0.348f,0.797f},{0.246f,0.600f,0.993f},
    {0.094f,0.832f,0.867f},{0.267f,0.966f,0.547f},{0.643f,0.990f,0.234f},{0.902f,0.848f,0.214f},
    {0.996f,0.611f,0.143f},{0.910f,0.338f,0.051f},{0.701f,0.124f,0.012f},{0.480f,0.016f,0.011f}};
static const float COOLWARM[][3] = {{0.230f,0.299f,0.754f},{0.400f,0.520f,0.920f},{0.600f,0.700f,0.990f},
    {0.780f,0.840f,0.960f},{0.887f,0.865f,0.851f},{0.960f,0.770f,0.680f},{0.960f,0.600f,0.480f},
    {0.880f,0.400f,0.310f},{0.706f,0.016f,0.150f}};

static RGB cmap_rgb(int cmap, float v) {
    if (!(v >= 0.f)) v = 0.f;
    if (v > 1.f) v = 1.f;
    switch (cmap) {
    case 1: return lerp_table(VIRIDIS, 11, v);
    case 2: return lerp_table(PLASMA, 11, v);
    case 3: return lerp_table(INFERNO, 11, v);
    case 4: return lerp_table(TURBO, 11, v);
    case 5: return lerp_table(COOLWARM, 9, v);
    case 6: return {v, v, v};
    default: {                                   // jet
        auto c = [](float x) { return std::min(1.f, std::max(0.f, x)); };
        return {c(1.5f - std::fabs(4.f * v - 3.f)), c(1.5f - std::fabs(4.f * v - 2.f)),
                c(1.5f - std::fabs(4.f * v - 1.f))};
    }
    }
}

DSS_API int dss3d_version(void) { return DSS3D_VERSION; }

DSS_API void dss3d_colormap(int cmap, int n, unsigned char* rgb) {
    for (int i = 0; i < n; ++i) {
        RGB c = cmap_rgb(cmap, n > 1 ? (float)i / (n - 1) : 0.f);
        rgb[3 * i] = (unsigned char)(c.r * 255.f + 0.5f);
        rgb[3 * i + 1] = (unsigned char)(c.g * 255.f + 0.5f);
        rgb[3 * i + 2] = (unsigned char)(c.b * 255.f + 0.5f);
    }
}

// ----------------------------------------------------------------- raster target
struct Frame {
    int w, h;
    uint32_t* px;    // 0xAARRGGBB (QImage::Format_ARGB32)
    float* zb;       // smaller = nearer
};

static inline uint32_t pack(float r, float g, float b) {
    auto q = [](float v) -> uint32_t {
        int i = (int)(v * 255.f + 0.5f);
        return (uint32_t)(i < 0 ? 0 : (i > 255 ? 255 : i));
    };
    return 0xFF000000u | (q(r) << 16) | (q(g) << 8) | q(b);
}

static inline uint32_t shade_argb(uint32_t c, float s) {
    if (s >= 0.999f) return c | 0xFF000000u;
    uint32_t r = (uint32_t)(((c >> 16) & 255) * s), g = (uint32_t)(((c >> 8) & 255) * s), b = (uint32_t)((c & 255) * s);
    return 0xFF000000u | (r << 16) | (g << 8) | b;
}

static inline void put(Frame& f, int x, int y, float d, uint32_t c) {
    size_t i = (size_t)y * f.w + x;
    if (d < f.zb[i]) {
        f.zb[i] = d;
        f.px[i] = c;
    }
}

// screen vertex: position, depth and colour (0..255 floats for interpolation)
struct SV { float x, y, d, r, g, b; };

// triangle with Gouraud colour, restricted to image rows [y0, y1); shade multiplies the colour
static void tri(Frame& f, const SV& a, const SV& b, const SV& c, float shade, int y0, int y1) {
    float minx = std::min(a.x, std::min(b.x, c.x)), maxx = std::max(a.x, std::max(b.x, c.x));
    float miny = std::min(a.y, std::min(b.y, c.y)), maxy = std::max(a.y, std::max(b.y, c.y));
    if (maxx < 0.f || maxy < (float)y0 || minx >= (float)f.w || miny >= (float)y1) return;
    if (maxx - minx < 1.f && maxy - miny < 1.f) {          // smaller than a pixel: the 1 to 4 pixels it touches
        float d = std::min(a.d, std::min(b.d, c.d));
        uint32_t col = pack((a.r + b.r + c.r) * shade * (1.f / 765.f), (a.g + b.g + c.g) * shade * (1.f / 765.f),
                            (a.b + b.b + c.b) * shade * (1.f / 765.f));
        int xa = (int)std::floor(minx), xb = (int)std::floor(maxx), ya = (int)std::floor(miny), yb = (int)std::floor(maxy);
        for (int y = std::max(ya, y0); y <= std::min(yb, y1 - 1); ++y)
            for (int x = std::max(xa, 0); x <= std::min(xb, f.w - 1); ++x) put(f, x, y, d, col);
        return;
    }
    int ix0 = std::max(0, (int)std::floor(minx)), ix1 = std::min(f.w - 1, (int)std::ceil(maxx));
    int iy0 = std::max(y0, (int)std::floor(miny)), iy1 = std::min(y1 - 1, (int)std::ceil(maxy));
    if (ix0 > ix1 || iy0 > iy1) return;
    // weights of b and c, linear in the pixel position relative to a (no large constant terms: exact enough
    // that neighbouring triangles leave no gaps)
    float bx = b.x - a.x, by = b.y - a.y, cx = c.x - a.x, cy = c.y - a.y;
    float area = bx * cy - by * cx;
    if (std::fabs(area) < 1e-9f) return;
    float inv = 1.f / area;
    float A1 = cy * inv, B1 = -cx * inv;          // w1 (b) = A1 * px + B1 * py
    float A2 = -by * inv, B2 = bx * inv;          // w2 (c) = A2 * px + B2 * py
    const float k = shade * (1.f / 255.f);
    const float eps = -1e-4f;
    for (int y = iy0; y <= iy1; ++y) {
        float py = y + 0.5f - a.y;
        float px0 = ix0 + 0.5f - a.x;
        float w1 = A1 * px0 + B1 * py, w2 = A2 * px0 + B2 * py;
        size_t row = (size_t)y * f.w;
        bool inside = false;
        for (int x = ix0; x <= ix1; ++x, w1 += A1, w2 += A2) {
            float w0 = 1.f - w1 - w2;
            if (w0 < eps || w1 < eps || w2 < eps) {
                if (inside) break;                             // left the triangle on this row
                continue;
            }
            inside = true;
            float d = w0 * a.d + w1 * b.d + w2 * c.d;
            size_t i = row + x;
            if (d < f.zb[i]) {
                f.zb[i] = d;
                f.px[i] = pack((w0 * a.r + w1 * b.r + w2 * c.r) * k, (w0 * a.g + w1 * b.g + w2 * c.g) * k,
                               (w0 * a.b + w1 * b.b + w2 * c.b) * k);
            }
        }
    }
}

// line with depth, restricted to rows [ylo, yhi); thick = width in pixels
static void line(Frame& f, float x0, float y0, float d0, float x1, float y1, float d1, uint32_t c,
                 int ylo, int yhi, int thick = 1) {
    if ((y0 < ylo - thick && y1 < ylo - thick) || (y0 >= yhi + thick && y1 >= yhi + thick)) return;
    if ((x0 < -thick && x1 < -thick) || (x0 >= f.w + thick && x1 >= f.w + thick)) return;
    float dx = x1 - x0, dy = y1 - y0;
    int n = (int)std::ceil(std::max(std::fabs(dx), std::fabs(dy)));
    if (n > 20000) return;                                   // far off screen
    if (n < 1) n = 1;
    float inv = 1.f / n;
    int h = thick / 2;
    for (int i = 0; i <= n; ++i) {
        float t = i * inv;
        int x = (int)(x0 + t * dx), y = (int)(y0 + t * dy);
        float d = d0 + t * (d1 - d0);
        for (int oy = -h; oy < thick - h; ++oy) {
            int yy = y + oy;
            if (yy < ylo || yy >= yhi) continue;
            for (int ox = -h; ox < thick - h; ++ox) {
                int xx = x + ox;
                if (xx >= 0 && xx < f.w) put(f, xx, yy, d, c);
            }
        }
    }
}

static unsigned threads() {
    unsigned n = std::thread::hardware_concurrency();
    return std::max(1u, std::min(32u, n ? n : 1u));
}

template <class F>
static void par(int n, F fn) {
    unsigned nth = threads();
    if (n < 64 || nth == 1) { fn(0, n); return; }
    std::vector<std::thread> th;
    int chunk = (n + (int)nth - 1) / (int)nth;
    for (unsigned t = 0; t < nth; ++t) {
        int a = (int)t * chunk, b = std::min(n, a + chunk);
        if (a >= b) break;
        th.emplace_back([=, &fn] { fn(a, b); });
    }
    for (auto& t : th) t.join();
}

static void clear(Frame& f, uint32_t bg, std::vector<float>& zbuf) {
    size_t n = (size_t)f.w * f.h;
    zbuf.assign(n, 1e30f);
    f.zb = zbuf.data();
    uint32_t c = 0xFF000000u | (bg & 0xFFFFFFu);
    for (size_t i = 0; i < n; ++i) f.px[i] = c;
}

// ----------------------------------------------------------------- 1. the Drift Scan grid view
struct Cam {
    float ca, sa, ce, se, cx, cy, sc;
    inline void proj(float x, float y, float z, float& sx, float& sy, float& d) const {
        float xr = x * ca - y * sa;
        float yr = x * sa + y * ca;
        float up = z * ce + yr * se;
        d = yr * ce - z * se;
        sx = cx + sc * xr;
        sy = cy - sc * up;
    }
};

struct GV { float x, y, d, r, g, b; bool ok; };

// z: nrows x ncols (row-major), NaN allowed.  xs[ncols], ys[nrows] axis values.
// style 0 surface, 1 wireframe, 2 stacked lines, 3 points.  bg = 0xRRGGBB.
// axis_out (out, 26 floats): 8 cube corners (sx,sy) [corner i: x=bit0, y=bit1, z=bit2], then the box half height.
DSS_API int dss3d_render(const float* z, int nrows, int ncols, const float* xs, const float* ys,
                         float zmin, float zmax, float elev, float azim, float zoom,
                         int style, int cmap, int stride, uint32_t bg,
                         int width, int height, unsigned char* bgra, float* axis_out) {
    if (!z || nrows < 1 || ncols < 1 || width < 8 || height < 8 || !bgra) return -1;
    if (stride < 1) stride = 1;
    const float PI = 3.14159265358979f;
    const float ZS = 0.65f;
    Cam cam;
    cam.ca = std::cos(azim * PI / 180.f);
    cam.sa = std::sin(azim * PI / 180.f);
    cam.ce = std::cos(elev * PI / 180.f);
    cam.se = std::sin(elev * PI / 180.f);
    cam.cx = width * 0.5f;
    cam.cy = height * 0.52f;
    cam.sc = std::min(width, height) * 0.30f * (zoom > 0.05f ? zoom : 1.f);

    float xa = xs ? xs[0] : 0.f, xb = xs ? xs[ncols - 1] : (float)(ncols - 1);
    float ya = ys ? ys[0] : 0.f, yb = ys ? ys[nrows - 1] : (float)(nrows - 1);
    if (xa == xb) xb = xa + 1.f;
    if (ya == yb) yb = ya + 1.f;
    if (!(zmax > zmin)) zmax = zmin + 1.f;

    std::vector<int> ci;
    for (int c = 0; c < ncols; c += stride) ci.push_back(c);
    if (ci.back() != ncols - 1) ci.push_back(ncols - 1);
    const int nc = (int)ci.size();
    std::vector<GV> vs((size_t)nrows * nc);

    par(nrows, [&](int r0, int r1) {
        for (int r = r0; r < r1; ++r) {
            float yv = ys ? ys[r] : (float)r;
            float yn = (yv - ya) / (yb - ya) * 2.f - 1.f;
            float rowfrac = nrows > 1 ? (float)r / (nrows - 1) : 0.f;
            for (int k = 0; k < nc; ++k) {
                int c = ci[k];
                float xv = xs ? xs[c] : (float)c;
                float xn = (xv - xa) / (xb - xa) * 2.f - 1.f;
                float zv = z[(size_t)r * ncols + c];
                GV& v = vs[(size_t)r * nc + k];
                v.ok = std::isfinite(zv);
                if (!v.ok) continue;
                float t = (zv - zmin) / (zmax - zmin);
                t = std::min(1.f, std::max(0.f, t));
                float zn = (t * 2.f - 1.f) * ZS;
                cam.proj(xn, yn, zn, v.x, v.y, v.d);
                RGB col = cmap_rgb(cmap, style == 2 ? rowfrac : t);
                v.r = col.r * 255.f; v.g = col.g * 255.f; v.b = col.b * 255.f;
            }
        }
    });

    Frame f{width, height, (uint32_t*)bgra, nullptr};
    std::vector<float> zbuf;
    clear(f, bg, zbuf);

    float cs[8][3];
    for (int i = 0; i < 8; ++i) {
        float X = (i & 1) ? 1.f : -1.f, Y = (i & 2) ? 1.f : -1.f, Z = (i & 4) ? ZS : -ZS;
        cam.proj(X, Y, Z, cs[i][0], cs[i][1], cs[i][2]);
        if (axis_out) { axis_out[2 * i] = cs[i][0]; axis_out[2 * i + 1] = cs[i][1]; }
    }
    if (axis_out) { axis_out[16] = ZS; axis_out[17] = 0.f; }
    static const int E[12][2] = {{0,1},{2,3},{4,5},{6,7},{0,2},{1,3},{4,6},{5,7},{0,4},{1,5},{2,6},{3,7}};
    const float lx = -0.35f, ly = 0.55f, lz = 0.76f;            // light, view space

    par(height, [&](int y0, int y1) {
        uint32_t grid = pack(0.80f, 0.80f, 0.80f), edge = pack(0.45f, 0.45f, 0.45f);
        for (int k = 0; k <= 8; ++k) {
            float u = -1.f + 2.f * k / 8.f;
            float ax, ay, ad, bx, by, bd;
            cam.proj(u, -1.f, -ZS, ax, ay, ad); cam.proj(u, 1.f, -ZS, bx, by, bd);
            line(f, ax, ay, ad + 0.02f, bx, by, bd + 0.02f, grid, y0, y1);
            cam.proj(-1.f, u, -ZS, ax, ay, ad); cam.proj(1.f, u, -ZS, bx, by, bd);
            line(f, ax, ay, ad + 0.02f, bx, by, bd + 0.02f, grid, y0, y1);
        }
        for (auto& e : E) {
            const float* a = cs[e[0]];
            const float* b = cs[e[1]];
            line(f, a[0], a[1], a[2] + 0.01f, b[0], b[1], b[2] + 0.01f, edge, y0, y1);
        }
        auto argb = [](const GV& v, float s) { return pack(v.r * s / 255.f, v.g * s / 255.f, v.b * s / 255.f); };
        if (style == 0) {
            for (int r = 0; r + 1 < nrows; ++r) {
                const GV* p = &vs[(size_t)r * nc];
                const GV* q = &vs[(size_t)(r + 1) * nc];
                for (int k = 0; k + 1 < nc; ++k) {
                    const GV &a = p[k], &b = p[k + 1], &c = q[k], &d = q[k + 1];
                    if (!(a.ok && b.ok && c.ok && d.ok)) continue;
                    float mn = std::min(std::min(a.y, b.y), std::min(c.y, d.y));
                    float mx = std::max(std::max(a.y, b.y), std::max(c.y, d.y));
                    if (mx < y0 - 1 || mn > y1 + 1) continue;
                    float ux = b.x - a.x, uy = -(b.y - a.y), uz = -(b.d - a.d) * cam.sc;
                    float vx = c.x - a.x, vy = -(c.y - a.y), vz = -(c.d - a.d) * cam.sc;
                    float nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
                    float nl = std::sqrt(nx * nx + ny * ny + nz * nz);
                    float sh = nl > 0 ? 0.55f + 0.45f * std::fabs((nx * lx + ny * ly + nz * lz) / nl) : 1.f;
                    float minx = std::min(std::min(a.x, b.x), std::min(c.x, d.x));
                    float maxx = std::max(std::max(a.x, b.x), std::max(c.x, d.x));
                    if (maxx - minx < 1.f && mx - mn < 1.f) {        // the whole cell is smaller than a pixel
                        float dd = std::min(std::min(a.d, b.d), std::min(c.d, d.d));
                        float s = sh * (1.f / 1020.f);
                        uint32_t col = pack((a.r + b.r + c.r + d.r) * s, (a.g + b.g + c.g + d.g) * s,
                                            (a.b + b.b + c.b + d.b) * s);
                        int xa = (int)std::floor(minx), xb = (int)std::floor(maxx);
                        int ya = (int)std::floor(mn), yb = (int)std::floor(mx);
                        for (int y = std::max(ya, y0); y <= std::min(yb, y1 - 1); ++y)
                            for (int x = std::max(xa, 0); x <= std::min(xb, f.w - 1); ++x) put(f, x, y, dd, col);
                        continue;
                    }
                    SV A{a.x, a.y, a.d, a.r, a.g, a.b}, B{b.x, b.y, b.d, b.r, b.g, b.b};
                    SV C{c.x, c.y, c.d, c.r, c.g, c.b}, D{d.x, d.y, d.d, d.r, d.g, d.b};
                    tri(f, A, B, C, sh, y0, y1);
                    tri(f, B, D, C, sh, y0, y1);
                }
            }
        } else if (style == 1) {
            for (int r = 0; r < nrows; ++r)
                for (int k = 0; k + 1 < nc; ++k) {
                    const GV &a = vs[(size_t)r * nc + k], &b = vs[(size_t)r * nc + k + 1];
                    if (a.ok && b.ok) line(f, a.x, a.y, a.d, b.x, b.y, b.d, argb(a, .8f), y0, y1);
                }
            int cstep = std::max(1, nc / 64);
            for (int k = 0; k < nc; k += cstep)
                for (int r = 0; r + 1 < nrows; ++r) {
                    const GV &a = vs[(size_t)r * nc + k], &b = vs[(size_t)(r + 1) * nc + k];
                    if (a.ok && b.ok) line(f, a.x, a.y, a.d, b.x, b.y, b.d, argb(a, .8f), y0, y1);
                }
        } else if (style == 2) {
            for (int r = 0; r < nrows; ++r)
                for (int k = 0; k + 1 < nc; ++k) {
                    const GV &a = vs[(size_t)r * nc + k], &b = vs[(size_t)r * nc + k + 1];
                    if (a.ok && b.ok) line(f, a.x, a.y, a.d, b.x, b.y, b.d, argb(a, 1.f), y0, y1);
                }
        } else {
            for (size_t i = 0; i < vs.size(); ++i) {
                const GV& a = vs[i];
                if (!a.ok || a.y < y0 - 2 || a.y >= y1 + 1) continue;
                int x = (int)a.x, y = (int)a.y;
                uint32_t c = argb(a, 1.f);
                for (int oy = 0; oy < 2; ++oy)
                    for (int ox = 0; ox < 2; ++ox) {
                        int xx = x + ox, yy = y + oy;
                        if (xx >= 0 && xx < f.w && yy >= y0 && yy < y1) put(f, xx, yy, a.d, c);
                    }
            }
        }
    });
    return 0;
}

// ----------------------------------------------------------------- 2. Graph3D fast view (ezr3d)
// Coordinates are given already scaled to 0..1 on each axis (Python does this in double precision);
// ezr3d_draw gets the 4x4 matrix from those to matplotlib's projected coordinates, and the 2x3 affine
// from projected coordinates to image pixels (y down).  depth = projected z (bigger = farther).
struct Batch { size_t start, count; float size; int kind; };      // kind: points 0 square, 1 ball, 2 round; tris: shade

struct Scene {
    std::vector<float> pxyz; std::vector<uint32_t> pc; std::vector<Batch> pb;
    std::vector<float> sxyz; std::vector<uint32_t> sc; std::vector<Batch> sb;
    std::vector<float> txyz; std::vector<uint32_t> tc; std::vector<Batch> tb;
};

DSS_API void* ezr3d_new(void) { return new Scene(); }
DSS_API void ezr3d_free(void* h) { delete (Scene*)h; }
DSS_API void ezr3d_clear(void* h) {
    Scene* s = (Scene*)h;
    if (s) *s = Scene();
}

// colours 0xAARRGGBB; an alpha below 40 (of 255) is not drawn
DSS_API int ezr3d_add_points(void* h, int n, const float* xyz, const uint32_t* argb, float size_px, int disc) {
    Scene* s = (Scene*)h;
    if (!s || n <= 0 || !xyz || !argb) return -1;
    s->pb.push_back({s->pc.size(), (size_t)n, size_px, disc});
    s->pxyz.insert(s->pxyz.end(), xyz, xyz + 3 * (size_t)n);
    s->pc.insert(s->pc.end(), argb, argb + n);
    return 0;
}

DSS_API int ezr3d_add_segments(void* h, int n, const float* xyz6, const uint32_t* argb, float width_px) {
    Scene* s = (Scene*)h;
    if (!s || n <= 0 || !xyz6 || !argb) return -1;
    s->sb.push_back({s->sc.size(), (size_t)n, width_px, 0});
    s->sxyz.insert(s->sxyz.end(), xyz6, xyz6 + 6 * (size_t)n);
    s->sc.insert(s->sc.end(), argb, argb + n);
    return 0;
}

DSS_API int ezr3d_add_triangles(void* h, int n, const float* xyz9, const uint32_t* argb3, int shade) {
    Scene* s = (Scene*)h;
    if (!s || n <= 0 || !xyz9 || !argb3) return -1;
    s->tb.push_back({s->tc.size() / 3, (size_t)n, 0.f, shade});
    s->txyz.insert(s->txyz.end(), xyz9, xyz9 + 9 * (size_t)n);
    s->tc.insert(s->tc.end(), argb3, argb3 + 3 * (size_t)n);
    return 0;
}

// a rows x cols grid of vertices (xyz, NaN = missing) with a colour per vertex, as triangles
DSS_API int ezr3d_add_grid(void* h, int rows, int cols, const float* xyz, const uint32_t* argb, int shade) {
    Scene* s = (Scene*)h;
    if (!s || rows < 2 || cols < 2 || !xyz || !argb) return -1;
    std::vector<float> t;
    std::vector<uint32_t> c;
    t.reserve((size_t)(rows - 1) * (cols - 1) * 18);
    c.reserve((size_t)(rows - 1) * (cols - 1) * 6);
    auto ok = [&](size_t i) {
        return std::isfinite(xyz[3 * i]) && std::isfinite(xyz[3 * i + 1]) && std::isfinite(xyz[3 * i + 2]) &&
               ((argb[i] >> 24) & 255) >= 40;
    };
    auto add = [&](size_t i0, size_t i1, size_t i2) {
        for (size_t i : {i0, i1, i2}) {
            t.insert(t.end(), xyz + 3 * i, xyz + 3 * i + 3);
            c.push_back(argb[i]);
        }
    };
    for (int r = 0; r + 1 < rows; ++r)
        for (int k = 0; k + 1 < cols; ++k) {
            size_t a = (size_t)r * cols + k, b = a + 1, cc = a + cols, d = cc + 1;
            bool oa = ok(a), ob = ok(b), oc = ok(cc), od = ok(d);
            if (oa && ob && oc) add(a, b, cc);
            if (ob && od && oc) add(b, d, cc);
            if (!ob && oa && oc && od) add(a, d, cc);
            if (!oc && oa && ob && od) add(a, b, d);
        }
    if (t.empty()) return 0;
    return ezr3d_add_triangles(h, (int)(t.size() / 9), t.data(), c.data(), shade);
}

struct P2 { float x, y, d; bool ok; };

static inline P2 project(const double* M, const double* A, const float* v) {
    double x = v[0], y = v[1], z = v[2];
    double w = M[12] * x + M[13] * y + M[14] * z + M[15];
    P2 p{0, 0, 0, false};
    if (!(std::isfinite(x) && std::isfinite(y) && std::isfinite(z)) || std::fabs(w) < 1e-12) return p;
    double X = (M[0] * x + M[1] * y + M[2] * z + M[3]) / w;
    double Y = (M[4] * x + M[5] * y + M[6] * z + M[7]) / w;
    double Z = (M[8] * x + M[9] * y + M[10] * z + M[11]) / w;
    p.x = (float)(A[0] * X + A[1] * Y + A[2]);
    p.y = (float)(A[3] * X + A[4] * Y + A[5]);
    p.d = (float)Z;
    p.ok = std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.d) && std::fabs(p.x) < 1e7f && std::fabs(p.y) < 1e7f;
    return p;
}

// M: 16 doubles, row-major; A: 6 doubles (px = A0 X + A1 Y + A2, py = A3 X + A4 Y + A5); depth_sign +1 or -1
DSS_API int ezr3d_draw(void* h, const double* M, const double* A, double depth_sign, int width, int height,
                       uint32_t bg, unsigned char* bgra) {
    Scene* s = (Scene*)h;
    if (!s || !M || !A || width < 8 || height < 8 || !bgra) return -1;
    Frame f{width, height, (uint32_t*)bgra, nullptr};
    std::vector<float> zbuf;
    clear(f, bg, zbuf);
    float ds = depth_sign < 0 ? -1.f : 1.f;
    // project every vertex once (in parallel)
    std::vector<P2> pp(s->pc.size()), sp(s->sc.size() * 2), tp(s->tc.size());
    par((int)pp.size(), [&](int a, int b) { for (int i = a; i < b; ++i) { pp[i] = project(M, A, &s->pxyz[3 * (size_t)i]); pp[i].d *= ds; } });
    par((int)sp.size(), [&](int a, int b) { for (int i = a; i < b; ++i) { sp[i] = project(M, A, &s->sxyz[3 * (size_t)i]); sp[i].d *= ds; } });
    par((int)tp.size(), [&](int a, int b) { for (int i = a; i < b; ++i) { tp[i] = project(M, A, &s->txyz[3 * (size_t)i]); tp[i].d *= ds; } });
    // depth range, for the screen-space normals of the shading
    float dmin = 1e30f, dmax = -1e30f;
    for (auto& p : tp) if (p.ok) { dmin = std::min(dmin, p.d); dmax = std::max(dmax, p.d); }
    float dscale = (dmax > dmin) ? (float)std::min(width, height) * 0.5f / (dmax - dmin) : 1.f;
    const float lx = -0.35f, ly = 0.55f, lz = 0.76f;
    par(height, [&](int y0, int y1) {
        for (const Batch& b : s->tb)
            for (size_t i = b.start; i < b.start + b.count; ++i) {
                const P2 &p0 = tp[3 * i], &p1 = tp[3 * i + 1], &p2 = tp[3 * i + 2];
                if (!(p0.ok && p1.ok && p2.ok)) continue;
                float mn = std::min(p0.y, std::min(p1.y, p2.y)), mx = std::max(p0.y, std::max(p1.y, p2.y));
                if (mx < y0 - 1 || mn > y1 + 1) continue;
                uint32_t c0 = s->tc[3 * i], c1 = s->tc[3 * i + 1], c2 = s->tc[3 * i + 2];
                if (((c0 >> 24) & 255) < 40) continue;
                float sh = 1.f;
                if (b.kind) {
                    float ux = p1.x - p0.x, uy = -(p1.y - p0.y), uz = -(p1.d - p0.d) * dscale;
                    float vx = p2.x - p0.x, vy = -(p2.y - p0.y), vz = -(p2.d - p0.d) * dscale;
                    float nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
                    float nl = std::sqrt(nx * nx + ny * ny + nz * nz);
                    if (nl > 0) sh = 0.55f + 0.45f * std::fabs((nx * lx + ny * ly + nz * lz) / nl);
                }
                auto sv = [](const P2& p, uint32_t c) {
                    return SV{p.x, p.y, p.d, (float)((c >> 16) & 255), (float)((c >> 8) & 255), (float)(c & 255)};
                };
                tri(f, sv(p0, c0), sv(p1, c1), sv(p2, c2), sh, y0, y1);
            }
        for (const Batch& b : s->sb) {
            int wpx = std::max(1, (int)(b.size + 0.5f));
            for (size_t i = b.start; i < b.start + b.count; ++i) {
                const P2 &a = sp[2 * i], &c = sp[2 * i + 1];
                uint32_t col = s->sc[i];
                if (!(a.ok && c.ok) || ((col >> 24) & 255) < 40) continue;
                line(f, a.x, a.y, a.d, c.x, c.y, c.d, col | 0xFF000000u, y0, y1, wpx);
            }
        }
        for (const Batch& b : s->pb) {
            float r = std::max(0.5f, b.size * 0.5f);
            int ir = (int)std::ceil(r);
            float r2 = r * r;
            for (size_t i = b.start; i < b.start + b.count; ++i) {
                const P2& p = pp[i];
                uint32_t col = s->pc[i];
                if (!p.ok || ((col >> 24) & 255) < 40) continue;
                if (p.y + ir < y0 || p.y - ir >= y1) continue;
                int cx = (int)std::floor(p.x), cy = (int)std::floor(p.y);
                col |= 0xFF000000u;
                if (ir <= 1 && r < 1.f) {
                    if (cx >= 0 && cx < f.w && cy >= y0 && cy < y1) put(f, cx, cy, p.d, col);
                    continue;
                }
                for (int oy = -ir; oy <= ir; ++oy) {
                    int yy = cy + oy;
                    if (yy < y0 || yy >= y1) continue;
                    for (int ox = -ir; ox <= ir; ++ox) {
                        int xx = cx + ox;
                        if (xx < 0 || xx >= f.w) continue;
                        float q = (float)(ox * ox + oy * oy);
                        if (b.kind == 1) {                            // ball: a disc, darker towards its edge
                            if (q > r2) continue;
                            float e = 1.f - 0.45f * q / r2;
                            put(f, xx, yy, p.d - 1e-6f * (r2 - q), shade_argb(col, e));
                        } else if (b.kind == 2) {                     // round point
                            if (q > r2 + 0.25f) continue;
                            put(f, xx, yy, p.d, col);
                        } else {
                            if (std::abs(ox) * 2 > b.size + 0.5f || std::abs(oy) * 2 > b.size + 0.5f) continue;
                            put(f, xx, yy, p.d, col);
                        }
                    }
                }
            }
        }
    });
    return 0;
}

DSS_API int ezr3d_counts(void* h, int* out3) {
    Scene* s = (Scene*)h;
    if (!s || !out3) return -1;
    out3[0] = (int)s->pc.size();
    out3[1] = (int)s->sc.size();
    out3[2] = (int)(s->tc.size() / 3);
    return 0;
}
