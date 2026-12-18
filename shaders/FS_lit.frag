#version 450

layout(location = 0) flat in uint vPal;
layout(location = 1) in vec2 vUv;   // declared with FS_flat's inputs; unused here
layout(location = 2) in float vShade; // vShade is ignored: L4's shade is the light, not the baked byte
layout(location = 3) in float vUi;
layout(location = 4) in vec3 vWorld;  // M3i D161: the world position, for the normal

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
    // D176: the fog. fogc.rgb is the fog colour as an sRGB constant, fogc.w its
    // amount (0 = no fog at all, the branch below never runs); fogd.x/y are the
    // distances toward the viewer where the fog starts and reaches that amount.
    vec4 fogc;
    vec4 fogd;
} ubo;

layout(push_constant) uniform Push {
    mat4 model;
    vec4 tint;
    vec4 params;
} pc;

// The exact IEC 61966-2-1 sRGB transfer functions, per channel (not pow(x, 2.2)):
// the 0.04045 / 0.0031308 thresholds, 12.92 below, 1.055 * x^(1/2.4) - 0.055 above.
vec3 srgb_to_linear(vec3 c) {
    vec3 lo = c / 12.92;
    vec3 hi = pow((c + vec3(0.055)) / 1.055, vec3(2.4));
    return mix(lo, hi, step(vec3(0.04045), c));
}
vec3 linear_to_srgb(vec3 c) {
    vec3 lo = c * 12.92;
    vec3 hi = 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055;
    return mix(lo, hi, step(vec3(0.0031308), c));
}

void main() {
    // The face normal from the world position (the M0 scene has no authored
    // normals; art bible §3.1 authoring comes with L4 art). The viewer is on the
    // +x +y +2z side (rv_build_vp), so V points toward the viewer.
    vec3 V = normalize(vec3(1.0, 1.0, 2.0));
    vec3 N = normalize(cross(dFdx(vWorld), dFdy(vWorld)));
    if (dot(N, V) < 0.0) N = -N;                    // always light the face we see
    // The top-left key light, in world space: with the visible faces +z (top),
    // +y (left) and +x (right) this gives top > left > right (§3.1).
    vec3 L = normalize(vec3(0.3, 0.6, 1.0));
    const float AMBIENT = 0.25;
    // Albedo: the palette colour taken as an sRGB constant, times the tint (also
    // sRGB), both into linear light.
    vec3 albedo = srgb_to_linear(ubo.pal[vPal].rgb) * srgb_to_linear(pc.tint.rgb);
    // D163: pc.params.y is 1.0 only under the debug key-off plant (0.0 else), so
    // a non-plant frame multiplies the key term by 1.0 — exactly D161's formula.
    float key = max(dot(N, L), 0.0) * (1.0 - pc.params.y);
    vec3 lin = albedo * (AMBIENT + (1.0 - AMBIENT) * key);
    // D168: the point lights, one diffuse term each. The count is a uniform, so
    // the loop's trip count comes from the profile (D165/D167) and with
    // ubo.lcount.x == 0 the body never runs and `lin` is exactly M3i's.
    int n = int(ubo.lcount.x);
    for (int i = 0; i < n; i++) {
        vec3 d = ubo.lpos[i].xyz - vWorld;
        float dist = length(d);
        // The windowed inverse-square falloff: 1/d^2 scaled by a window that
        // reaches 0 at the light's radius, so a fades smoothly to nothing
        // instead of being cut off. f*f moreover makes the window's shape
        // quadratic, keeping the falloff smooth at both ends.
        float f = clamp(1.0 - pow(dist / ubo.lpos[i].w, 4.0), 0.0, 1.0);
        float att = f * f / (dist * dist + 1.0);
        lin += albedo * ubo.lcol[i].rgb *
               (ubo.lcol[i].w * att * max(dot(N, d / max(dist, 1e-4)), 0.0));
    }
    // D177: the soft fog of art bible §2.1, mixed in linear light before the
    // sRGB conversion, so the colour moves the same way the palette does.
    // `d` grows toward the viewer, so the far corner (small `d`) gets the most
    // fog, nothing nearer than `d_near` is fogged, and the fog colour is an sRGB
    // constant taken into linear light like the palette.
    if (ubo.fogc.w > 0.0) {
        float d = dot(vWorld, V);                         // distance toward the viewer
        float t = clamp((ubo.fogd.x - d) / (ubo.fogd.x - ubo.fogd.y), 0.0, 1.0);
        lin = mix(lin, srgb_to_linear(ubo.fogc.rgb), ubo.fogc.w * t);
    }
    fragColor = vec4(linear_to_srgb(lin), 1.0);
}