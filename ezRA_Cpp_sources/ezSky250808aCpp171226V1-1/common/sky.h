// sky.h - numerical helpers for the ezSky port:
//   Delaunay triangulation (port of the Delaunator sweep-hull algorithm, ISC licence, Mapbox),
//   scipy griddata(method='linear') onto an integer lattice, griddata(method='nearest') via a k-d tree,
//   scipy.ndimage.gaussian_filter (mode 'reflect', truncate 4).
#pragma once
#include "rt.h"

// ---------------------------------------------------------------- small sort helpers (no STL)
template <class LESS> static void introSortIdx(i64* a, i64 n, LESS less) {
    // heap sort: O(n log n), no recursion, deterministic
    auto sift = [&](i64 start, i64 end) {
        i64 root = start;
        while (2 * root + 1 < end) {
            i64 child = 2 * root + 1, sw = root;
            if (less(a[sw], a[child])) sw = child;
            if (child + 1 < end && less(a[sw], a[child + 1])) sw = child + 1;
            if (sw == root) return;
            i64 t = a[root]; a[root] = a[sw]; a[sw] = t; root = sw;
        }
    };
    for (i64 s = n / 2 - 1; s >= 0; s--) sift(s, n);
    for (i64 e = n - 1; e > 0; e--) { i64 t = a[0]; a[0] = a[e]; a[e] = t; sift(0, e); }
}

