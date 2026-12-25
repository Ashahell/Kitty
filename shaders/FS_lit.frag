#version 450

layout(location = 0) flat in uint vPal;
layout(location = 1) in vec2 vUv;   // x = the light of the street lamps here, in the village (D319)
layout(location = 2) in float vShade; // vShade is ignored: L4's shade is the light, not the baked byte
layout(location = 3) in float vUi;
layout(location = 4) in vec3 vWorld;  // M3i D161: the world position, for the normal

layout(location = 5) in vec3 vNrm;    // D320: the normal of a round shape, or 0
layout(location = 6) in vec3 vFig;    // D322: on a figure's part: round it, along it (up), and how many go round

layout(location = 0) out vec4 fragColor;

layout(set = 0, binding = 0) uniform Ubo {
    mat4 vp;
    vec4 pal[32];
    vec4 params;
    // D167/D168: the point lights. A std140 block lets a shader declare a
    // shorter prefix of a larger buffer, and the other five shaders keep their
    // shorter block; only FS_lit names the point-light fields.
    vec4 lpos[4];   // xyz = world position, w = the radius it fades to nothing at
    vec4 lcol[4];   // rgb = linear colour, w = intensity
    vec4 lcount;    // x = how many of the four to use, y..w 0
    // D176: the fog. fogc.rgb is the fog colour in linear light (D289), fogc.w its
    // amount (0 = no fog at all, the branch below never runs); fogd.x/y are the
    // distances toward the viewer where the fog starts and reaches that amount.
    vec4 fogc;
    vec4 fogd;
    // D289: the palette in linear light, converted once a frame by update_ubo.
    vec4 pal_lin[32];
    // D318: the SMP Heart (RMood): at.xy = the room's origin in the world, at.z = the size of a cell,
    // at.w = 1 while it is on, 2 in the village, 3 in the detailed one (D320); portal.xy = its middle (x, z in cells), z = seconds, w = how many of `who`.
    vec4 at;
    vec4 portal;
    vec4 who[8];
} ubo;

layout(push_constant) uniform Push {
    mat4 model;
    vec4 tint;
    vec4 params;
} pc;

// The exact IEC 61966-2-1 sRGB transfer function, per channel (not pow(x, 1/2.2)):
// 12.92 below 0.0031308, 1.055 * x^(1/2.4) - 0.055 above.
vec3 linear_to_srgb(vec3 c) {
    vec3 lo = c * 12.92;
    vec3 hi = 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055;
    return mix(lo, hi, step(vec3(0.0031308), c));
}

