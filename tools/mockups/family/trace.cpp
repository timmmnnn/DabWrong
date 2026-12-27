// A small path tracer for the DabWrong family pictures: triangles, area lights, matte and
// glossy plastic, lit screens. No dependencies: c++ -O3 -march=native -pthread trace.cpp
// Usage: trace scene.bin out.bin WIDTH HEIGHT SAMPLES        (family.py writes and reads both)
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>
using std::vector;
struct V { float x, y, z; };
static inline V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static inline V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static inline V operator*(V a, float s) { return {a.x * s, a.y * s, a.z * s}; }
static inline V operator*(V a, V b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
static inline float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V cross(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
static inline V norm(V a) { return a * (1.f / std::sqrt(std::max(dot(a, a), 1e-30f))); }
static inline float maxc(V a) { return std::max(a.x, std::max(a.y, a.z)); }

struct Rng {
  uint64_t s;
  float f() {
    s = s * 6364136223846793005ull + 1442695040888963407ull;
    uint32_t x = (uint32_t)(((s >> 18) ^ s) >> 27), r = s >> 59;
    x = (x >> r) | (x << ((32 - r) & 31));
    return (x >> 8) * (1.f / 16777216.f);
  }
};
struct Tri { V v[3], n[3]; float uv[6]; int32_t mat, pad; };
struct Mat { V base; float rough, metal, spec, bevel, grain; V emit; int32_t tex; };
struct Light { V p, u, v, e; int32_t diffuse_only; };       // corner, edges, radiance
struct Tex { int w, h; vector<float> d; };
struct Cam { V o, right, up, fwd; float focus, aperture; }; // right/up scaled to the half image
static vector<Tri> T; static vector<Mat> M; static vector<Light> L; static vector<Tex> X;
static Cam C; static V env;

// ---- BVH
struct Node { V lo, hi; int l, r, a, n; };
static vector<Node> B; static vector<int> I;
static V vmin(V a, V b) { return {std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)}; }
static V vmax(V a, V b) { return {std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)}; }
static float area(V lo, V hi) { V d = hi - lo; return d.x * d.y + d.y * d.z + d.z * d.x; }
static int build(int a, int n) {
  int id = B.size(); B.push_back({});
  V lo{1e30f, 1e30f, 1e30f}, hi = lo * -1.f, cl = lo, ch = hi;
  for (int i = a; i < a + n; i++) for (int k = 0; k < 3; k++) { lo = vmin(lo, T[I[i]].v[k]); hi = vmax(hi, T[I[i]].v[k]); }
  auto cen = [](int t, int ax) { V s = T[t].v[0] + T[t].v[1] + T[t].v[2]; return ax == 0 ? s.x : ax == 1 ? s.y : s.z; };
  B[id].lo = lo; B[id].hi = hi; B[id].a = a; B[id].n = n; B[id].l = -1;
  if (n <= 3) return id;
  float best = area(lo, hi) * n; int bax = -1; float bsp = 0;
  for (int ax = 0; ax < 3; ax++) {
    float mn = 1e30f, mx = -1e30f;
    for (int i = a; i < a + n; i++) { float c = cen(I[i], ax); mn = std::min(mn, c); mx = std::max(mx, c); }
    if (mx - mn < 1e-6f) continue;
    const int K = 16; V bl[K], bh[K]; int bn[K] = {};
    for (int k = 0; k < K; k++) { bl[k] = {1e30f, 1e30f, 1e30f}; bh[k] = bl[k] * -1.f; }
    for (int i = a; i < a + n; i++) {
      int k = std::min(K - 1, int((cen(I[i], ax) - mn) / (mx - mn) * K)); bn[k]++;
      for (int q = 0; q < 3; q++) { bl[k] = vmin(bl[k], T[I[i]].v[q]); bh[k] = vmax(bh[k], T[I[i]].v[q]); }
    }
    for (int s = 1; s < K; s++) {
      V al{1e30f, 1e30f, 1e30f}, ah = al * -1.f, cl2 = al, ch2 = ah; int na = 0, nb = 0;
      for (int k = 0; k < K; k++) if (bn[k]) { if (k < s) { al = vmin(al, bl[k]); ah = vmax(ah, bh[k]); na += bn[k]; } else { cl2 = vmin(cl2, bl[k]); ch2 = vmax(ch2, bh[k]); nb += bn[k]; } }
      if (!na || !nb) continue;
      float c = area(al, ah) * na + area(cl2, ch2) * nb;
      if (c < best) { best = c; bax = ax; bsp = mn + (mx - mn) * s / K; }
    }
  }
  if (bax < 0) return id;
  auto it = std::partition(I.begin() + a, I.begin() + a + n, [&](int t) { return cen(t, bax) < bsp; });
  int na = it - (I.begin() + a); if (na == 0 || na == n) return id;
  int l = build(a, na), r = build(a + na, n - na);
  B[id].l = l; B[id].r = r; return id;
}
struct Hit { float t; int tri; float u, v; };
static bool trace(V o, V d, float tmax, Hit &h, bool any = false) {
  V inv{1 / (std::fabs(d.x) < 1e-12f ? 1e-12f : d.x), 1 / (std::fabs(d.y) < 1e-12f ? 1e-12f : d.y), 1 / (std::fabs(d.z) < 1e-12f ? 1e-12f : d.z)};
  h.t = tmax; h.tri = -1; int st[64], sp = 0; st[sp++] = 0;
  auto box = [&](const Node &b) {
    float x1 = (b.lo.x - o.x) * inv.x, x2 = (b.hi.x - o.x) * inv.x, y1 = (b.lo.y - o.y) * inv.y, y2 = (b.hi.y - o.y) * inv.y, z1 = (b.lo.z - o.z) * inv.z, z2 = (b.hi.z - o.z) * inv.z;
    float a = std::max(std::max(std::min(x1, x2), std::min(y1, y2)), std::max(std::min(z1, z2), 0.f));
    float c = std::min(std::min(std::max(x1, x2), std::max(y1, y2)), std::min(std::max(z1, z2), h.t));
    return a <= c * 1.0000004f ? a : 1e30f;
  };
  while (sp) {
    const Node &b = B[st[--sp]];
    if (box(b) >= 1e30f) continue;
    if (b.l < 0) {
      for (int i = b.a; i < b.a + b.n; i++) {
        const Tri &t = T[I[i]]; V e1 = t.v[1] - t.v[0], e2 = t.v[2] - t.v[0], p = cross(d, e2);
        float det = dot(e1, p); if (std::fabs(det) < 1e-14f) continue;
        float id = 1 / det; V s = o - t.v[0]; float u = dot(s, p) * id; if (u < 0 || u > 1) continue;
        V q = cross(s, e1); float v = dot(d, q) * id; if (v < 0 || u + v > 1) continue;
        float tt = dot(e2, q) * id;
        if (tt > 1e-5f && tt < h.t) { h = {tt, I[i], u, v}; if (any) return true; }
      }
    } else {
      float a = box(B[b.l]), c = box(B[b.r]);
      if (a < c) { if (c < 1e30f) st[sp++] = b.r; if (a < 1e30f) st[sp++] = b.l; }
      else { if (a < 1e30f) st[sp++] = b.l; if (c < 1e30f) st[sp++] = b.r; }
    }
  }
  return h.tri >= 0;
}
static void basis(V n, V &t, V &b) {
  float s = std::copysign(1.f, n.z), a = -1 / (s + n.z), c = n.x * n.y * a;
  t = {1 + s * n.x * n.x * a, s * c, -s * n.x}; b = {c, s + n.y * n.y * a, -n.y};
}
static V texel(const Tex &x, float u, float v) {
  float fx = std::min(std::max(u, 0.f), 1.f) * x.w - .5f, fy = std::min(std::max(v, 0.f), 1.f) * x.h - .5f;
  int x0 = std::floor(fx), y0 = std::floor(fy); fx -= x0; fy -= y0;
  auto g = [&](int i, int j) { i = std::min(std::max(i, 0), x.w - 1); j = std::min(std::max(j, 0), x.h - 1); const float *p = &x.d[3 * (j * x.w + i)]; return V{p[0], p[1], p[2]}; };
  return (g(x0, y0) * (1 - fx) + g(x0 + 1, y0) * fx) * (1 - fy) + (g(x0, y0 + 1) * (1 - fx) + g(x0 + 1, y0 + 1) * fx) * fy;
}
static V shading(const Hit &h) {
  const Tri &t = T[h.tri];
  return norm(t.n[0] * (1 - h.u - h.v) + t.n[1] * h.u + t.n[2] * h.v);
}
// Rounded edges: blend the normals found by a few short rays round the point
static V bevel(V p, V n, V g, float r, Rng &R) {
  V t, b; basis(g, t, b); V sum = n; Hit h;
  for (int i = 0; i < 5; i++) {
    float a = 6.2831853f * R.f(), q = r * std::sqrt(R.f()); V off = t * (std::cos(a) * q) + b * (std::sin(a) * q);
    V dir = norm(off);
    if (trace(p + g * (1e-3f), dir, q, h)) { V m = shading(h); if (dot(m, dir) > 0) m = m * -1.f; sum = sum + m; continue; }
    V o = p + off + g * 1e-3f;
    if (trace(o, g * -1.f, r, h)) { V m = shading(h); if (dot(m, g) < 0) m = m * -1.f; sum = sum + m; }
    else if (trace(p + off - g * (r * R.f()), dir * -1.f, q + 1e-3f, h)) { V m = shading(h); if (dot(m, dir) < 0) m = m * -1.f; sum = sum + m; }
    else sum = sum + n;
  }
  return norm(sum);
}
static float D(float nh, float a) { float a2 = a * a, k = nh * nh * (a2 - 1) + 1; return a2 / (3.14159265f * k * k); }
static float G1(float nx, float a) { float a2 = a * a; return 2 * nx / (nx + std::sqrt(a2 + (1 - a2) * nx * nx)); }