// ---------------------------------------------------------------- Delaunator
struct Delaunay {
    const double* c = nullptr; i64 n = 0;      // coords x0 y0 x1 y1 ...
    VI triangles, halfedges;
    VI hullPrev, hullNext, hullTri, hash, edgeStack;
    i64 hullStart = 0, hashSize = 0; double cx = 0, cy = 0;
    static constexpr i64 INV = -1;
    static double dist2(double ax, double ay, double bx, double by) { double dx = ax - bx, dy = ay - by; return dx * dx + dy * dy; }
    static double circumradius(double ax, double ay, double bx, double by, double cx_, double cy_) {
        double dx = bx - ax, dy = by - ay, ex = cx_ - ax, ey = cy_ - ay, bl = dx * dx + dy * dy, cl = ex * ex + ey * ey, d = dx * ey - dy * ex;
        double x = (ey * bl - dy * cl) * 0.5 / d, y = (dx * cl - ex * bl) * 0.5 / d;
        if (bl > 0 && cl > 0 && d != 0) return x * x + y * y; return 1.7976931348623157e308;
    }
    static bool orient(double px, double py, double qx, double qy, double rx, double ry) { return (qy - py) * (rx - qx) - (qx - px) * (ry - qy) < 0.0; }
    static bool inCircle(double ax, double ay, double bx, double by, double cx_, double cy_, double px, double py) {
        double dx = ax - px, dy = ay - py, ex = bx - px, ey = by - py, fx = cx_ - px, fy = cy_ - py;
        double ap = dx * dx + dy * dy, bp = ex * ex + ey * ey, cp = fx * fx + fy * fy;
        return (dx * (ey * cp - bp * fy) - dy * (ex * cp - bp * fx) + ap * (ex * fy - ey * fx)) < 0.0;
    }
    static double pseudoAngle(double dx, double dy) { double p = dx / (fabs(dx) + fabs(dy)); return (dy > 0.0 ? 3.0 - p : 1.0 + p) / 4.0; }
    i64 hashKey(double x, double y) const { double a = pseudoAngle(x - cx, y - cy); i64 k = (i64)floor(a * (double)hashSize); k %= hashSize; if (k < 0) k += hashSize; return k; }
    double X(i64 i) const { return c[2 * i]; }
    double Y(i64 i) const { return c[2 * i + 1]; }
    void link(i64 a, i64 b) {
        i64 s = halfedges.n; if (a == s) halfedges.push(b); else halfedges[a] = b;
        if (b != INV) { i64 s2 = halfedges.n; if (b == s2) halfedges.push(a); else halfedges[b] = a; }
    }
    i64 addTri(i64 i0, i64 i1, i64 i2, i64 a, i64 b, i64 c_) {
        i64 t = triangles.n; triangles.push(i0); triangles.push(i1); triangles.push(i2);
        link(t, a); link(t + 1, b); link(t + 2, c_); return t;
    }
    i64 legalize(i64 a) {
        i64 i = 0, ar = 0; edgeStack.n = 0;
        for (;;) {
            i64 b = halfedges[a]; i64 a0 = 3 * (a / 3); ar = a0 + (a + 2) % 3;
            if (b == INV) { if (i > 0) { i--; a = edgeStack[i]; continue; } break; }
            i64 b0 = 3 * (b / 3), al = a0 + (a + 1) % 3, bl = b0 + (b + 2) % 3;
            i64 p0 = triangles[ar], pr = triangles[a], pl = triangles[al], p1 = triangles[bl];
            if (inCircle(X(p0), Y(p0), X(pr), Y(pr), X(pl), Y(pl), X(p1), Y(p1))) {
                triangles[a] = p1; triangles[b] = p0;
                i64 hbl = halfedges[bl];
                if (hbl == INV) { i64 e = hullStart; do { if (hullTri[e] == bl) { hullTri[e] = a; break; } e = hullPrev[e]; } while (e != hullStart); }
                link(a, hbl); link(b, halfedges[ar]); link(ar, bl);
                i64 br = b0 + (b + 1) % 3;
                if (i < edgeStack.n) edgeStack[i] = br; else edgeStack.push(br);
                i++;
            } else { if (i > 0) { i--; a = edgeStack[i]; continue; } break; }
        }
        return ar;
    }
    bool build(const double* coords, i64 npts) {
        c = coords; n = npts; triangles = VI(); halfedges = VI(); if (n < 3) return false;
        double minX = 1e300, minY = 1e300, maxX = -1e300, maxY = -1e300;
        for (i64 i = 0; i < n; i++) { minX = rmin(minX, X(i)); minY = rmin(minY, Y(i)); maxX = rmax(maxX, X(i)); maxY = rmax(maxY, Y(i)); }
        double mcx = (minX + maxX) / 2, mcy = (minY + maxY) / 2, md = 1e300; i64 i0 = INV, i1 = INV, i2 = INV;
        for (i64 i = 0; i < n; i++) { double d = dist2(mcx, mcy, X(i), Y(i)); if (d < md) { i0 = i; md = d; } }
        md = 1e300;
        for (i64 i = 0; i < n; i++) { if (i == i0) continue; double d = dist2(X(i0), Y(i0), X(i), Y(i)); if (d < md && d > 0) { i1 = i; md = d; } }
        if (i1 == INV) return false;
        double mr = 1.7976931348623157e308;
        for (i64 i = 0; i < n; i++) { if (i == i0 || i == i1) continue; double r = circumradius(X(i0), Y(i0), X(i1), Y(i1), X(i), Y(i)); if (r < mr) { i2 = i; mr = r; } }
        if (!(mr < 1.7976931348623157e308)) return false;   // all points collinear
        if (orient(X(i0), Y(i0), X(i1), Y(i1), X(i2), Y(i2))) { i64 t = i1; i1 = i2; i2 = t; }
        {   // circumcenter
            double ax = X(i0), ay = Y(i0), dx = X(i1) - ax, dy = Y(i1) - ay, ex = X(i2) - ax, ey = Y(i2) - ay;
            double bl = dx * dx + dy * dy, cl = ex * ex + ey * ey, d = dx * ey - dy * ex;
            cx = ax + (ey * bl - dy * cl) * 0.5 / d; cy = ay + (dx * cl - ex * bl) * 0.5 / d;
        }
        VD dists(n); for (i64 i = 0; i < n; i++) dists[i] = dist2(X(i), Y(i), cx, cy);
        VI ids(n); for (i64 i = 0; i < n; i++) ids[i] = i;
        introSortIdx(ids.d, n, [&](i64 a, i64 b) {
            double d1 = dists[a] - dists[b]; if (d1 != 0) return d1 < 0;
            double d2 = X(a) - X(b); if (d2 != 0) return d2 < 0;
            return Y(a) - Y(b) < 0; });
        hashSize = (i64)ceil(sqrt((double)n)); hash = VI(hashSize, INV);
        hullPrev = VI(n, 0); hullNext = VI(n, 0); hullTri = VI(n, 0);
        hullStart = i0;
        hullNext[i0] = hullPrev[i2] = i1; hullNext[i1] = hullPrev[i0] = i2; hullNext[i2] = hullPrev[i1] = i0;
        hullTri[i0] = 0; hullTri[i1] = 1; hullTri[i2] = 2;
        hash[hashKey(X(i0), Y(i0))] = i0; hash[hashKey(X(i1), Y(i1))] = i1; hash[hashKey(X(i2), Y(i2))] = i2;
        triangles.reserve(rmax<i64>(2 * n - 5, 1) * 3); halfedges.reserve(rmax<i64>(2 * n - 5, 1) * 3);
        addTri(i0, i1, i2, INV, INV, INV);
        double xp = RT_NAN, yp = RT_NAN; const double EPS = 2.220446049250313e-16;
        auto same = [&](double x1, double y1, double x2, double y2) { return fabs(x1 - x2) <= EPS && fabs(y1 - y2) <= EPS; };
        for (i64 k = 0; k < n; k++) {
            i64 i = ids[k]; double x = X(i), y = Y(i);
            if (k > 0 && same(x, y, xp, yp)) continue;
            xp = x; yp = y;
            if (same(x, y, X(i0), Y(i0)) || same(x, y, X(i1), Y(i1)) || same(x, y, X(i2), Y(i2))) continue;
            i64 start = 0, key = hashKey(x, y);
            for (i64 j = 0; j < hashSize; j++) { start = hash[(key + j) % hashSize]; if (start != INV && start != hullNext[start]) break; }
            start = hullPrev[start]; i64 e = start, q;
            while (q = hullNext[e], !orient(x, y, X(e), Y(e), X(q), Y(q))) { e = q; if (e == start) { e = INV; break; } }
            if (e == INV) continue;
            i64 t = addTri(e, i, hullNext[e], INV, INV, hullTri[e]);
            hullTri[i] = legalize(t + 2); hullTri[e] = t;
            i64 nx = hullNext[e];
            while (q = hullNext[nx], orient(x, y, X(nx), Y(nx), X(q), Y(q))) {
                t = addTri(nx, i, q, hullTri[i], INV, hullTri[nx]);
                hullTri[i] = legalize(t + 2); hullNext[nx] = nx; nx = q;
            }
            if (e == start) {
                while (q = hullPrev[e], orient(x, y, X(q), Y(q), X(e), Y(e))) {
                    t = addTri(q, i, e, INV, hullTri[e], hullTri[q]);
                    legalize(t + 2); hullTri[q] = t; hullNext[e] = e; e = q;
                }
            }
            hullStart = hullPrev[i] = e; hullNext[e] = hullPrev[nx] = i; hullNext[i] = nx;
            hash[hashKey(x, y)] = i; hash[hashKey(X(e), Y(e))] = e;
        }
        return triangles.n > 0;
    }
};

