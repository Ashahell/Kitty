#pragma once
// town_fine.h: D320: the village after Chapter 4 in detail: round shapes with a normal at every vertex, foliage of
// many leaves, curved roofs, soft shadows. Included once, by roomiso.cpp, inside its namespace; it uses the helpers there.
// The plain village of D319 stays for the reduced resolution setting.

struct P3 { float x, y, z; };
P3 operator+(P3 a, P3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
P3 operator-(P3 a, P3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
P3 operator*(P3 a, float k) { return { a.x * k, a.y * k, a.z * k }; }
float dot3(P3 a, P3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
P3 cross3(P3 a, P3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
float root(float v) {                       // the square root, by Newton's steps from a guess
    if (v <= 0.0f) return 0.0f;
    u32 b;
    std::memcpy(&b, &v, 4);
    b = 0x1FBD1DF5u + (b >> 1);
    float g;
    std::memcpy(&g, &b, 4);
    g = 0.5f * (g + v / g);
    return 0.5f * (g + v / g);
}
P3 unit3(P3 a) { float l = root(dot3(a, a)); return l > 0.0f ? a * (1.0f / l) : P3{ 0.0f, 0.0f, 1.0f }; }
float sine(float turn) {                    // of turns, not of radians
    float w = cat_wave(2.0f * (turn + 8.0f));
    return w * (0.775f + 0.225f * (w < 0.0f ? -w : w));
}
float cosine(float turn) { return sine(turn + 0.25f); }
float rnd(u32& s) { s = s * 1664525u + 1013904223u; return (float)(s >> 8 & 0xFFFFu) / 65535.0f; }
float mix1(float a, float b, float t) { return a + (b - a) * t; }

constexpr P3 k_up = { 0.0f, 0.0f, 1.0f }, k_right = { 1.0f, 0.0f, 0.0f }, k_left = { 0.0f, 1.0f, 0.0f };

// Two bytes for a normal (VS_iso reads them back); 0, 0 is none.
void pack_normal(P3 n, u8* out) {
    float a = (n.x < 0 ? -n.x : n.x) + (n.y < 0 ? -n.y : n.y) + (n.z < 0 ? -n.z : n.z);
    if (a <= 0.0f) { out[0] = out[1] = 0; return; }
    float x = n.x / a, y = n.y / a;
    if (n.z < 0.0f) {
        float p = (1.0f - (y < 0 ? -y : y)) * (x < 0 ? -1.0f : 1.0f), q = (1.0f - (x < 0 ? -x : x)) * (y < 0 ? -1.0f : 1.0f);
        x = p; y = q;
    }
    out[0] = (u8)(1.5f + (x * 0.5f + 0.5f) * 254.0f);
    out[1] = (u8)(1.5f + (y * 0.5f + 0.5f) * 254.0f);
}

// Turns a face so its outside is the side of its normals, or for a leaf the side the camera sees.
// False when the camera sees its back.
bool turn_face(P3* c, P3* n, bool leaf) {
    P3 g = cross3(c[2] - c[0], c[3] - c[1]);
    float out = leaf ? g.x + g.y + 0.8944f * g.z : dot3(g, n[0] + n[1] + n[2] + n[3]);
    if (out < 0.0f) {
        P3 t = c[1]; c[1] = c[3]; c[3] = t;
        t = n[1]; n[1] = n[3]; n[3] = t;
        g = g * -1.0f;
    }
    return g.x + g.y + 0.8944f * g.z > 0.0000001f;
}

// Whether a face touches the picture (rv_build_vp), Kathy's place at its middle.
static float g_mid[2] = {};
bool on_screen(const P3* c) {
    u32 out = 15;
    for (u32 i = 0; i < 4; i++) {
        float a = c[i].x - c[i].y - g_mid[0], b = 0.0604f * (c[i].x + c[i].y - g_mid[1] - 1.4f) - 0.135f * c[i].z + 0.1f;
        out &= (a > 10.4f ? 1u : 0u) | (a < -10.4f ? 2u : 0u) | (b > 1.01f ? 4u : 0u) | (b < -1.01f ? 8u : 0u);
    }
    return out == 0;
}

void emit(IsoRoom& r, const P3* c, const P3* n, u8 pal, u8 shade) {
    if (!on_screen(c)) return;
    const float f[4][3] = { { c[0].x, c[0].y, c[0].z }, { c[1].x, c[1].y, c[1].z }, { c[2].x, c[2].y, c[2].z }, { c[3].x, c[3].y, c[3].z } };
    if (!add_face(r, f, pal, shade)) return;
    for (u32 i = 0; i < 4; i++) pack_normal(n[i], &r.s->v[r.s->nv - 4 + i].c[2]);
}

void quad(IsoRoom& r, P3 a, P3 b, P3 c, P3 d, P3 na, P3 nb, P3 nc, P3 nd, u8 pal, u8 shade = 255) {
    P3 p[4] = { a, b, c, d }, n[4] = { na, nb, nc, nd };
    if (turn_face(p, n, false)) emit(r, p, n, pal, shade);
}
void quad(IsoRoom& r, P3 a, P3 b, P3 c, P3 d, P3 n, u8 pal, u8 shade = 255) { quad(r, a, b, c, d, n, n, n, n, pal, shade); }
void wall_x(IsoRoom& r, float x, float y0, float y1, float z0, float z1, u8 pal) { quad(r, { x, y0, z0 }, { x, y1, z0 }, { x, y1, z1 }, { x, y0, z1 }, k_right, pal); }
void wall_y(IsoRoom& r, float y, float x0, float x1, float z0, float z1, u8 pal) { quad(r, { x0, y, z0 }, { x1, y, z0 }, { x1, y, z1 }, { x0, y, z1 }, k_left, pal); }

// D321: marks the walls of pale stone drawn since vertex `from` as plaster (FS_lit's vUv.y).
void plastered(IsoRoom& r, u32 from) { for (u32 i = from; i < r.s->nv; i++) if (r.s->v[i].c[0] == 18) r.s->v[i].uv[1] = 1.0f; }

// A box whose edges are rounded by b.
void soft_box(IsoRoom& r, float x0, float y0, float x1, float y1, float z0, float z1, float b, u8 pal) {
    float m = x1 - x0 < y1 - y0 ? x1 - x0 : y1 - y0;
    if (z1 - z0 < m) m = z1 - z0;
    if (b > 0.4f * m) b = 0.4f * m;
    if (b < 0.0125f) {                         // finer than a pixel
        quad(r, { x0, y0, z1 }, { x1, y0, z1 }, { x1, y1, z1 }, { x0, y1, z1 }, k_up, pal);
        wall_x(r, x1, y0, y1, z0, z1, pal);
        wall_y(r, y1, x0, x1, z0, z1, pal);
        return;
    }
    float x = x1 - b, y = y1 - b, z = z1 - b;
    quad(r, { x0, y0, z1 }, { x, y0, z1 }, { x, y, z1 }, { x0, y, z1 }, k_up, pal);
    quad(r, { x1, y0, z0 }, { x1, y, z0 }, { x1, y, z }, { x1, y0, z }, k_right, pal);
    quad(r, { x0, y1, z0 }, { x, y1, z0 }, { x, y1, z }, { x0, y1, z }, k_left, pal);
    quad(r, { x, y0, z1 }, { x1, y0, z }, { x1, y, z }, { x, y, z1 }, k_up, k_right, k_right, k_up, pal);
    quad(r, { x0, y, z1 }, { x0, y1, z }, { x, y1, z }, { x, y, z1 }, k_up, k_left, k_left, k_up, pal);
    quad(r, { x1, y, z0 }, { x, y1, z0 }, { x, y1, z }, { x1, y, z }, k_right, k_left, k_left, k_right, pal);
    quad(r, { x1, y, z }, { x, y1, z }, { x, y, z1 }, { x, y, z1 }, k_right, k_left, k_up, k_up, pal);
}

// A round post, wall or cone from z0 to z1.
void tube(IsoRoom& r, float cx, float cy, float z0, float z1, float r0, float r1, u32 seg, u8 pal, bool lid = true) {
    float slope = (r0 - r1) / (z1 - z0 + 0.0001f);
    for (u32 i = 0; i < seg; i++) {
        float t0 = (float)i / (float)seg, t1 = (float)(i + 1) / (float)seg;
        P3 a = { cosine(t0), sine(t0), 0.0f }, b = { cosine(t1), sine(t1), 0.0f }, o = { cx, cy, z0 }, p = { cx, cy, z1 };
        P3 na = unit3({ a.x, a.y, slope }), nb = unit3({ b.x, b.y, slope });
        quad(r, o + a * r0, o + b * r0, p + b * r1, p + a * r1, na, nb, nb, na, pal);
        if (lid && r1 > 0.0f && !(i & 1u)) {
            float t2 = (float)(i + 2) / (float)seg;
            quad(r, p, p + a * r1, p + b * r1, p + P3{ cosine(t2), sine(t2), 0.0f } * r1, k_up, pal);
        }
    }
}

// The front and the edge of a disc that looks to the left on the screen (y) or to the right (x).
void disc(IsoRoom& r, bool to_x, float cx, float cy, float cz, float R, u8 pal) {
    auto at = [&](float t) { float a = R * cosine(t), z = cz + R * sine(t); return to_x ? P3{ cx, cy + a, z } : P3{ cx + a, cy, z }; };
    P3 n = to_x ? k_right : k_left;
    for (u32 i = 0; i < 14; i += 2)
        quad(r, { cx, cy, cz }, at((float)i / 14.0f), at((float)(i + 1) / 14.0f), at((float)(i + 2) / 14.0f), n, pal);
}

void ball(IsoRoom& r, P3 o, float R, u8 pal, u32 lon = 8, u32 lat = 5) {
    auto at = [&](u32 i, u32 j) {
        float t = (float)i / (float)lon, p = 0.25f - 0.5f * (float)j / (float)lat;
        return P3{ cosine(t) * cosine(p), sine(t) * cosine(p), sine(p) };
    };
    for (u32 j = 0; j < lat; j++)
        for (u32 i = 0; i < lon; i++) {
            P3 a = at(i, j), b = at(i + 1, j), c = at(i + 1, j + 1), d = at(i, j + 1);
            quad(r, o + a * R, o + b * R, o + c * R, o + d * R, a, b, c, d, pal);
        }
}

// --- foliage ----------------------------------------------------------------------
// A plant is made once, as the camera sees it, and drawn many times. The leaves are lit as the round shape they sit on.
constexpr u32 LEAF_MAX = 230, PLANTS = 8;
struct Plant { u32 n; P3 c[LEAF_MAX][4], m[LEAF_MAX][4]; u8 shade[LEAF_MAX]; };
static Plant g_plant[PLANTS] = {};
static bool g_plants = false;

void plant_face(Plant& t, P3* c, P3* n, u8 shade, bool leaf) {
    if (t.n >= LEAF_MAX || !turn_face(c, n, leaf)) return;
    for (u32 i = 0; i < 4; i++) { t.c[t.n][i] = c[i]; t.m[t.n][i] = n[i]; }
    t.shade[t.n++] = shade;
}

struct Blob { P3 o; float r, rz; };

bool in_blobs(const Blob* b, u32 n, u32 but, P3 p) {
    for (u32 i = 0; i < n; i++) {
        P3 d = p - b[i].o;
        if (i != but && (d.x * d.x + d.y * d.y) / (b[i].r * b[i].r) + d.z * d.z / (b[i].rz * b[i].rz) < 0.66f) return true;
    }
    return false;
}

// Round masses with leaves standing out of them, `size` big.
void leafy(Plant& t, const Blob* b, u32 nb, u32 leaves, float size, u32 seed) {
    float lo = 9.0f, hi = -9.0f;
    for (u32 i = 0; i < nb; i++) { if (b[i].o.z - b[i].rz < lo) lo = b[i].o.z - b[i].rz; if (b[i].o.z + b[i].rz > hi) hi = b[i].o.z + b[i].rz; }
    P3 mid = { 0.0f, 0.0f, lo + 0.45f * (hi - lo) };
    auto light = [&](P3 p) { return 0.35f + 0.65f * (p.z - lo) / (hi - lo); };
    for (u32 k = 0; k < nb; k++) {
        auto at = [&](u32 i, u32 j) {
            float u = (float)i / 7.0f, p = 0.25f - 0.5f * (float)j / 4.0f, w = 0.9f + 0.05f * (float)((i % 7u * 5u + j * 3u + k) % 4u);
            return P3{ cosine(u) * cosine(p) * b[k].r * w, sine(u) * cosine(p) * b[k].r * w, sine(p) * b[k].rz * w };
        };
        for (u32 j = 0; j < 4; j++)
            for (u32 i = 0; i < 7; i++) {
                P3 c[4] = { b[k].o + at(i, j), b[k].o + at(i + 1, j), b[k].o + at(i + 1, j + 1), b[k].o + at(i, j + 1) }, n[4];
                if (in_blobs(b, nb, k, (c[0] + c[2]) * 0.5f)) continue;
                for (u32 q = 0; q < 4; q++) n[q] = unit3(unit3(c[q] - b[k].o) + unit3(c[q] - mid));
                plant_face(t, c, n, (u8)(120.0f * light(c[0])), false);
            }
    }
    for (u32 i = 0, tries = 0; i < leaves && tries < 2000; tries++) {
        u32 k = (u32)(rnd(seed) * (float)nb) % nb;
        float u = rnd(seed), s = 2.0f * rnd(seed) - 1.0f, w = root(1.0f - s * s);
        P3 d = { cosine(u) * w, sine(u) * w, s };
        if (d.x + d.y + 0.8944f * d.z < -0.35f) continue;
        float far_ = 0.94f + 0.16f * rnd(seed);
        P3 p = b[k].o + P3{ d.x * b[k].r, d.y * b[k].r, d.z * b[k].rz } * far_;
        if (in_blobs(b, nb, k, p)) continue;
        P3 a = unit3(cross3(d, { rnd(seed) - 0.5f, rnd(seed) - 0.5f, rnd(seed) - 0.5f })), q = unit3(cross3(d, a) + d * (rnd(seed) - 0.3f));
        float l = size * (0.7f + 0.6f * rnd(seed));
        P3 c[4] = { p - a * l, p + q * (0.55f * l), p + a * l, p - q * (0.55f * l) }, g = unit3(d + unit3(p - mid)), n[4] = { g, g, g, g };
        plant_face(t, c, n, (u8)((130.0f + 125.0f * rnd(seed)) * light(p)), true);
        i++;
    }
}

void fir(Plant& t, u32 seed) {
    for (u32 k = 0; k < 6; k++) {
        float z = 0.2f + 0.185f * (float)k, R = 0.43f - 0.066f * (float)k, turn = rnd(seed);
        for (u32 i = 0; i < 12; i++) {
            auto at = [&](u32 j, bool in) {
                float u = turn + (float)j / 12.0f, w = in ? 0.18f * R : R * ((j & 1u) ? 1.0f : 0.72f);
                return P3{ cosine(u) * w, sine(u) * w, in ? z + 0.33f : z + ((j & 1u) ? -0.03f : 0.05f) };
            };
            P3 c[4] = { at(i, false), at(i + 1, false), at(i + 1, true), at(i, true) }, n[4];
            for (u32 q = 0; q < 4; q++) n[q] = unit3(unit3(P3{ c[q].x, c[q].y, 0.0f }) + P3{ 0.0f, 0.0f, 0.55f });
            plant_face(t, c, n, (u8)(95 + 14 * k + ((i & 1u) ? 14 : 0)), false);
        }
    }
    for (u32 i = 0; i < 64; i++) {                 // needles in bunches, hanging outward
        float h = rnd(seed), k = 6.0f * h * h, u = rnd(seed), in = rnd(seed), R = (0.44f - 0.066f * k) * (0.45f + 0.6f * in);
        P3 d = { cosine(u), sine(u), 0.0f }, p = { d.x * R, d.y * R, 0.2f + 0.185f * k + 0.3f * (1.0f - in) };
        if (d.x + d.y < -0.3f) continue;
        P3 a = unit3(d + P3{ 0.0f, 0.0f, -0.55f }), q = cross3(d, k_up);
        float l = 0.075f + 0.05f * rnd(seed);
        P3 c[4] = { p - a * (0.4f * l), p + q * (0.32f * l), p + a * l, p - q * (0.32f * l) }, g = unit3(d + P3{ 0.0f, 0.0f, 0.6f }), n[4] = { g, g, g, g };
        plant_face(t, c, n, (u8)(120.0f + 125.0f * rnd(seed)), true);
    }
}

void grow_plants() {
    if (g_plants) return;
    g_plants = true;
    for (u32 k = 0; k < 3; k++) {                  // 0 to 2: broad trees
        u32 s = 77u + 1319u * k;
        Blob b[6];
        for (u32 i = 0; i < 4; i++) {
            float u = 0.25f * (float)i + 0.2f * rnd(s), d = 0.17f + 0.06f * rnd(s), R = 0.21f + 0.05f * rnd(s);
            b[i] = { { cosine(u) * d, sine(u) * d, 0.68f + 0.16f * rnd(s) }, R, 0.9f * R };
        }
        b[4] = { { 0.03f, -0.02f, 0.92f }, 0.27f, 0.25f };
        b[5] = { { -0.04f + 0.08f * rnd(s), 0.05f, 1.12f }, 0.18f, 0.17f };
        leafy(g_plant[k], b, 6, 72, 0.078f, s);
    }
    fir(g_plant[3], 5u);
    fir(g_plant[4], 91u);
    const Blob hedge[4] = { { { -0.2f, 0.2f, 0.2f }, 0.27f, 0.25f }, { { 0.2f, 0.18f, 0.22f }, 0.26f, 0.26f }, { { 0.2f, -0.2f, 0.2f }, 0.26f, 0.25f }, { { -0.18f, -0.2f, 0.24f }, 0.27f, 0.25f } };
    leafy(g_plant[5], hedge, 4, 120, 0.05f, 11u);
    const Blob bush[2] = { { { 0.0f, 0.0f, 0.13f }, 0.2f, 0.16f }, { { 0.13f, 0.08f, 0.1f }, 0.14f, 0.12f } };
    leafy(g_plant[6], bush, 2, 60, 0.045f, 23u);
    const Blob box[2] = { { { -0.07f, 0.0f, 0.02f }, 0.08f, 0.05f }, { { 0.07f, 0.0f, 0.02f }, 0.08f, 0.055f } };
    leafy(g_plant[7], box, 2, 26, 0.03f, 31u);
}

// Plant k at x, y, z; `sx` its width and `sz` its height; mirrored it is another one. The wind bends it.
void draw_plant(IsoRoom& r, u32 k, float x, float y, float z, float sx, float sz, bool mirror, float wind, u8 pal = 19) {
    const Plant& t = g_plant[k];
    for (u32 i = 0; i < t.n; i++) {
        P3 c[4], n[4];
        for (u32 q = 0; q < 4; q++) {
            u32 j = mirror ? 3u - q : q;
            P3 a = t.c[i][j], b = t.m[i][j];
            if (mirror) { float w = a.x; a.x = a.y; a.y = w; w = b.x; b.x = b.y; b.y = w; }
            float bend = wind * a.z * a.z;
            c[q] = { x + a.x * sx + bend, y + a.y * sx - 0.6f * bend, z + a.z * sz };
            n[q] = b;
        }
        emit(r, c, n, pal, t.shade[i]);
    }
}

void blossom(IsoRoom& r, P3 p, float R, u8 pal, float stem) {
    if (stem > 0.0f) {
        P3 c[4] = { p + P3{ -0.008f, 0.008f, -stem }, p + P3{ 0.008f, -0.008f, -stem }, p + P3{ 0.008f, -0.008f, 0.0f }, p + P3{ -0.008f, 0.008f, 0.0f } }, n[4] = { k_up, k_up, k_up, k_up };
        if (turn_face(c, n, true)) emit(r, c, n, 19, 200);
    }
    P3 up = unit3({ 0.5f, 0.5f, 0.9f }), a = unit3({ 1.0f, -1.0f, 0.0f }), b = cross3(up, a);
    for (u32 i = 0; i < 5; i++) {                  // five petals and a heart
        float t = (float)i / 5.0f;
        P3 d = a * cosine(t) + b * sine(t), e = a * cosine(t + 0.25f) + b * sine(t + 0.25f);
        P3 c[4] = { p, p + d * (0.6f * R) + e * (0.36f * R), p + d * R, p + d * (0.6f * R) - e * (0.36f * R) }, m = unit3(up + d * 0.4f), n[4] = { up, m, m, m };
        if (turn_face(c, n, true)) emit(r, c, n, pal, 255);
    }
    P3 o = p + up * 0.008f;
    quad(r, o + a * (0.25f * R), o + b * (0.25f * R), o - a * (0.25f * R), o - b * (0.25f * R), up, pal == 7 ? 14 : 7);
}

// --- light on the ground ------------------------------------------------------------
constexpr u32 LM = 4, LM_W = HUB_MAP_W * LM + 1, LM_H = HUB_MAP_H * LM + 1;
static u8 g_ground[LM_H][LM_W] = {};
static u32 g_ground_of = 0;

bool solid(const Village& v, float x, float y, float z) {
    if (x < 0.0f || y < 0.0f) return false;
    i32 cx = (i32)x, cy = (i32)y;
    char c = map_at(v.hd, cx, cy);
    float dx = x - (float)cx - 0.5f, dy = y - (float)cy - 0.5f, d2 = dx * dx + dy * dy;
    if (c == 'T') return z < 0.3f ? d2 < 0.004f : z < 1.3f && d2 < 0.17f * (1.35f - z);
    if (c == 'H') return z < 0.42f && d2 < 0.18f;
    if (c == 'L') return z < 1.0f && d2 < 0.004f;
    if (c >= 'a' && c <= 'z') {
        i32 x0 = cx, y0 = cy, x1 = cx + 1, y1 = cy + 1;
        while (map_at(v.hd, x0 - 1, cy) == c) x0--;
        while (map_at(v.hd, x1, cy) == c) x1++;
        while (map_at(v.hd, cx, y0 - 1) == c) y0--;
        while (map_at(v.hd, cx, y1) == c) y1++;
        u32 k = (u32)(c - 'a') * 5u + 1u;
        float h = house_height(k), a = x - (float)x0 - 0.12f, b = (float)x1 - 0.12f - x, e = y - (float)y0 - 0.12f, f = (float)y1 - 0.2f - y;
        if (a < 0.0f || b < 0.0f || e < 0.0f || f < 0.0f) return false;
        bool ax = ((k >> 1) & 1u) == 0;
        float in = ax ? (e < f ? e : f) : (a < b ? a : b), half = ax ? (e + f) / 2.0f : (a + b) / 2.0f;
        return z < h + 0.7f * in / half;
    }
    for (u32 i = 0; i < v.hd.place_count; i++) {
        float px = x - (float)v.hd.place[i].x, py = y - (float)v.hd.place[i].y;
        if (i == 4 && px > -0.4f && px < 1.4f && py > -0.1f && py < 0.3f) return z < 1.75f;
        if (i == 0 && px > 0.1f && px < 0.9f && py > -0.1f && py < 0.42f) return z < 2.3f;
        if (i == 1 && px > -0.35f && px < 1.35f && py > -0.1f && py < 0.35f) return z < 1.2f;
        if (i == 3 && py > 0.0f && py < 0.3f && ((px > -0.22f && px < 0.06f) || (px > 0.94f && px < 1.22f))) return z < 1.5f;
        if (i == 2 && px > 0.1f && px < 0.9f && py > -0.25f && py < 0.4f) return z < 0.4f || (z > 1.05f && z < 1.4f);
    }
    return false;
}

// The village stands still, so its shadows are worked out once: nine rays to a light with a size, and how open the place is.
void light_ground(const Village& v) {
    u32 h = 2166136261u;
    for (u32 y = 0; y < v.hd.map_h; y++) for (u32 x = 0; x < v.hd.map_w; x++) h = (h ^ (u8)v.hd.map[y][x]) * 16777619u;
    if (h == g_ground_of) return;
    g_ground_of = h;
    for (u32 j = 0; j <= v.hd.map_h * LM; j++)
        for (u32 i = 0; i <= v.hd.map_w * LM; i++) {
            float x = (float)i / (float)LM, y = (float)j / (float)LM, sun = 0.0f, sky = 0.0f;
            for (u32 k = 0; k < 9; k++) {
                float sx = SUN_X + 0.09f * ((float)(k % 3u) - 1.0f), sy = SUN_Y + 0.09f * ((float)(k / 3u) - 1.0f);
                bool hit = false;
                for (u32 q = 0; q < 16 && !hit; q++) { float z = 0.06f + 0.14f * (float)q; hit = solid(v, x + sx * z, y + sy * z, z); }
                sun += hit ? 0.0f : 1.0f / 9.0f;
            }
            for (u32 k = 0; k < 8; k++) {
                float t = (float)k / 8.0f;
                sky += solid(v, x + 0.22f * cosine(t), y + 0.22f * sine(t), 0.35f) ? 0.0f : 0.125f;
            }
            g_ground[j][i] = (u8)(255.0f * (0.2f + 0.8f * sun) * (0.55f + 0.45f * sky));
        }
}

void fine_ground(const Village& v, u32 x, u32 y, u8 pal, float z = 0.02f) {
    u32 lo = 255, hi = 0;
    for (u32 j = 0; j <= LM; j++) for (u32 i = 0; i <= LM; i++) { u32 l = g_ground[y * LM + j][x * LM + i]; if (l < lo) lo = l; if (l > hi) hi = l; }
    const u32 n = hi - lo < 10 ? 1 : hi - lo < 70 ? 2 : LM, step = LM / n;
    for (u32 q = 0; q < n * n; q++) {
        u32 i = q % n * step, j = q / n * step;
        float a = (float)x + (float)i / (float)LM, b = (float)y + (float)j / (float)LM, d = (float)step / (float)LM;
        const float c[4][3] = { { a, b, z }, { a + d, b, z }, { a + d, b + d, z }, { a, b + d, z } };
        const P3 at[4] = { { a, b, z }, { a + d, b, z }, { a + d, b + d, z }, { a, b + d, z } };
        if (!on_screen(at)) continue;
        if (!add_face(v.r, c, pal, 255)) return;
        const u8 l[4] = { g_ground[y * LM + j][x * LM + i], g_ground[y * LM + j][x * LM + i + step], g_ground[y * LM + j + step][x * LM + i + step], g_ground[y * LM + j + step][x * LM + i] };
        for (u32 k = 0; k < 4; k++) { IsoVert& w = v.r.s->v[v.r.s->nv - 4 + k]; w.c[1] = l[k]; pack_normal(k_up, &w.c[2]); }
    }
}

void grass(const Village& v, float fx, float fy, u32 seed, u32 clumps, u32 tick) {
    if (v.r.s->nv > 58000u) return;             // the indices end at 65535; grass is what nobody misses
    for (u32 k = 0; k < clumps; k++) {
        float x = fx + 0.06f + 0.88f * rnd(seed), y = fy + 0.06f + 0.88f * rnd(seed), wind = 0.02f * cat_wave((float)((tick + seed % 200u) % 200u) / 100.0f);
        u8 l = g_ground[(u32)(y * (float)LM + 0.5f)][(u32)(x * (float)LM + 0.5f)];
        for (u32 i = 0; i < 3; i++) {
            float u = rnd(seed), h = 0.07f + 0.08f * rnd(seed), lean = 0.05f;
            P3 b = { x + 0.03f * cosine(u), y + 0.03f * sine(u), 0.015f }, t = { x + (0.03f + lean) * cosine(u) + wind, y + (0.03f + lean) * sine(u) - wind, h };
            P3 c[4] = { b + P3{ -0.011f, 0.011f, 0.0f }, b + P3{ 0.011f, -0.011f, 0.0f }, t, t }, m = unit3({ 0.3f * cosine(u), 0.3f * sine(u), 1.0f }), n[4] = { m, m, m, m };
            turn_face(c, n, true);
            emit(v.r, c, n, 16, l);
        }
    }
}

// --- buildings --------------------------------------------------------------------
// A roof with a soft bend at its eaves, tiles on it, boards along the gables and the wall under them.
// u runs along the ridge and d across it.
void fine_roof(IsoRoom& r, bool ax, float u0, float u1, float d0, float d1, float h, float rise, float over, u8 pal, u8 wall) {
    const float at[6] = { 0.0f, 0.25f, 0.5f, 0.72f, 0.88f, 1.0f }, up[6] = { 1.0f, 0.72f, 0.45f, 0.235f, 0.1f, 0.02f };
    float m = (d0 + d1) / 2.0f, half = (d1 - d0) / 2.0f + over;
    auto P = [&](float u, float d, float z) { return ax ? P3{ u, d, z } : P3{ d, u, z }; };
    P3 along = ax ? k_right : k_left;
    for (u32 side = 0; side < 2; side++) {
        float s = side ? -1.0f : 1.0f;
        P3 n[6];
        for (u32 i = 0; i < 6; i++) {
            u32 a = i ? i - 1 : 0, b = i < 5 ? i + 1 : 5;
            float dz = (up[a] - up[b]) * rise, dd = (at[b] - at[a]) * half;
            n[i] = unit3(P(0.0f, s * dz, dd));
        }
        for (u32 i = 0; i < 5; i++) {
            float a = m + s * at[i] * half, b = m + s * at[i + 1] * half, za = h + up[i] * rise, zb = h + up[i + 1] * rise;
            quad(r, P(u0 - over, a, za), P(u1 + over, a, za), P(u1 + over, b, zb), P(u0 - over, b, zb), n[i], n[i], n[i + 1], n[i + 1], pal);
            quad(r, P(u1 + over, a, za + 0.01f), P(u1 + over, b, zb + 0.01f), P(u1 + over, b, zb - 0.07f), P(u1 + over, a, za - 0.07f), along, 20);
            float ia = at[i] * half > (d1 - d0) / 2.0f ? (d1 - d0) / 2.0f : at[i] * half, ib = at[i + 1] * half > (d1 - d0) / 2.0f ? (d1 - d0) / 2.0f : at[i + 1] * half;
            if (ib > ia) quad(r, P(u1, m + s * ia, h - 0.02f), P(u1, m + s * ib, h - 0.02f), P(u1, m + s * ib, zb), P(u1, m + s * ia, za), along, wall);
        }
        float e = m + s * half, z = h + up[5] * rise;
        quad(r, P(u0 - over, e, z), P(u1 + over, e, z), P(u1 + over, e, z - 0.05f), P(u0 - over, e, z - 0.05f), ax ? P3{ 0.0f, s, 0.0f } : P3{ s, 0.0f, 0.0f }, 20);
    }
    u32 caps = (u32)((u1 - u0 + 2.0f * over) / 0.2f);                 // ridge tiles
    float w = (u1 - u0 + 2.0f * over) / (float)caps;
    for (u32 i = 0; i < caps; i++) {
        P3 a = P(u0 - over + w * (float)i, m - 0.045f, 0.0f), b = P(u0 - over + w * ((float)i + 0.92f), m + 0.045f, 0.0f);
        soft_box(r, a.x, a.y, b.x, b.y, h + rise - 0.03f, h + rise + 0.03f, 0.012f, pal);
    }
}

// A window in the left wall (y) or the right one (x) around u, with a frame, bars, shutters and a sill.
void window(IsoRoom& r, bool to_x, float at, float u, float z0, float z1, float half, u8 lit, u8 shutter) {
    auto box = [&](float a, float b, float d0, float d1, float lo, float hi, u8 pal) {
        if (to_x) soft_box(r, at + d0, u + a, at + d1, u + b, lo, hi, 0.008f, pal);
        else soft_box(r, u + a, at + d0, u + b, at + d1, lo, hi, 0.008f, pal);
    };
    if (to_x) wall_x(r, at + 0.006f, u - half, u + half, z0, z1, lit);
    else wall_y(r, at + 0.006f, u - half, u + half, z0, z1, lit);
    box(-half - 0.02f, -half + 0.012f, 0.0f, 0.035f, z0, z1, 20);
    box(half - 0.012f, half + 0.02f, 0.0f, 0.035f, z0, z1, 20);
    box(-half - 0.02f, half + 0.02f, 0.0f, 0.04f, z1 - 0.01f, z1 + 0.025f, 20);
    box(-0.007f, 0.007f, 0.0f, 0.02f, z0, z1, 20);
    box(-half, half, 0.0f, 0.02f, (z0 + z1) / 2.0f - 0.007f, (z0 + z1) / 2.0f + 0.007f, 20);
    box(-half - 0.05f, half + 0.05f, 0.0f, 0.065f, z0 - 0.035f, z0, 18);
    if (!shutter) return;
    for (u32 i = 0; i < 2; i++) {
        float a = i ? half + 0.022f : -half - 0.107f;
        box(a, a + 0.085f, 0.0f, 0.02f, z0, z1, shutter);
    }
}

void ivy(IsoRoom& r, bool to_x, float at, float u0, float u1, float z1, u32 seed, u32 n) {
    P3 out = to_x ? k_right : k_left;
    for (u32 i = 0; i < n; i++) {
        float a = rnd(seed), z = z1 * rnd(seed) * (1.0f - 0.55f * a), u = mix1(u1, u0, a * (0.35f + 0.65f * rnd(seed))), t = rnd(seed), l = 0.03f + 0.02f * rnd(seed);
        P3 p = to_x ? P3{ at + 0.01f + 0.03f * rnd(seed), u, z } : P3{ u, at + 0.01f + 0.03f * rnd(seed), z };
        P3 h = to_x ? k_left : k_right, d = h * cosine(t) + k_up * sine(t), e = h * -sine(t) + k_up * cosine(t) + out * 0.5f;
        P3 c[4] = { p - d * l, p + e * (0.6f * l), p + d * l, p - e * (0.6f * l) }, g = unit3(out + k_up * 0.5f), m[4] = { g, g, g, g };
        if (turn_face(c, m, true)) emit(r, c, m, 19, (u8)(110.0f + 130.0f * rnd(seed)));
    }
}

void fine_house(IsoRoom& r, float x, float y, float w_, float h_, u32 k, float f, u32 tick) {
    float h = house_height(k) * f, x0 = x + 0.12f, y0 = y + 0.12f, x1 = x + w_ - 0.12f, y1 = y + h_ - 0.2f;
    bool plaster = k & 1u, ax = ((k >> 1) & 1u) == 0;
    u8 wall = plaster ? 18 : 17, roof = (k % 3u) ? 21 : 20;
    soft_box(r, x0 - 0.045f, y0 - 0.045f, x1 + 0.045f, y1 + 0.045f, 0.0f, 0.11f * f, 0.02f, 18);
    u32 from = r.s->nv;
    wall_x(r, x1, y0, y1, 0.0f, h, wall);
    wall_y(r, y1, x0, x1, 0.0f, h, wall);
    plastered(r, from);
    if (plaster) {                                                    // timber
        const float t = 0.055f;
        soft_box(r, x1 - t, y1 - t, x1 + 0.018f, y1 + 0.018f, 0.1f * f, h, 0.01f, 20);
        soft_box(r, x0, y1 - t, x0 + t, y1 + 0.018f, 0.1f * f, h, 0.01f, 20);
        soft_box(r, x1 - t, y0, x1 + 0.018f, y0 + t, 0.1f * f, h, 0.01f, 20);
        soft_box(r, x0, y1 - t, x1, y1 + 0.016f, h - 0.06f, h, 0.01f, 20);
        soft_box(r, x1 - t, y0, x1 + 0.016f, y1, h - 0.06f, h, 0.01f, 20);
        soft_box(r, x1 - t, y0, x1 + 0.014f, y1, 0.68f * h, 0.68f * h + 0.045f, 0.01f, 20);
        soft_box(r, x0, y1 - t, x1, y1 + 0.014f, 0.68f * h, 0.68f * h + 0.045f, 0.01f, 20);
    } else {                                                          // corner stones
        for (u32 i = 0; (float)(i + 1) * 0.13f * f + 0.1f * f < h; i++) {
            float z = 0.1f * f + 0.13f * f * (float)i, a = (i & 1u) ? 0.15f : 0.09f, b = (i & 1u) ? 0.09f : 0.15f;
            soft_box(r, x1 - a, y1 - b, x1 + 0.02f, y1 + 0.02f, z, z + 0.12f * f, 0.012f, 18);
        }
    }
    from = r.s->nv;
    if (ax) fine_roof(r, true, x0, x1, y0, y1, h, 0.72f * f, 0.1f, roof, wall);
    else fine_roof(r, false, y0, y1, x0, x1, h, 0.72f * f, 0.1f, roof, wall);
    plastered(r, from);
    float cx = x0 + 0.24f, cy = y0 + 0.24f, top = h + 0.86f * f;       // the chimney
    soft_box(r, cx, cy, cx + 0.2f, cy + 0.2f, h, top, 0.01f, 17);
    soft_box(r, cx - 0.025f, cy - 0.025f, cx + 0.225f, cy + 0.225f, top, top + 0.05f, 0.015f, 18);
    tube(r, cx + 0.1f, cy + 0.1f, top + 0.05f, top + 0.14f, 0.055f, 0.045f, 8, 21);
    float m = (x0 + x1) / 2.0f, n = (y0 + y1) / 2.0f;
    soft_box(r, m - 0.17f, y1, m + 0.17f, y1 + 0.03f, 0.05f, 0.57f * f, 0.015f, 18);
    soft_box(r, m - 0.125f, y1 + 0.01f, m + 0.125f, y1 + 0.045f, 0.05f, 0.52f * f, 0.01f, 20);
    ball(r, { m + 0.085f, y1 + 0.055f, 0.28f * f }, 0.014f, 7, 6, 4);
    soft_box(r, m - 0.23f, y1, m + 0.23f, y1 + 0.18f, 0.0f, 0.05f, 0.015f, 18);
    // A little roof over the door, and a lantern beside it.
    quad(r, { m - 0.24f, y1, 0.72f * f }, { m + 0.24f, y1, 0.72f * f }, { m + 0.24f, y1 + 0.2f, 0.61f * f }, { m - 0.24f, y1 + 0.2f, 0.61f * f }, unit3({ 0.0f, 0.5f, 1.0f }), roof);
    quad(r, { m - 0.24f, y1 + 0.2f, 0.61f * f }, { m + 0.24f, y1 + 0.2f, 0.61f * f }, { m + 0.24f, y1 + 0.2f, 0.58f * f }, { m - 0.24f, y1 + 0.2f, 0.58f * f }, k_left, 20);
    quad(r, { m + 0.24f, y1, 0.72f * f }, { m + 0.24f, y1 + 0.2f, 0.61f * f }, { m + 0.24f, y1 + 0.2f, 0.58f * f }, { m + 0.24f, y1, 0.66f * f }, k_right, 20);
    tube(r, m + 0.2f, y1 + 0.05f, 0.4f * f, 0.48f * f, 0.022f, 0.028f, 6, 23);
    const u8 shut[3] = { 27, 20, 27 };
    for (u32 i = 0; i < 2; i++) {
        float a = i ? m + 0.46f : m - 0.46f, b = i ? n + 0.27f : n - 0.27f;
        if (a - 0.23f > x0 && a + 0.23f < x1) {
            window(r, false, y1, a, 0.3f * f, 0.6f * f, 0.105f, 23, shut[k % 3u]);
            soft_box(r, a - 0.14f, y1 + 0.01f, a + 0.14f, y1 + 0.09f, 0.2f * f, 0.27f * f, 0.012f, 20);
            draw_plant(r, 7, a, y1 + 0.05f, 0.26f * f, 0.95f, f, i, 0.0f);
            for (u32 q = 0; q < 4; q++) blossom(r, { a - 0.1f + 0.066f * (float)q, y1 + 0.085f + 0.012f * (float)(q & 1u), 0.31f * f + 0.012f * (float)((q * 3u + k) % 3u) }, 0.026f, (k + i) & 1u ? 14 : 11, 0.0f);
        }
        if (b - 0.22f > y0 && b + 0.22f < y1) window(r, true, x1, b, 0.3f * f, 0.6f * f, 0.1f, 23, shut[k % 3u]);
    }
    if (k % 4u == 1) ivy(r, true, x1, y0 + 0.02f, y1 - 0.02f, h, k * 97u, 70);
    else if (k % 4u == 2) ivy(r, false, y1, x0 + 0.5f * (x1 - x0), x1, 0.9f * h, k * 31u, 50);
    (void)tick;
}

void fine_lamp(IsoRoom& r, float cx, float cy) {
    tube(r, cx, cy, 0.0f, 0.07f, 0.11f, 0.09f, 10, 18);
    tube(r, cx, cy, 0.07f, 0.16f, 0.055f, 0.03f, 8, 12);
    tube(r, cx, cy, 0.16f, 0.8f, 0.024f, 0.02f, 8, 12, false);
    tube(r, cx, cy, 0.78f, 0.83f, 0.03f, 0.075f, 8, 12, false);
    tube(r, cx, cy, 0.83f, 1.0f, 0.07f, 0.095f, 8, 23, false);
    tube(r, cx, cy, 1.0f, 1.03f, 0.125f, 0.12f, 8, 12, false);
    tube(r, cx, cy, 1.03f, 1.13f, 0.12f, 0.02f, 8, 12);
    ball(r, { cx, cy, 1.15f }, 0.022f, 12, 6, 4);
}

void barrel(IsoRoom& r, float cx, float cy, float s) {
    tube(r, cx, cy, 0.0f, 0.13f * s, 0.095f * s, 0.12f * s, 10, 20, false);
    tube(r, cx, cy, 0.13f * s, 0.26f * s, 0.12f * s, 0.095f * s, 10, 20);
    tube(r, cx, cy, 0.05f * s, 0.075f * s, 0.112f * s, 0.116f * s, 10, 12, false);
    tube(r, cx, cy, 0.19f * s, 0.215f * s, 0.116f * s, 0.112f * s, 10, 12, false);
}

// Four walls that become a point, bent outward at the foot.
void spire(IsoRoom& r, float x0, float y0, float x1, float y1, float z, float rise, u8 pal) {
    const float in[4] = { 0.0f, 0.12f, 0.24f, 0.5f }, up[4] = { 0.0f, 0.1f, 0.32f, 1.0f };
    for (u32 i = 0; i < 3; i++) {
        float w = x1 - x0, d = y1 - y0, a = in[i], b = in[i + 1], za = z + up[i] * rise, zb = z + up[i + 1] * rise;
        float ny = (b - a) * d / ((up[i + 1] - up[i]) * rise), nx = (b - a) * w / ((up[i + 1] - up[i]) * rise);
        quad(r, { x0 + a * w, y1 - a * d, za }, { x1 - a * w, y1 - a * d, za }, { x1 - b * w, y1 - b * d, zb }, { x0 + b * w, y1 - b * d, zb }, unit3({ 0.0f, 1.0f, ny }), pal);
        quad(r, { x1 - a * w, y0 + a * d, za }, { x1 - a * w, y1 - a * d, za }, { x1 - b * w, y1 - b * d, zb }, { x1 - b * w, y0 + b * d, zb }, unit3({ 1.0f, 0.0f, nx }), pal);
    }
}

void fine_place(IsoRoom& r, u32 kind, float x, float y, bool open, bool won, u32 tick) {
    const u8 lit = open ? 23 : 12, sign = !open ? 12 : won ? 6 : 27;
    if (kind == 0) {          // the clock tower
        soft_box(r, x + 0.06f, y - 0.12f, x + 0.94f, y + 0.46f, 0.0f, 0.1f, 0.03f, 18);
        soft_box(r, x + 0.12f, y - 0.06f, x + 0.88f, y + 0.4f, 0.1f, 0.26f, 0.03f, 18);
        wall_x(r, x + 0.8f, y, y + 0.34f, 0.26f, 1.4f, 17);
        wall_y(r, y + 0.34f, x + 0.2f, x + 0.8f, 0.26f, 1.4f, 17);
        for (u32 i = 0; i < 9; i++) {
            float z = 0.26f + 0.125f * (float)i, a = (i & 1u) ? 0.14f : 0.08f, b = (i & 1u) ? 0.08f : 0.14f;
            soft_box(r, x + 0.8f - a, y + 0.34f - b, x + 0.82f, y + 0.36f, z, z + 0.115f, 0.012f, 18);
            soft_box(r, x + 0.18f, y + 0.3f, x + 0.18f + a, y + 0.36f, z, z + 0.115f, 0.012f, 18);
        }
        window(r, false, y + 0.34f, x + 0.5f, 0.7f, 1.05f, 0.075f, lit, 0);
        soft_box(r, x + 0.4f, y + 0.33f, x + 0.6f, y + 0.365f, 0.26f, 0.58f, 0.02f, 20);
        soft_box(r, x + 0.1f, y - 0.08f, x + 0.9f, y + 0.43f, 1.4f, 1.47f, 0.02f, 18);
        soft_box(r, x + 0.14f, y - 0.04f, x + 0.86f, y + 0.39f, 1.47f, 2.04f, 0.02f, 18);
        disc(r, false, x + 0.5f, y + 0.396f, 1.76f, 0.245f, 20);
        disc(r, false, x + 0.5f, y + 0.402f, 1.76f, 0.215f, lit);
        disc(r, true, x + 0.866f, y + 0.175f, 1.76f, 0.19f, 20);
        disc(r, true, x + 0.872f, y + 0.175f, 1.76f, 0.165f, lit);
        for (u32 i = 0; i < 2; i++) {                                 // the hands go round, slowly
            float t = 0.25f - (float)(tick % (i ? 36000u : 3000u)) / (i ? 36000.0f : 3000.0f), l = i ? 0.11f : 0.17f, c = cosine(t), s = sine(t);
            float w = 0.011f, cx = x + 0.5f, cz = 1.76f, d = y + 0.408f + 0.003f * (float)i;
            P3 q[4] = { { cx - s * w, d, cz + c * w }, { cx + s * w, d, cz - c * w }, { cx + c * l + s * w, d, cz + s * l - c * w }, { cx + c * l - s * w, d, cz + s * l + c * w } };
            quad(r, q[0], q[1], q[2], q[3], k_left, 12);
        }
        soft_box(r, x + 0.08f, y - 0.1f, x + 0.92f, y + 0.45f, 2.04f, 2.11f, 0.02f, 18);
        spire(r, x + 0.04f, y - 0.14f, x + 0.96f, y + 0.49f, 2.11f, 0.62f, 21);
        tube(r, x + 0.5f, y + 0.175f, 2.7f, 2.86f, 0.012f, 0.008f, 6, 12, false);
        ball(r, { x + 0.5f, y + 0.175f, 2.87f }, 0.03f, 7, 6, 4);
    } else if (kind == 1) {   // the shop
        soft_box(r, x - 0.35f, y - 0.14f, x + 1.35f, y + 0.31f, 0.0f, 0.1f, 0.02f, 18);
        const u32 from = r.s->nv;
        wall_x(r, x + 1.3f, y - 0.1f, y + 0.25f, 0.0f, 1.12f, 18);
        wall_y(r, y + 0.25f, x - 0.3f, x + 1.3f, 0.0f, 1.12f, 18);
        plastered(r, from);
        for (u32 i = 0; i < 2; i++) soft_box(r, i ? x + 1.25f : x - 0.3f, y + 0.2f, i ? x + 1.32f : x - 0.23f, y + 0.27f, 0.1f, 1.12f, 0.01f, 20);
        soft_box(r, x + 0.37f, y + 0.24f, x + 0.63f, y + 0.275f, 0.05f, 0.64f, 0.015f, 20);
        wall_y(r, y + 0.28f, x + 0.42f, x + 0.58f, 0.34f, 0.58f, lit);
        window(r, false, y + 0.25f, x + 0.04f, 0.26f, 0.64f, 0.2f, lit, 0);
        window(r, false, y + 0.25f, x + 0.96f, 0.26f, 0.64f, 0.2f, lit, 0);
        window(r, true, x + 1.3f, y + 0.07f, 0.3f, 0.62f, 0.09f, lit, 0);
        for (u32 i = 0; i < 10; i++) {   // the awning, bent, with a scalloped edge
            float a = x - 0.34f + 0.168f * (float)i, b = a + 0.168f, m = (a + b) / 2.0f;
            u8 pal = (i & 1u) ? 13 : sign;
            P3 n0 = unit3({ 0.0f, 0.5f, 1.0f }), n1 = unit3({ 0.0f, 1.0f, 0.6f });
            quad(r, { a, y + 0.25f, 0.94f }, { b, y + 0.25f, 0.94f }, { b, y + 0.43f, 0.87f }, { a, y + 0.43f, 0.87f }, n0, n0, n1, n1, pal);
            quad(r, { a, y + 0.43f, 0.87f }, { b, y + 0.43f, 0.87f }, { b, y + 0.55f, 0.74f }, { a, y + 0.55f, 0.74f }, n1, pal);
            quad(r, { a, y + 0.55f, 0.74f }, { b, y + 0.55f, 0.74f }, { b - 0.03f, y + 0.55f, 0.69f }, { m, y + 0.55f, 0.665f }, k_left, pal);
            quad(r, { a, y + 0.55f, 0.74f }, { m, y + 0.55f, 0.665f }, { a + 0.03f, y + 0.55f, 0.69f }, { a, y + 0.55f, 0.74f }, k_left, pal);
        }
        fine_roof(r, true, x - 0.3f, x + 1.3f, y - 0.1f, y + 0.25f, 1.12f, 0.42f, 0.08f, 21, 18);
        soft_box(r, x + 0.12f, y + 0.28f, x + 0.88f, y + 0.33f, 1.02f, 1.24f, 0.02f, 20);
        soft_box(r, x + 0.18f, y + 0.32f, x + 0.82f, y + 0.34f, 1.08f, 1.18f, 0.01f, lit);
        barrel(r, x + 1.16f, y + 0.5f, 0.9f);
        soft_box(r, x - 0.32f, y + 0.36f, x - 0.02f, y + 0.6f, 0.0f, 0.16f, 0.012f, 20);
        for (u32 i = 0; i < 8; i++) ball(r, { x - 0.27f + 0.067f * (float)(i % 4u), y + 0.42f + 0.1f * (float)(i / 4u), 0.17f }, 0.037f, i & 1u ? 14 : 30, 6, 4);
    } else if (kind == 2) {   // the well
        const float cx = x + 0.5f, cy = y + 0.08f;
        tube(r, cx, cy, 0.0f, 0.06f, 0.5f, 0.48f, 18, 18);
        tube(r, cx, cy, 0.06f, 0.34f, 0.4f, 0.38f, 18, 17, false);
        tube(r, cx, cy, 0.34f, 0.42f, 0.44f, 0.43f, 18, 18);
        for (u32 i = 0; i < 16; i += 2) {
            auto at = [&](u32 k) { return P3{ cx + 0.31f * cosine((float)k / 16.0f), cy + 0.31f * sine((float)k / 16.0f), 0.425f }; };
            quad(r, { cx, cy, 0.425f }, at(i), at(i + 1), at(i + 2), k_up, open ? 29 : 12);
        }
        for (u32 i = 0; i < 2; i++) tube(r, i ? x + 0.9f : x + 0.1f, cy, 0.4f, 1.12f, 0.035f, 0.03f, 8, 20);
        soft_box(r, x + 0.1f, cy - 0.025f, x + 0.9f, cy + 0.025f, 0.9f, 0.95f, 0.015f, 20);
        tube(r, cx, cy, 0.72f, 0.92f, 0.006f, 0.006f, 4, 12, false);
        tube(r, cx, cy, 0.56f, 0.72f, 0.06f, 0.08f, 8, 20);
        fine_roof(r, true, x + 0.02f, x + 0.98f, cy - 0.24f, cy + 0.24f, 1.1f, 0.36f, 0.07f, open ? 21 : 12, 20);
        draw_plant(r, 6, x + 1.05f, y + 0.35f, 0.0f, 0.7f, 0.8f, false, 0.0f);
    } else {                  // the garden gate
        for (u32 i = 0; i < 2; i++) {
            float a = i ? x + 0.94f : x - 0.22f;
            soft_box(r, a - 0.05f, y - 0.05f, a + 0.33f, y + 0.31f, 0.0f, 0.12f, 0.03f, 18);
            soft_box(r, a, y, a + 0.28f, y + 0.26f, 0.12f, 1.22f, 0.02f, 17);
            soft_box(r, a - 0.04f, y - 0.04f, a + 0.32f, y + 0.3f, 1.22f, 1.31f, 0.025f, 18);
            ball(r, { a + 0.14f, y + 0.13f, 1.42f }, 0.12f, 18, 10, 6);
            tube(r, a + 0.14f, y + 0.31f, 0.86f, 0.98f, 0.035f, 0.045f, 8, lit);
            ivy(r, false, y + 0.26f, i ? a : a + 0.28f, i ? a + 0.28f : a, 1.25f, 5u + 77u * i, 55);
            ivy(r, true, a + 0.28f, y, y + 0.26f, 1.2f, 9u + 41u * i, 30);
        }
        for (u32 i = 0; i < 9; i++) {      // the arch, of stones
            float t0 = 0.5f * (float)i / 9.0f, t1 = 0.5f * ((float)i + 0.94f) / 9.0f;
            auto at = [&](float t, float R, float d) { return P3{ x + 0.5f + R * cosine(t), y + d, 1.12f + 0.85f * R * sine(t) }; };
            float R = i == 4 ? 0.8f : 0.76f;
            quad(r, at(t0, 0.56f, 0.22f), at(t1, 0.56f, 0.22f), at(t1, R, 0.22f), at(t0, R, 0.22f), k_left, i == 4 ? sign : 18);
            P3 n0 = { cosine(t0), 0.0f, sine(t0) }, n1 = { cosine(t1), 0.0f, sine(t1) };
            quad(r, at(t0, R, 0.22f), at(t1, R, 0.22f), at(t1, R, 0.04f), at(t0, R, 0.04f), n0, n1, n1, n0, 18);
        }
        for (u32 i = 0; i < 7; i++) blossom(r, { x - 0.2f + 0.2f * (float)i + (i > 3 ? 0.1f : 0.0f), y + 0.3f, 1.14f + 0.05f * (float)(i % 3u) }, 0.045f, i & 1u ? 11 : 13, 0.0f);
    }
}

// The portal on the square, in a ring of stones.
void fine_heart(const Village& v, float x, float y, bool open, bool won) {
    IsoRoom& r = v.r;
    float cx = x + 0.5f, z = -2.1f * (1.0f - stands(v, x - 0.4f, y - 0.1f, x + 1.4f, y + 0.25f, 1.85f, 1.95f)), cz = 0.98f + z;
    soft_box(r, x - 0.6f, y - 0.2f, x + 1.6f, y + 0.6f, 0.0f, 0.07f, 0.02f, 18);
    soft_box(r, x - 0.45f, y - 0.14f, x + 1.45f, y + 0.44f, 0.07f, 0.15f, 0.02f, 18);
    for (u32 i = 0; i < 18; i++) {
        float t0 = (float)i / 18.0f, t1 = ((float)i + 0.93f) / 18.0f, R = (i & 1u) ? 0.88f : 0.84f;
        auto at = [&](float t, float q, float d) { return P3{ cx + q * cosine(t), y + d, cz + q * sine(t) }; };
        auto out = [&](float t) { return P3{ cosine(t), 0.0f, sine(t) }; };
        quad(r, at(t0, 0.66f, 0.3f), at(t1, 0.66f, 0.3f), at(t1, R - 0.03f, 0.3f), at(t0, R - 0.03f, 0.3f), k_left, 18);
        quad(r, at(t0, R - 0.03f, 0.3f), at(t1, R - 0.03f, 0.3f), at(t1, R, 0.26f), at(t0, R, 0.26f), k_left, k_left, out(t1), out(t0), 18);
        quad(r, at(t0, R, 0.26f), at(t1, R, 0.26f), at(t1, R, -0.06f), at(t0, R, -0.06f), out(t0), out(t1), out(t1), out(t0), 18);
        quad(r, at(t0, 0.66f, 0.3f), at(t1, 0.66f, 0.3f), at(t1, 0.62f, 0.1f), at(t0, 0.62f, 0.1f), out(t0) * -1.0f, out(t1) * -1.0f, out(t1) * -1.0f, out(t0) * -1.0f, 18);
        if (!(i % 3u)) {                                              // signs that glow
            P3 o = at((t0 + t1) / 2.0f, 0.755f, 0.304f);
            quad(r, o + P3{ -0.035f, 0, 0 }, o + P3{ 0, 0, 0.035f }, o + P3{ 0.035f, 0, 0 }, o + P3{ 0, 0, -0.035f }, k_left, !open ? 12 : won ? 6 : 26);
        }
    }
    if (open) hall_light_at(r.s, cx, y + 1.0f, 0.95f, 0.16f, 0.48f, 1.0f, 3.4f * unit(1.0f + z));
    portal_disc(r, cx, y + 0.12f, cz, 0.64f, open ? 22 : 3, open ? 22 : 12, open ? 22 : 3);
    r.s->portal[0] = cx;
    r.s->portal[1] = cz;
    r.s->who[0][3] = 0.64f;
}

// A Nybble, soft: two round halves on little feet, each with a face.
void fine_nybble(IsoRoom& r, float x, float y, float z0, u8 pal, u32 step, u32 tick) {
    float up = (step & 7u) >= 2 && (step & 7u) < 6 ? 0.06f : 0.0f;
    for (u32 i = 0; i < 2; i++) {
        float cx = x + (i ? 0.14f : -0.14f), cy = y + (i ? -0.09f : 0.09f), hop = step ? (i ? 0.06f - up : up) : 0.0f, z = z0 + 0.06f + hop;
        u8 own = i ? 13 : pal;
        for (u32 q = 0; q < 2; q++) ball(r, { cx + (q ? 0.055f : -0.055f), cy + 0.03f, z0 + 0.045f + (step && q == i ? hop : 0.0f) }, 0.04f, 20, 6, 4);
        const float at[7] = { 0.0f, 0.03f, 0.09f, 0.2f, 0.27f, 0.31f, 0.325f }, R[7] = { 0.07f, 0.115f, 0.14f, 0.138f, 0.115f, 0.065f, 0.0f };
        for (u32 j = 0; j < 6; j++)
            for (u32 k = 0; k < 10; k++) {
                float t0 = (float)k / 10.0f, t1 = (float)(k + 1) / 10.0f;
                float n0 = j ? (R[j - 1] - R[j + 1]) / (at[j + 1] - at[j - 1]) : -1.0f, n1 = j < 5 ? (R[j] - R[j + 2]) / (at[j + 2] - at[j]) : 9.0f;
                P3 a = { cosine(t0), sine(t0), 0.0f }, b = { cosine(t1), sine(t1), 0.0f }, o = { cx, cy, z + at[j] }, p = { cx, cy, z + at[j + 1] };
                quad(r, o + a * R[j], o + b * R[j], p + b * R[j + 1], p + a * R[j + 1], unit3({ a.x, a.y, n0 }), unit3({ b.x, b.y, n0 }), unit3({ b.x, b.y, n1 }), unit3({ a.x, a.y, n1 }), own);
            }
        const bool blink = (tick + i * 61u) % 190u < 6u;
        for (u32 q = 0; q < 2; q++) {
            float t = 0.17f + (q ? 0.07f : -0.07f), c = cosine(t), s = sine(t), w = 0.021f, h = blink ? 0.004f : 0.034f;
            P3 o = { cx + 0.145f * c, cy + 0.145f * s, z + 0.175f }, u = { -s, c, 0.0f }, out = { c, s, 0.0f };
            quad(r, o - u * w, o - k_up * h, o + u * w, o + k_up * h, out, 12);
            quad(r, o - u * (0.75f * w) - k_up * (0.7f * h), o + u * (0.75f * w) - k_up * (0.7f * h), o + u * (0.75f * w) + k_up * (0.7f * h), o - u * (0.75f * w) + k_up * (0.7f * h), out, 12);
        }
    }
}

// --- the water's edge --------------------------------------------------------------
// How high a bridge is at x, y: it rises from bank to bank.
float bridge_z(const HubDef& hd, float x, float y) {
    if (x < 0.0f || y < 0.0f) return 0.0f;
    i32 cx = (i32)x, cy = (i32)y, a = cx, b = cx + 1;
    if (map_at(hd, cx, cy) != '=') return 0.0f;
    while (map_at(hd, a - 1, cy) == '=') a--;
    while (map_at(hd, b, cy) == '=') b++;
    return 0.24f * sine(0.5f * (x - (float)a) / (float)(b - a));
}

void fine_bridge(const Village& v, i32 x, i32 y) {
    IsoRoom& r = v.r;
    float fx = (float)x, fy = (float)y;
    for (u32 i = 0; i < 6; i++) {
        float a = fx + (float)i / 6.0f, b = a + 0.15f, z = 0.04f + bridge_z(v.hd, (a + b) / 2.0f, fy + 0.5f);
        soft_box(r, a, fy + 0.02f, b, fy + 0.98f, z - 0.05f, z, 0.012f, 20);
    }
    for (u32 i = 0; i < 2; i++) {
        if (map_at(v.hd, x, i ? y + 1 : y - 1) != '~') continue;
        float b = i ? fy + 0.95f : fy + 0.03f;
        for (u32 q = 0; q < 4; q++) {
            float a = fx + 0.25f * (float)q, z0 = bridge_z(v.hd, a + 0.001f, fy + 0.5f), z1 = bridge_z(v.hd, a + 0.249f, fy + 0.5f);
            for (u32 h = 0; h < 2; h++) {
                float t = h ? 0.24f : 0.4f, w = h ? 0.012f : 0.022f;
                quad(r, { a, b - w, z0 + t }, { a + 0.25f, b - w, z1 + t }, { a + 0.25f, b + w, z1 + t }, { a, b + w, z0 + t }, k_up, 20);
                quad(r, { a, b + w, z0 + t }, { a + 0.25f, b + w, z1 + t }, { a + 0.25f, b + w, z1 + t - 2.0f * w }, { a, b + w, z0 + t - 2.0f * w }, k_left, 20);
            }
            if (!(q & 1u)) tube(r, a + 0.03f, b, SEA_Z, z0 + 0.44f, 0.026f, 0.022f, 6, 20);
        }
    }
}

void boat(IsoRoom& r, float x, float y, u32 tick) {
    float z = SEA_Z + 0.02f + 0.015f * cat_wave((float)(tick % 240u) / 120.0f);
    auto at = [&](float t, float s, float d) {       // along, across (-1 to 1), and 0 the rim, 1 the keel
        float q = 2.0f * t - 1.0f, w = 0.27f * (1.0f - q * q * q * q) + 0.01f;
        return P3{ x + 1.5f * t, y + s * w * (1.0f - 0.45f * d), z + (0.2f + 0.08f * q * q) * (1.0f - d) };
    };
    for (u32 i = 0; i < 8; i++) {
        float a = (float)i / 8.0f, b = (float)(i + 1) / 8.0f;
        for (u32 k = 0; k < 2; k++) {
            float s = k ? 1.0f : -1.0f;
            P3 n = { 0.0f, s, -0.15f };
            quad(r, at(a, s, 0.0f), at(b, s, 0.0f), at(b, s, 1.0f), at(a, s, 1.0f), n, 27);
            quad(r, at(a, 0.88f * s, 0.05f), at(b, 0.88f * s, 0.05f), at(b, 0.8f * s, 0.8f), at(a, 0.8f * s, 0.8f), n * -1.0f, 20);
            quad(r, at(a, s, 0.0f), at(b, s, 0.0f), at(b, 0.86f * s, 0.0f), at(a, 0.86f * s, 0.0f), k_up, 18);
        }
        quad(r, at(a, -0.8f, 0.8f), at(b, -0.8f, 0.8f), at(b, 0.8f, 0.8f), at(a, 0.8f, 0.8f), k_up, 20);
    }
    for (u32 i = 0; i < 2; i++) { P3 a = at(0.36f + 0.3f * (float)i, -0.9f, 0.3f), b = at(0.44f + 0.3f * (float)i, 0.9f, 0.3f); soft_box(r, a.x, a.y, b.x, b.y, a.z - 0.03f, a.z, 0.01f, 20); }
}

void fine_dock(IsoRoom& r, float x, float y) {
    for (u32 i = 0; i < 13; i++) {
        float b = y + 0.163f * (float)i, d = 0.03f * (float)((i * 7u) % 4u) / 4.0f;
        soft_box(r, x - 0.95f - d, b, x + 1.95f + d, b + 0.15f, -0.05f, 0.04f, 0.014f, 20);
    }
    for (u32 i = 0; i < 4; i++) {
        float px = i & 1u ? x + 2.0f : x - 1.0f, py = i & 2u ? y + 2.0f : y + 0.9f;
        tube(r, px, py, SEA_Z, 0.34f, 0.065f, 0.058f, 10, 20);
        tube(r, px, py, 0.18f, 0.24f, 0.072f, 0.072f, 10, 18, false);
    }
    float cx = x + 1.0f, cy = y + 0.7f;                   // the chair looks out over the water
    soft_box(r, cx, cy, cx + 0.5f, cy + 0.5f, 0.27f, 0.32f, 0.02f, 13);
    for (u32 i = 0; i < 4; i++) tube(r, cx + (i & 1u ? 0.46f : 0.04f), cy + (i & 2u ? 0.46f : 0.04f), 0.04f, 0.27f, 0.022f, 0.025f, 6, 13, false);
    for (u32 i = 0; i < 5; i++) tube(r, cx + 0.04f + 0.105f * (float)i, cy + 0.02f, 0.32f, 0.76f, 0.016f, 0.016f, 6, 13, false);
    soft_box(r, cx - 0.01f, cy - 0.015f, cx + 0.51f, cy + 0.05f, 0.72f, 0.82f, 0.02f, 13);
    soft_box(r, x - 0.75f, y + 0.15f, x - 0.15f, y + 0.6f, 0.04f, 0.3f, 0.02f, 20);
    for (u32 i = 0; i < 6; i++) soft_box(r, x - 0.7f + 0.085f * (float)i, y + 0.21f, x - 0.665f + 0.085f * (float)i, y + 0.54f, 0.28f, 0.42f + 0.02f * (float)(i % 3u), 0.008f, i % 3u == 1 ? 14 : i % 3u ? 27 : 12);
    barrel(r, x + 1.62f, y + 0.35f, 1.1f);
}

void fine_cell(const Village& v, i32 x, i32 y, u32 tick) {
    IsoRoom& r = v.r;
    const char c = map_at(v.hd, x, y);
    float fx = (float)x, fy = (float)y;
    u32 k = scatter((u32)x, (u32)y);
    const bool shown = in_view(v, fx + 0.5f, fy + 0.5f, true);
    if (c == '~' || c == '=') {
        if (shown) {
            const float w[4][3] = { { fx, fy, SEA_Z }, { fx + 1.0f, fy, SEA_Z }, { fx + 1.0f, fy + 1.0f, SEA_Z }, { fx, fy + 1.0f, SEA_Z } };
            if (add_face(r, w, 29, 255)) for (u32 i = 0; i < 4; i++) pack_normal(k_up, &r.s->v[r.s->nv - 4 + i].c[2]);
        }
        if (c == '=') fine_bridge(v, x, y);
        return;
    }
    const bool east = map_at(v.hd, x + 1, y) == '~' || map_at(v.hd, x + 1, y) == '=', south = map_at(v.hd, x, y + 1) == '~';
    if (east) { wall_x(r, fx + 1.0f, fy, fy + 1.0f, SEA_Z, 0.02f, 17); if (map_at(v.hd, x + 1, y) == '~') soft_box(r, fx + 0.88f, fy, fx + 1.03f, fy + 0.98f, -0.03f, 0.055f, 0.02f, 18); }
    if (south) { wall_y(r, fy + 1.0f, fx, fx + 1.0f, SEA_Z, 0.02f, 17); soft_box(r, fx, fy + 0.88f, fx + 0.98f, fy + 1.03f, -0.03f, 0.055f, 0.02f, 18); }
    const bool quay = c == ':' || c == 'F' || (c == 'L' && south), street = c == '.' || c == '-';
    if (shown) fine_ground(v, (u32)x, (u32)y, street ? 2 : quay ? 31 : 16);
    if (c == 'L') { fine_lamp(r, fx + 0.5f, fy + 0.5f); if (!quay && shown) grass(v, fx, fy, k * 977u + 5u, 8, tick); return; }
    if (street || quay) return;
    float wind = 0.022f * cat_wave((float)((tick + k * 13u) % 250u) / 125.0f);
    if (c == 'T') {
        float f = stands(v, fx + 0.1f, fy + 0.1f, fx + 0.9f, fy + 0.9f, 1.0f, 1.3f), s = 0.98f + 0.07f * (float)(k % 4u);
        u32 kind = k % 5u;
        tube(r, fx + 0.5f, fy + 0.5f, 0.0f, 0.6f * f, 0.065f, 0.045f, 6, 20, false);
        draw_plant(r, kind, fx + 0.5f, fy + 0.5f, 0.0f, s, s * f, (k & 1u) != 0, wind);
        if (shown) grass(v, fx, fy, k * 977u + 5u, 2, tick);
    } else if (c == 'H') draw_plant(r, 5, fx + 0.5f, fy + 0.5f, 0.0f, 1.05f, 1.0f, (k & 1u) != 0, wind);
    else if (c == '*') {
        if (!shown) return;
        static const u8 bloom[4] = { 7, 13, 11, 14 };
        u32 s = k * 131u + 7u;
        draw_plant(r, 6, fx + 0.3f, fy + 0.3f, 0.0f, 0.9f, 0.7f, (k & 1u) != 0, wind);
        for (u32 i = 0; i < 9; i++) {
            float a = fx + 0.1f + 0.8f * rnd(s), b = fy + 0.1f + 0.8f * rnd(s), h = 0.13f + 0.1f * rnd(s);
            blossom(r, { a + wind * 0.5f, b, h }, 0.055f, bloom[(i / 3u + k) % 4u], h);
        }
        grass(v, fx, fy, k * 977u + 5u, 6, tick);
    } else if (c >= 'a' && c <= 'z') {
        if (map_at(v.hd, x - 1, y) == c || map_at(v.hd, x, y - 1) == c) return;
        i32 w_ = 1, h_ = 1;
        while (map_at(v.hd, x + w_, y) == c) w_++;
        while (map_at(v.hd, x, y + h_) == c) h_++;
        u32 look = (u32)(c - 'a') * 5u + 1u;
        float h = house_height(look), f = stands(v, fx, fy, fx + (float)w_, fy + (float)h_, h, h + 0.72f);
        fine_house(r, fx, fy, (float)w_, (float)h_, look, f, tick);
    } else if (shown) grass(v, fx, fy, k * 977u + 5u, 3, tick);
}

// Only the lamps that reach this place, so not every vertex asks them all.
void lamps_near(IsoRoom& r, const float (*all)[2], u32 n, float x, float y, float reach) {
    r.nlamp = 0;
    for (u32 i = 0; i < n; i++) {
        float a = all[i][0] - x, b = all[i][1] - y;
        if (a * a + b * b < reach * reach) { r.lamp[r.nlamp][0] = all[i][0]; r.lamp[r.nlamp++][1] = all[i][1]; }
    }
}

void fine_village(const Village& v, u32 tick) {
    IsoRoom& r = v.r;
    grow_plants();
    light_ground(v);
    g_mid[0] = v.kx - v.ky;
    g_mid[1] = v.kx + v.ky;
    float all[24][2];
    const u32 n = r.nlamp;
    std::memcpy(all, r.lamp, sizeof all);
    for (i32 y = -8; y < (i32)v.hd.map_h + 12; y++)
        for (i32 x = -8; x < (i32)v.hd.map_w + 12; x++) {
            if (!in_view(v, (float)x + 0.5f, (float)y + 0.5f)) continue;
            lamps_near(r, all, n, (float)x + 1.0f, (float)y + 1.0f, 4.4f);
            fine_cell(v, x, y, tick);
        }
    if (in_view(v, 14.0f, 14.8f)) { lamps_near(r, all, n, 14.5f, 14.8f, 4.0f); boat(r, 13.6f, 14.7f, tick); }
    std::memcpy(r.lamp, all, sizeof all);
    r.nlamp = n;
    if (v.hd.place_count > 4) art_mosaic(r, (float)v.hd.place[4].x + 0.5f, (float)v.hd.place[4].y + 1.0f, v.e, true);
    add_top(r, v.kx - 30.0f, v.ky - 30.0f, v.kx + 30.0f, v.ky + 30.0f, SEA_Z - 0.03f, 29, 190);
}