float hash(vec2 c) { return fract(sin(dot(c, vec2(12.9898, 78.233))) * 43758.547); }
float noise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1.0, 0.0)), f.x), mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), f.x), f.y);
}
// 1 on the stone and less in the joint, `w` wide, around a stone of size s.
float joint(vec2 p, vec2 s, float w) {
    vec2 f = fract(p / s) * s;
    vec2 e = min(f, s - f);
    return clamp(min(e.x, e.y) / w, 0.0, 1.0);
}
// D318: the Heart's materials, by palette slot, after the picture Glimmer drew for Vulkan4AROS: floor slabs,
// bricks, planks, the portal. c = the place in cells, N = the face; `glow` is light of its own.
vec3 heart(vec3 c, vec3 N, vec3 base, out vec3 glow) {
    glow = vec3(0.0);
    bool top = N.z > 0.5;
    vec2 s = top ? c.xy : vec2(abs(N.x) > 0.5 ? c.y : c.x, c.z);      // along the face
    if (ubo.at.w > 1.5) {                                             // D319: the village
        if (vPal == 16u && ubo.at.w > 2.5) return mix(base * vec3(1.35, 1.5, 1.2), base * vec3(2.3, 2.1, 1.1), noise(c.xy * 1.7)) * (0.72 + 0.4 * noise(c.xy * 13.0) + 0.16 * noise(c.xy * 41.0));
        if (vPal == 16u) return base * (0.66 + 0.34 * noise(c.xy * 3.0)) * (0.8 + 0.4 * noise(c.xy * 14.0));
        if (vPal == 19u && ubo.at.w > 2.5) return mix(base * vec3(1.9, 2.3, 1.6), base * vec3(4.4, 3.8, 1.5), noise(c.xy * 2.3 + c.z)) * (0.85 + 0.3 * noise(s * 17.0));
        if (vPal == 19u) return base * (0.6 + 0.8 * noise(s * 9.0 + c.z * 7.0));                               // leaves
        if (vPal == 21u) {                                            // tiles, in rows down the roof
            float row = floor(c.z / 0.09), u = (abs(N.y) > abs(N.x) ? c.x : c.y) + 0.07 * mod(row, 2.0);
            return base * (0.72 + 0.5 * hash(vec2(floor(u / 0.14), row))) * mix(0.55, 1.0, joint(vec2(u, c.z), vec2(0.14, 0.09), 0.03));
        }
        if (vPal == 2u && top) {                                      // cobbles
            float row = floor(c.y / 0.2);
            vec2 b = vec2(c.x + 0.13 * mod(row, 2.0), c.y);
            return vec3(0.30, 0.28, 0.27) * (0.66 + 0.6 * hash(vec2(floor(b.x / 0.25), row))) * mix(0.3, 1.0, joint(b, vec2(0.25, 0.2), 0.05));
        }
        if (vPal == 29u && ubo.at.w > 2.5) {                          // calm water: long soft waves
            float t = ubo.portal.z, w = noise(vec2(c.x * 1.1 + t * 0.2, c.y * 1.9 - t * 0.12)), q = noise(vec2(c.x * 2.6 - t * 0.3, c.y * 4.3 + t * 0.1));
            glow = vec3(0.012, 0.035, 0.05) * (0.4 + w) + vec3(0.03, 0.05, 0.06) * smoothstep(0.74, 1.0, 0.5 * (w + q) + 0.18);
            return mix(base * vec3(0.5, 0.8, 0.95), base * vec3(0.8, 1.35, 1.3), 0.65 * w + 0.35 * q);
        }
        if (vPal == 29u) {                                            // the water, with a glitter
            float w = noise(vec2(c.x * 1.6 + ubo.portal.z * 0.25, c.y * 4.5));
            glow = vec3(0.03, 0.06, 0.09) * smoothstep(0.62, 0.9, w);
            return base * (0.7 + 0.5 * w);
        }
    } else if (vPal == 21u) return base * (0.42 + 0.16 * noise(s * 5.0)) * mix(0.6, 1.0, joint(s, vec2(1.0), 0.03));   // a block's top
    if (vPal == 16u || vPal == 31u) {                                 // slabs, two to a cell
        float m = (0.80 + 0.32 * hash(floor(c.xy * 2.0))) * (0.84 + 0.30 * noise(c.xy * 5.0 + 13.7));
        if (noise(c.xy * 8.0 + 31.0) > 0.80) m *= 0.84;               // stains
        return base * m * mix(0.16, 1.0, joint(c.xy, vec2(0.5), 0.035));
    }
    if (vPal == 17u && !top) {                                        // bricks, each row half a brick on
        float row = floor(s.y / 0.17);
        vec2 b = vec2(s.x + 0.21 * mod(row, 2.0), s.y);
        float m = (0.78 + 0.36 * hash(vec2(floor(b.x / 0.42), row))) * (0.86 + 0.28 * noise(s * 6.0));
        return base * m * mix(0.36, 1.0, joint(b, vec2(0.42, 0.17), 0.028));
    }
    if (vPal == 20u) return base * (0.74 + 0.4 * noise(vec2(s.x * 3.0, s.y * 22.0))) * mix(0.45, 1.0, joint(s, vec2(64.0, 0.12), 0.014));
    if (vPal == 22u) {                                                // the portal turns
        vec2 d = (c.xz - ubo.portal.xy) / ubo.who[0].w;
        float r = length(d), a = atan(d.y, d.x), t = ubo.portal.z;
        float w = sin(a * 3.0 + r * 9.0 - t * 1.6 + 0.8 * sin(a * 2.0 + r * 3.0 + t * 0.5));
        glow = mix(vec3(0.01, 0.07, 0.38), vec3(0.10, 0.46, 0.95), r * r) + vec3(0.30, 0.55, 0.60) * smoothstep(0.45, 1.0, w) * (0.35 + 0.65 * r);
        glow += vec3(0.25, 0.45, 0.5) * smoothstep(0.86, 0.97, r);
        return vec3(0.0);
    }
    if (vPal == 23u) { glow = base * 1.25; return vec3(0.0); }
    if (vPal >= 16u && vPal < 24u) return base * (0.88 + 0.22 * noise(s * 7.0));
    glow = base * 0.22;                                               // what one plays with stays easy to see
    return base;
}