// griddata(points, values, (xi, yi), method='linear') where the query points are the integer lattice
// gx0 .. gx0+nx-1  by  gy0 .. gy0+ny-1 ; result row-major [iy*nx + ix], NaN outside the convex hull.
static VD griddataLinearLattice(const VD& px, const VD& py, const VD& v, double gx0, double gy0, int nx, int ny) {
    VD out((i64)nx * ny, RT_NAN); i64 n = px.n; if (n < 3) return out;
    VD co(2 * n); for (i64 i = 0; i < n; i++) { co[2 * i] = px[i]; co[2 * i + 1] = py[i]; }
    Delaunay D; if (!D.build(co.d, n)) return out;
    for (i64 t = 0; t < D.triangles.n; t += 3) {
        i64 a = D.triangles[t], b = D.triangles[t + 1], c = D.triangles[t + 2];
        double ax = px[a], ay = py[a], bx = px[b], by = py[b], cx = px[c], cy = py[c];
        double area = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax); if (area == 0) continue;
        int x0 = (int)ceil(rmin(ax, rmin(bx, cx)) - gx0), x1 = (int)floor(rmax(ax, rmax(bx, cx)) - gx0);
        int y0 = (int)ceil(rmin(ay, rmin(by, cy)) - gy0), y1 = (int)floor(rmax(ay, rmax(by, cy)) - gy0);
        if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > nx - 1) x1 = nx - 1; if (y1 > ny - 1) y1 = ny - 1;
        for (int iy = y0; iy <= y1; iy++) {
            double qy = gy0 + iy;
            for (int ix = x0; ix <= x1; ix++) {
                double qx = gx0 + ix;
                double w0 = ((bx - qx) * (cy - qy) - (by - qy) * (cx - qx)) / area;
                double w1 = ((cx - qx) * (ay - qy) - (cy - qy) * (ax - qx)) / area;
                double w2 = ((ax - qx) * (by - qy) - (ay - qy) * (bx - qx)) / area;
                const double tol = -1e-12;
                if (w0 < tol || w1 < tol || w2 < tol) continue;
                double* o = &out[(i64)iy * nx + ix]; if (!isNan(*o)) continue;
                *o = w0 * v[a] + w1 * v[b] + w2 * v[c];
            }
        }
    }
    return out;
}