static void path(V o, V d, Rng &R, V &out, V &led, V &alb, V &nrm, float &cover) {
  V thr{1, 1, 1}; out = led = {0, 0, 0}; alb = {0, 0, 0}; nrm = {0, 0, 0}; cover = 0;
  float specpdf = -1;                       // <0: camera ray; 0: diffuse bounce; >0: glossy bounce
  for (int depth = 0; depth < 7; depth++) {
    Hit h; bool hit = trace(o, d, 1e9f, h);
    if (specpdf > 0) for (auto &l : L) {     // glossy rays can see the lights
      if (l.diffuse_only) continue;
      V n = cross(l.u, l.v); float A = std::sqrt(dot(n, n)); n = n * (1 / A); float c = dot(d, n); if (c > -1e-6f) continue;
      float t = dot(l.p - o, n) / c; if (t <= 0 || t >= h.t) continue;
      V q = o + d * t - l.p; float a = dot(q, l.u) / dot(l.u, l.u), b = dot(q, l.v) / dot(l.v, l.v);
      if (a < 0 || a > 1 || b < 0 || b > 1) continue;
      float pl = t * t / (A * -c), w = specpdf * specpdf / (specpdf * specpdf + pl * pl);
      out = out + thr * l.e * w;
    }
    if (!hit) { out = out + thr * env; return; }
    const Tri &t = T[h.tri]; const Mat &m = M[t.mat];
    V p = o + d * h.t, g = norm(cross(t.v[1] - t.v[0], t.v[2] - t.v[0])), n = shading(h);
    if (dot(g, d) > 0) g = g * -1.f;
    if (dot(n, g) < 0) n = n * -1.f;
    V base = m.base, em = m.emit;
    if (m.tex >= 0) {
      float w = 1 - h.u - h.v; V x = texel(X[m.tex], w * t.uv[0] + h.u * t.uv[2] + h.v * t.uv[4], w * t.uv[1] + h.u * t.uv[3] + h.v * t.uv[5]);
      em = em * x;
    }
    if (maxc(em) > 0 && specpdf != 0) { out = out + thr * em; if (depth == 0) led = em; }
    if (m.bevel > 0 && depth < 2) n = bevel(p, n, g, m.bevel, R);
    if (m.grain > 0) { V a, b; basis(n, a, b); n = norm(n + a * ((R.f() - .5f) * m.grain) + b * ((R.f() - .5f) * m.grain)); }
    if (depth == 0) { alb = base + em; nrm = n; cover = m.spec < 0 ? 0 : 1; }
    V wo = d * -1.f; float nv = std::max(dot(n, wo), 1e-3f), a = std::max(m.rough * m.rough, 1e-3f);
    V F0 = V{.04f, .04f, .04f} * (std::fabs(m.spec) * (1 - m.metal)) + base * m.metal, kd = base * (1 - m.metal);
    float fres = std::pow(1 - nv, 5.f); V Fv = F0 + (V{1, 1, 1} - F0) * (fres * (1 - .7f * m.rough));
    kd = kd * (1 - maxc(Fv));
    float ws = maxc(Fv), wd = maxc(kd), ps = ws + wd > 0 ? std::min(std::max(ws / (ws + wd), .15f), .95f) : .5f; if (m.metal > .99f) ps = 1;
    V op = p + g * 2e-3f;
    for (auto &l : L) {                      // direct light
      float r1 = R.f(), r2 = R.f(); V q = l.p + l.u * r1 + l.v * r2 - op; float dd = dot(q, q), ds = std::sqrt(dd); V wi = q * (1 / ds);
      V ln = cross(l.u, l.v); float A = std::sqrt(dot(ln, ln)); float cl = -dot(wi, ln) / A, nl = dot(n, wi); if (cl <= 0 || nl <= 0 || dot(g, wi) <= 0) continue;
      V hh = norm(wi + wo); float nh = std::max(dot(n, hh), 0.f), vh = std::max(dot(wo, hh), 0.f);
      V f = kd * (1 / 3.14159265f);
      float pl = dd / (A * cl);
      if (!l.diffuse_only) {
        V F = F0 + (V{1, 1, 1} - F0) * std::pow(1 - vh, 5.f); float dn = D(nh, a); float s = dn * G1(nv, a) * G1(nl, a) / (4 * nv * nl);
        float pg = G1(nv, a) * dn / (4 * nv); f = f + F * (s * pl * pl / (pl * pl + pg * pg));
      }
      Hit sh; if (trace(op, wi, ds * .9995f, sh, true)) { if (!l.diffuse_only || M[T[sh.tri].mat].tex < 0) continue; }
      V c = thr * f * l.e * (nl / pl); if (depth) { float k = maxc(c); if (k > 4) c = c * (4 / k); }
      out = out + c;
    }
    V tb, bb; basis(n, tb, bb); float r1 = R.f(), r2 = R.f();
    if (R.f() < ps) {                        // glossy bounce, visible normals
      V v{dot(wo, tb), dot(wo, bb), nv}; V vh = norm({a * v.x, a * v.y, v.z});
      float l2 = vh.x * vh.x + vh.y * vh.y; V t1 = l2 > 0 ? V{-vh.y, vh.x, 0} * (1 / std::sqrt(l2)) : V{1, 0, 0}, t2 = cross(vh, t1);
      float r = std::sqrt(r1), ph = 6.2831853f * r2, x = r * std::cos(ph), y = r * std::sin(ph), s = .5f * (1 + vh.z);
      y = (1 - s) * std::sqrt(std::max(0.f, 1 - x * x)) + s * y;
      V nh = t1 * x + t2 * y + vh * std::sqrt(std::max(0.f, 1 - x * x - y * y)); V H = norm({a * nh.x, a * nh.y, std::max(1e-6f, nh.z)});
      V hw = tb * H.x + bb * H.y + n * H.z; float voh = dot(wo, hw); d = hw * (2 * voh) - wo; float nl = dot(n, d); if (nl <= 0 || dot(g, d) <= 0) return;
      V F = F0 + (V{1, 1, 1} - F0) * std::pow(1 - std::max(voh, 0.f), 5.f);
      thr = thr * F * (G1(nl, a) / ps); specpdf = std::max(G1(nv, a) * D(H.z, a) / (4 * nv), 1e-4f);
    } else {
      float r = std::sqrt(r1), ph = 6.2831853f * r2; d = norm(tb * (r * std::cos(ph)) + bb * (r * std::sin(ph)) + n * std::sqrt(std::max(0.f, 1 - r1)));
      if (dot(g, d) <= 0) return;
      thr = thr * kd * (1 / (1 - ps)); specpdf = 0;
    }
    o = op;
    if (depth > 2) { float q = std::min(maxc(thr), .95f); if (R.f() >= q) return; thr = thr * (1 / q); }
  }
}
template <class A> static void rd(FILE *f, A *p, size_t n) { if (fread(p, sizeof(A), n, f) != n) { fprintf(stderr, "short scene file\n"); exit(1); } }
int main(int argc, char **argv) {
  if (argc < 6) return 1;
  FILE *f = fopen(argv[1], "rb"); if (!f) return 1;
  int32_t n[4]; rd(f, n, 4); rd(f, &C, 1); rd(f, &env, 1);
  T.resize(n[0]); rd(f, T.data(), n[0]); M.resize(n[1]); rd(f, M.data(), n[1]); L.resize(n[2]); rd(f, L.data(), n[2]);
  for (int i = 0; i < n[3]; i++) { int32_t s[2]; rd(f, s, 2); Tex x{s[0], s[1], vector<float>(3 * s[0] * s[1])}; rd(f, x.d.data(), x.d.size()); X.push_back(std::move(x)); }
  fclose(f);
  for (size_t i = 0; i < T.size(); i++) I.push_back(i);
  build(0, T.size());
  int W = atoi(argv[3]), H = atoi(argv[4]), S = atoi(argv[5]);
  vector<float> out((size_t)W * H * 14);     // colour, screens, albedo, normal, cover, variance
  std::atomic<int> row{0}; vector<std::thread> th;
  for (unsigned k = 0; k < std::max(1u, std::thread::hardware_concurrency()); k++) th.emplace_back([&] {
    for (int y; (y = row++) < H;) for (int x = 0; x < W; x++) {
      Rng R{(uint64_t)(y * (int64_t)W + x) * 0x9E3779B97F4A7C15ull + 12345}; R.f(); R.f();
      float *o = &out[((size_t)y * W + x) * 14]; double m2 = 0, m1 = 0;
      for (int s = 0; s < S; s++) {
        float jx = R.f(), jy = R.f(), sx = ((x + jx) / W * 2 - 1), sy = 1 - (y + jy) / H * 2;
        V dir = C.fwd + C.right * sx + C.up * sy, org = C.o;
        if (C.aperture > 0) { float r = C.aperture * std::sqrt(R.f()), a = 6.2831853f * R.f(); V off = norm(C.right) * (r * std::cos(a)) + norm(C.up) * (r * std::sin(a)); dir = dir * C.focus - off; org = org + off; }
        V c, l, al, nn; float cv; path(org, norm(dir), R, c, l, al, nn, cv);
        float k = maxc(c); if (k > 12) c = c * (12 / k);
        float v[13] = {c.x, c.y, c.z, l.x, l.y, l.z, al.x, al.y, al.z, nn.x, nn.y, nn.z, cv};
        for (int q = 0; q < 13; q++) o[q] += v[q] / S;
        double yy = (c.x + c.y + c.z) / 3; m1 += yy; m2 += yy * yy;
      }
      o[13] = std::max(0.0, m2 / S - (m1 / S) * (m1 / S)) / S;
    }
  });
  for (auto &t : th) t.join();
  f = fopen(argv[2], "wb"); fwrite(out.data(), 4, out.size(), f); fclose(f);
}