// D321: the detailed village's surfaces. `h` is their relief in cells, which main turns into light and shade; `gloss` how much
// they shine; `px` a pixel's size in cells: what is finer than that fades away. vUv.y is 1 on a plastered wall.
float grain(vec2 p, float px, float period) { return mix(0.5, noise(p / period), clamp(1.6 - 0.8 * px / period, 0.0, 1.0)); }

// Stones of size s laid in rows, each moved on by `shift`: x = 0 in the joint to 1 on the stone, y = the stone's own number.
vec2 stones(vec2 p, vec2 s, float shift, float w) {
    float row = floor(p.y / s.y);
    vec2 b = vec2(p.x + shift * mod(row, 2.0), p.y), id = vec2(floor(b.x / s.x), row), f = b - vec2(id.x, row) * s, e = min(f, s - f);
    float round_ = 0.35 * w * (hash(id + 3.7) - 0.5);                  // no two joints quite alike
    return vec2(smoothstep(0.0, w, min(e.x, e.y) + round_ - 0.12 * w), hash(id));
}

vec3 bricks(vec2 s, float px, vec3 base, out float h) {
    vec2 b = stones(s, vec2(0.30, 0.125), 0.15, 0.022);
    float g = grain(s, px, 0.035), chip = smoothstep(0.62, 0.9, noise(s * 11.0 + b.y * 9.0));
    h = 0.016 * b.x - 0.007 * chip * b.x + 0.004 * g;
    vec3 stone = base * mix(vec3(0.72, 0.74, 0.8), vec3(1.32, 1.18, 1.0), b.y) * (0.78 + 0.42 * g) * (1.0 - 0.18 * chip);
    return mix(base * vec3(0.52, 0.5, 0.47) * (0.8 + 0.4 * g), stone, b.x);
}