// ---------------------------------------------------------------- k-d tree for griddata(method='nearest')
struct KdTree {
    VD x, y; VI idx; Vec<char> axis;
    void build(const VD& px, const VD& py) {
        x = px; y = py; idx = VI(px.n); for (i64 i = 0; i < px.n; i++) idx[i] = i; axis = Vec<char>(px.n, 0);
        buildRec(0, px.n, 0);
    }
    void select(i64 lo, i64 hi, i64 k, int ax) {   // quickselect on idx[lo..hi) so idx[k] is the k-th smallest coordinate
        while (hi - lo > 1) {
            i64 mid = lo + (hi - lo) / 2; double pv = ax ? y[idx[mid]] : x[idx[mid]];
            i64 i = lo, j = hi - 1;
            while (i <= j) {
                while ((ax ? y[idx[i]] : x[idx[i]]) < pv) i++;
                while ((ax ? y[idx[j]] : x[idx[j]]) > pv) j--;
                if (i <= j) { i64 t = idx[i]; idx[i] = idx[j]; idx[j] = t; i++; j--; }
            }
            if (k <= j) hi = j + 1; else if (k >= i) lo = i; else return;
        }
    }
    void buildRec(i64 lo, i64 hi, int depth) {
        if (hi - lo <= 1) { if (hi - lo == 1) axis[lo] = 2; return; }
        double mnx = 1e300, mxx = -1e300, mny = 1e300, mxy = -1e300;
        for (i64 i = lo; i < hi; i++) { double a = x[idx[i]], b = y[idx[i]]; mnx = rmin(mnx, a); mxx = rmax(mxx, a); mny = rmin(mny, b); mxy = rmax(mxy, b); }
        int ax = (mxy - mny) > (mxx - mnx) ? 1 : 0; (void)depth;
        i64 mid = lo + (hi - lo) / 2; select(lo, hi, mid, ax); axis[mid] = (char)ax;
        buildRec(lo, mid, depth + 1); buildRec(mid + 1, hi, depth + 1);
    }
    void nearestRec(i64 lo, i64 hi, double qx, double qy, i64& best, double& bd) const {
        while (hi > lo) {
            i64 mid = lo + (hi - lo) / 2; i64 p = idx[mid];
            double dx = x[p] - qx, dy = y[p] - qy, d = dx * dx + dy * dy;
            if (d < bd || (d == bd && p < best)) { bd = d; best = p; }
            if (hi - lo == 1) return;
            int ax = axis[mid]; double diff = ax ? qy - y[p] : qx - x[p];
            i64 nlo, nhi, flo, fhi;
            if (diff < 0) { nlo = lo; nhi = mid; flo = mid + 1; fhi = hi; } else { nlo = mid + 1; nhi = hi; flo = lo; fhi = mid; }
            nearestRec(nlo, nhi, qx, qy, best, bd);
            if (diff * diff > bd) return;
            lo = flo; hi = fhi;
        }
    }
    i64 nearest(double qx, double qy) const { i64 best = -1; double bd = 1e300; nearestRec(0, idx.n, qx, qy, best, bd); return best; }
};

// ---------------------------------------------------------------- gaussian_filter (scipy.ndimage, mode 'reflect')
static void gaussian1d(double* line, i64 n, i64 stride, const VD& w, i64 r, VD& tmp) {
    tmp.resize(n); for (i64 i = 0; i < n; i++) tmp[i] = line[i * stride];
    for (i64 i = 0; i < n; i++) {
        double s = w[r] * tmp[i];
        for (i64 k = 1; k <= r; k++) {
            i64 a = i - k, b = i + k;
            // reflect: (d c b a | a b c d | d c b a), repeated for short lines
            auto refl = [&](i64 j) { i64 p = 2 * n; j %= p; if (j < 0) j += p; return j < n ? j : p - 1 - j; };
            s += w[r - k] * tmp[refl(a)] + w[r + k] * tmp[refl(b)];
        }
        line[i * stride] = s;
    }
}
static void gaussianFilter2d(VD& z, i64 ny, i64 nx, double sigma) {
    i64 r = (i64)(4.0 * sigma + 0.5); VD w(2 * r + 1); double sum = 0;
    for (i64 k = -r; k <= r; k++) { w[k + r] = exp(-0.5 / (sigma * sigma) * (double)(k * k)); sum += w[k + r]; }
    for (i64 k = 0; k < w.n; k++) w[k] /= sum;
    VD tmp;
    for (i64 i = 0; i < nx; i++) gaussian1d(z.d + i, ny, nx, w, r, tmp);   // axis 0
    for (i64 j = 0; j < ny; j++) gaussian1d(z.d + j * nx, nx, 1, w, r, tmp); // axis 1
}
