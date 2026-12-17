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
    fragColor = vec4(linear_to_srgb(lin), 1.0);
}