vec3 surface(vec3 c, vec3 N, vec3 base, float px, out float h, out float gloss) {
    h = 0.0;
    gloss = 0.03;
    bool top = N.z > 0.5;
    vec2 s = top ? c.xy : vec2(abs(N.x) > 0.5 ? c.y : c.x, c.z);
    float damp = top ? 0.0 : smoothstep(0.42, 0.02, c.z + 0.16 * noise(s * 5.0)) * step(0.0, c.z);     // green and dirt near the ground
    const vec3 MOSS = vec3(0.055, 0.085, 0.022);
    if (vPal == 17u && !top) {
        vec3 o = bricks(s, px, base * 1.12, h);
        float run = noise(vec2(s.x * 7.0, s.y * 0.7)) * smoothstep(0.35, 0.8, noise(s * 1.7));          // rain has run down
        return mix(o * (1.0 - 0.3 * run), MOSS, 0.55 * damp * noise(s * 13.0 + 4.0));
    }
    if (vPal == 18u && vUv.y > 0.5) {                                 // plaster, fallen off here and there
        float g = grain(s, px, 0.03), big = noise(s * 2.1 + 7.3), hole = 0.62 * noise(s * 2.6 + 31.7) + 0.38 * noise(s * 8.0);
        float bare = smoothstep(0.665, 0.69, hole + 0.13 * damp), rim = smoothstep(0.62, 0.665, hole + 0.13 * damp) - bare, hb;
        float crack = 1.0 - smoothstep(0.0, 0.012 + 0.6 * px, abs(noise(s * 3.1 + 0.25 * noise(s * 9.0)) - 0.5) * 0.35);
        crack *= smoothstep(0.5, 0.72, noise(s * 1.3 + 19.0));
        vec3 o = base * (0.86 + 0.2 * big) * (0.88 + 0.24 * g) * mix(vec3(1.0), vec3(0.86, 0.78, 0.66), 0.8 * noise(vec2(s.x * 6.0, s.y * 0.8)) * noise(s * 1.9 + 3.0));
        o *= 1.0 - 0.45 * crack;
        o = mix(o, base * vec3(0.62, 0.52, 0.43) * 0.9, 0.6 * damp) * (1.0 + 0.12 * rim);
        vec3 under = bricks(s, px, vec3(0.30, 0.155, 0.10), hb);
        h = mix(0.026 + 0.005 * g + 0.006 * big - 0.008 * crack, 0.55 * hb, bare);
        return mix(o, under, bare);
    }
    if (vPal == 18u) {                                                // cut stone
        float g = grain(c.xy + c.z * 1.7, px, 0.028), v = noise((c.xy + c.zx) * 6.0);
        h = 0.005 * g + 0.004 * v;
        return mix(base * (0.76 + 0.3 * g) * (0.86 + 0.26 * v), MOSS * 1.6, 0.5 * damp * v);
    }
    if (vPal == 21u) {                                                // clay tiles: round, each over the one below
        vec2 T = vec2(0.115, 0.092);
        float row = floor(c.z / T.y), u = (abs(N.y) > abs(N.x) ? c.x : c.y) + 0.5 * T.x * mod(row, 2.0), i = floor(u / T.x);
        float fu = fract(u / T.x), fz = fract(c.z / T.y), id = hash(vec2(i, row)), g = grain(vec2(u, c.z * 1.6), px, 0.026);
        float arch = 1.0 - 4.0 * (fu - 0.5) * (fu - 0.5), lip = smoothstep(0.0, 0.16, fz - 0.10 * (1.0 - arch));
        h = 0.021 * sqrt(max(arch, 0.0)) + 0.016 * (1.0 - fz) * lip + 0.004 * g;
        vec3 o = base * mix(vec3(0.66, 0.6, 0.62), vec3(1.32, 1.12, 0.92), id) * (0.8 + 0.36 * g) * mix(0.42, 1.0, lip) * mix(0.62, 1.0, smoothstep(0.0, 0.35, arch));
        float old = smoothstep(0.56, 0.78, noise(vec2(u, c.z) * 3.3 + 11.0) * 0.7 + 0.4 * noise(vec2(u, c.z) * 17.0));
        gloss = 0.05;
        return mix(o, mix(MOSS * 1.5, vec3(0.30, 0.29, 0.20), step(0.8, id)) * (0.7 + 0.6 * g), 0.6 * old);
    }
    if (vPal == 20u) {                                                // planks with grain, knots and nails
        vec2 q = top && abs(N.z) > 0.97 ? c.yx : s;                   // floors have their boards along y's rows
        if (top && N.z <= 0.97) q = vec2(abs(N.y) > abs(N.x) ? c.x : c.y, c.z);
        float W = 0.105, row = floor(q.y / W), f = fract(q.y / W), id = hash(vec2(row, 5.0));
        vec2 k = vec2(q.x * 2.2 + id * 37.0, (f - 0.3 - 0.4 * id) * 1.7);
        float knot = length(vec2(fract(k.x) - 0.5, k.y)) + 2.0 * step(0.22, hash(vec2(floor(k.x), row))), ring = noise(vec2(q.x * 2.0 + id * 9.0, f * 5.0 + 0.35 / (0.12 + knot)));
        float fibre = grain(vec2(q.x * 0.13, q.y) + id, px, 0.011), seam = smoothstep(0.0, 0.10 + 1.2 * px / W * 0.3, min(f, 1.0 - f));
        if (!top) seam = mix(0.8, 1.0, seam);                         // a beam has no boards; a door only a hint of them
        h = 0.013 * seam + 0.005 * ring + 0.003 * fibre;
        vec3 o = base * (0.72 + 0.5 * id) * (0.74 + 0.4 * ring) * (0.82 + 0.34 * fibre) * mix(0.36, 1.0, seam);
        return mix(o * 0.42, o, smoothstep(0.05, 0.17, knot));
    }
    if (vPal == 2u && top) {                                          // cobbles, domed and worn
        vec2 b = stones(c.xy, vec2(0.25, 0.2), 0.125, 0.05 + 0.6 * px);
        float g = grain(c.xy, px, 0.03), wet = smoothstep(0.55, 0.8, noise(c.xy * 0.9 + 5.0));
        h = 0.017 * b.x + 0.004 * g + 0.004 * b.y;
        vec3 o = mix(vec3(0.23, 0.232, 0.25), vec3(0.40, 0.35, 0.305), b.y) * (0.74 + 0.44 * g) * (1.0 - 0.25 * wet);
        vec3 gap = mix(vec3(0.085, 0.07, 0.055), MOSS * 1.3, smoothstep(0.52, 0.76, noise(c.xy * 1.3)));
        gloss = 0.05 + 0.22 * wet * b.x;
        return mix(gap * (0.7 + 0.6 * g), o, b.x);
    }
    if (vPal == 31u && top) {                                         // slabs with worn edges, cracks and moss
        vec2 id = floor(c.xy * 2.0), b = stones(c.xy, vec2(0.5), 0.0, 0.04);
        float g = grain(c.xy, px, 0.032), big = noise(c.xy * 4.3 + 13.7), tilt = hash(id + 8.0);
        float crack = 1.0 - smoothstep(0.0, 0.010 + 0.5 * px, abs(noise(c.xy * 3.7 + 0.3 * noise(c.xy * 11.0) + tilt * 9.0) - 0.5) * 0.27);
        crack *= step(0.66, tilt) * b.x;
        float pit = smoothstep(0.72, 0.86, noise(c.xy * 23.0)) * clamp(1.6 - 18.0 * px, 0.0, 1.0);
        h = 0.02 * b.x + 0.005 * g + 0.008 * big - 0.012 * crack - 0.006 * pit;
        vec3 o = base * mix(vec3(0.76, 0.79, 0.86), vec3(1.14, 1.06, 0.95), b.y) * (0.8 + 0.3 * big) * (0.82 + 0.34 * g) * (1.0 - 0.5 * crack) * (1.0 - 0.22 * pit);
        vec3 gap = mix(base * 0.22, MOSS * 1.3, smoothstep(0.55, 0.78, noise(c.xy * 1.1 + 4.0)));
        gloss = 0.05 + 0.08 * tilt;
        return mix(gap, o, b.x);
    }
    if (vPal == 16u) {                                                // grass: tufts, blades, clover and bare earth
        float tuft = noise(c.xy * 6.5), big = noise(c.xy * 1.7);
        vec2 lean = c.xy + 0.05 * vec2(tuft, big);
        float blade = grain(vec2(lean.x + lean.y, (lean.x - lean.y) * 2.6), px * 1.8, 0.06);
        float bare = smoothstep(0.68, 0.86, noise(c.xy * 2.4 + 23.0) + 0.08 * (blade - 0.5));
        h = (0.007 * blade + 0.030 * tuft) * (1.0 - 0.8 * bare);
        vec3 o = mix(base * vec3(1.05, 1.25, 1.0), base * vec3(2.5, 2.2, 1.05), 0.55 * big + 0.45 * tuft) * (0.72 + 0.5 * blade);
        o = mix(o, base * vec3(0.8, 1.35, 1.1), 0.6 * smoothstep(0.6, 0.75, noise(c.xy * 4.1 + 51.0)));
        return mix(o, vec3(0.20, 0.135, 0.075) * (0.7 + 0.6 * blade), 0.8 * bare);
    }
    return base;
}

// D322: what covers the figures in the detailed village: scales, fins and hair, by vUv.y. M bends with it; `sheen` is hair's
// own shine, which lies across the strands.
vec3 covering(vec3 base, vec3 K, vec3 V, inout vec3 M, out float gloss, out float sheen) {
    vec3 T = normalize(vec3(0.0, 0.0, 1.0) - M * M.z + 1e-4), B = cross(T, M);     // up the part, and round it
    float n = vFig.z, px = max(fwidth(vFig.y), 1e-3);
    sheen = 0.0;
    if (vUv.y < 2.5) {                                                // scales, each lying over the one below it
        float row = floor(vFig.y), v = vFig.y - row, u = vFig.x + 0.5 * mod(row, 2.0), x = fract(u) - 0.5;
        float edge = 0.62 * (1.0 - sqrt(max(1.0 - 3.6 * x * x, 0.0)));
        if (v < edge) { row -= 1.0; v += 1.0; u += 0.5; x = fract(u) - 0.5; edge = 0.62 * (1.0 - sqrt(max(1.0 - 3.6 * x * x, 0.0))); }
        float low = v - edge, id = hash(vec2(mod(floor(u), n), row)), over = v - 1.0 - 0.62 * (1.0 - sqrt(max(1.0 - 3.6 * (0.5 - abs(x)) * (0.5 - abs(x)), 0.0)));
        float rim = 1.0 - smoothstep(0.05, 0.12 + 0.6 * px, low), shade = smoothstep(-0.05, -0.42, over);
        M = normalize(M + B * x * 0.75 + T * (0.30 - 0.55 * low));
        gloss = 0.32;
        vec3 o = base * mix(vec3(0.72, 0.62, 0.9), vec3(1.12, 1.35, 1.2), id) * mix(0.42, 1.0, shade);
        o = mix(o, base * vec3(1.15, 1.9, 2.2) + vec3(0.05, 0.04, 0.02), 0.55 * rim);
        return o + vec3(0.02, 0.07, 0.09) * pow(1.0 - clamp(dot(M, V), 0.0, 1.0), 2.0);       // a shimmer at the sides
    }
    if (vUv.y > 3.5) {                                                // a fin: rays with thin skin between them
        float x = fract(vFig.x * 0.75) - 0.5, ray = 1.0 - smoothstep(0.10, 0.30, abs(x));
        M = normalize(M + B * x * 0.9);
        gloss = 0.12;
        return base * mix(vec3(0.95, 1.5, 1.6), vec3(0.62, 0.45, 0.5), ray);
    }
    // hair: strands in locks, with roots and ends a little darker
    float wave = 0.55 * sin(vFig.y * 0.33 + 0.9 * floor(vFig.x / 5.0)), u = vFig.x + wave;
    float lock = noise(vec2(u * 0.33, vFig.y * 0.05)), strand = noise(vec2(u * 1.05, vFig.y * 0.06 + 7.0)), hair = noise(vec2(u * 2.7, vFig.y * 0.09 + 3.0));
    float d = 0.4;
    float turn = (noise(vec2((u + d) * 1.05, vFig.y * 0.06 + 7.0)) - noise(vec2((u - d) * 1.05, vFig.y * 0.06 + 7.0))) + 0.8 * (noise(vec2((u + 1.0) * 0.33, vFig.y * 0.05)) - noise(vec2((u - 1.0) * 0.33, vFig.y * 0.05)));
    M = normalize(M - B * turn * 1.5);
    gloss = 0.0;
    float th = dot(T, normalize(K + V)) + 0.16 * (strand - 0.5) - 0.10;
    sheen = pow(max(1.0 - th * th, 0.0), 26.0) * (0.35 + 0.9 * hair);
    float part = smoothstep(0.24, 0.5, strand) * smoothstep(0.12, 0.42, lock);
    return base * mix(vec3(0.50, 0.38, 0.26), vec3(1.18, 1.12, 1.02), part) * (0.84 + 0.36 * hair);
}

void main() {
    // The face normal from the world position (the M0 scene has no authored
    // normals; art bible §3.1 authoring comes with L4 art). The viewer is on the
    // +x +y +2z side (rv_build_vp), so V points toward the viewer.
    vec3 V = normalize(vec3(1.0, 1.0, 2.0));
    vec3 P = vWorld;
    if (ubo.at.w > 1.5) {                           // the village is drawn less deep than it is (roomiso's put): back
        float d = 2.0 * (P.x + P.y + 2.0 * P.z) - 15.0;
        P -= (15.0 - d) * 0.13196580 * vec3(1.0, 1.0, 0.8944272);
    }
    vec3 N = normalize(cross(dFdx(P), dFdy(P)));
    if (dot(N, V) < 0.0) N = -N;                    // always light the face we see
    // The top-left key light, in world space: with the visible faces +z (top),
    // +y (left) and +x (right) this gives top > left > right (§3.1).
    bool fine = ubo.at.w > 2.5, round_ = dot(vNrm, vNrm) > 0.25;
    vec3 M = round_ ? normalize(vNrm) : N;          // what the light sees; N stays the face
    vec3 L = normalize(vec3(0.3, 0.6, 1.0));
    const float AMBIENT = 0.25;
    // Albedo: the palette colour times the tint, both in linear light (draw_one's
    // tint is always white).
    vec3 albedo = ubo.pal_lin[vPal].rgb * pc.tint.rgb;
    // D163: pc.params.y is 1.0 only under the debug key-off plant (0.0 else), so
    // a non-plant frame multiplies the key term by 1.0 — exactly D161's formula.
    float key = max(dot(N, L), 0.0) * (1.0 - pc.params.y);
    vec3 lin;
    if (ubo.at.w > 0.5) {
        vec3 c = vec3(P.xy - ubo.at.xy, P.z) / ubo.at.z, glow;
        bool town = ubo.at.w > 1.5;
        float relief = 0.0, gloss = -1.0, sheen = 0.0;
        if (fine && ((vPal >= 16u && vPal <= 18u) || vPal == 20u || vPal == 21u || vPal == 31u || vPal == 2u)) {
            vec3 X = dFdx(P), Y = dFdy(P);
            glow = vec3(0.0);
            albedo = surface(c, N, albedo, length(X) / ubo.at.z, relief, gloss);
            relief *= ubo.at.z;
            vec3 a = cross(Y, M), b = cross(M, X);                    // the relief bends the normal
            float det = dot(X, a);
            vec3 bend = sign(det) * (dFdx(relief) * a + dFdy(relief) * b) / max(abs(det), 1e-7);
            M = normalize(M - bend * min(1.0, 1.1 / max(length(bend), 1e-4)));
        } else if (fine && vUv.y > 1.5) {
            albedo = covering(albedo, normalize(vec3(-0.5, 0.55, 1.0)), V, M, gloss, sheen);
            glow = albedo * 0.16;
        } else albedo = heart(c, N, albedo, glow);
        // A warm light from the upper left, a weak cool one from the sky. On the floor the vertex shade says how
        // much of the light the walls let through, elsewhere it is a little darker near the ground.
        key = max(dot(N, normalize(vec3(-0.5, 0.55, 1.0))), 0.0) * (1.0 - pc.params.y);
        float open = 1.0;
        if (town ? N.z > 0.9 && c.z < 0.07 && c.z > -0.1 : vPal == 16u) {
            open = vShade;
            for (int i = 0; i < int(ubo.portal.w); i++) {             // the shadows of Kitty and the clones
                vec2 d = c.xy - ubo.who[i].xy, along = vec2(0.5, -0.55);
                float q = clamp(dot(d, along) / dot(along, along), 0.0, 1.15);
                open *= mix(0.38, 1.0, smoothstep(0.12, 0.26, length(d - along * q)));
            }
        } else if (N.z < 0.5) open = 0.62 + 0.38 * clamp(c.z * 2.2, 0.0, 1.0);
        lin = glow + albedo * vec3(1.0, 0.60, 0.27) * vUv.x + albedo * (vec3(0.085, 0.092, 0.125) * (0.45 + 0.55 * open) + vec3(0.92, 0.77, 0.60) * key * open * open * (town ? 0.62 : 1.0));
        if (fine) {                                                   // D320: softer light for the detailed village
            vec3 K = normalize(vec3(-0.5, 0.55, 1.0)), H = normalize(K + V);
            bool leaf = vPal == 19u || vPal == 16u, ground = N.z > 0.9 && c.z < 0.07 && c.z > -0.1;
            float lit = max(dot(M, K), 0.0), o = ground ? open : leaf ? vShade : open;
            if (leaf && !ground) lit = 0.35 * lit + 0.65 * clamp(0.5 + 0.5 * dot(M, K), 0.0, 1.0) * o;      // light comes through leaves
            vec3 sky = mix(vec3(0.10, 0.075, 0.06), vec3(0.13, 0.15, 0.215), 0.5 + 0.5 * M.z) * (0.4 + 0.6 * o);
            float shine = gloss >= 0.0 ? gloss : vPal == 29u ? 0.22 : vPal == 12u ? 0.5 : vPal == 31u || vPal == 2u ? 0.14 : 0.03;
            vec3 R = M;
            if (vPal == 29u) R = normalize(vec3(noise(c.xy * vec2(5.0, 11.0) + ubo.portal.z * 0.5) - 0.5, noise(c.yx * vec2(9.0, 5.0) - ubo.portal.z * 0.4) - 0.5, 2.2));
            float edge = pow(1.0 - clamp(dot(M, V), 0.0, 1.0), 3.0);
            lin = glow + albedo * (vec3(1.0, 0.60, 0.27) * vUv.x + sky + vec3(0.95, 0.77, 0.56) * 0.78 * lit * o * (ground ? o : 1.0))
                + shine * vec3(1.0, 0.86, 0.66) * pow(max(dot(R, H), 0.0), 40.0) * o
                + sheen * vec3(0.34, 0.27, 0.15) * o
                + (round_ && !ground ? 0.05 * edge * vec3(0.55, 0.7, 1.0) * o : vec3(0.0));
            lin = lin * 1.28 / (1.0 + 0.22 * lin);
        }
    } else lin = albedo * (AMBIENT + (1.0 - AMBIENT) * key);
    // D168: the point lights, one diffuse term each. The count is a uniform, so
    // the loop's trip count comes from the profile (D165/D167) and with
    // ubo.lcount.x == 0 the body never runs and `lin` is exactly M3i's.
    int n = int(ubo.lcount.x);
    for (int i = 0; i < n; i++) {
        vec3 d = ubo.lpos[i].xyz - P;
        float dist = length(d);
        // The windowed inverse-square falloff: 1/d^2 scaled by a window that
        // reaches 0 at the light's radius, so a fades smoothly to nothing
        // instead of being cut off. f*f moreover makes the window's shape
        // quadratic, keeping the falloff smooth at both ends.
        float q = dot(d, d) / (ubo.lpos[i].w * ubo.lpos[i].w);
        float f = clamp(1.0 - q * q, 0.0, 1.0);   // q * q = (dist / radius)^4
        float att = f * f / (dist * dist + 1.0);
        lin += albedo * ubo.lcol[i].rgb *
               (ubo.lcol[i].w * att * max(dot(M, d / max(dist, 1e-4)), 0.0));
    }
    // D177: the soft fog of art bible §2.1, mixed in linear light before the
    // sRGB conversion, so the colour moves the same way the palette does.
    // `d` grows toward the viewer, so the far corner (small `d`) gets the most
    // fog, nothing nearer than `d_near` is fogged, and the fog colour
    // comes in linear light like the palette.
    if (ubo.fogc.w > 0.0) {
        float d = dot(vWorld, V);                         // distance toward the viewer
        float t = clamp((ubo.fogd.x - d) / (ubo.fogd.x - ubo.fogd.y), 0.0, 1.0);
        lin = mix(lin, ubo.fogc.rgb, ubo.fogc.w * t);
    }
    fragColor = vec4(linear_to_srgb(lin), 1.0);
}