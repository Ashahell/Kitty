#version 450
// FS_text.frag — M3o D190: the font atlas path (PIPE_TEXT). The atlas
// (binding 2) is opaque white on transparent black, so the alpha test is the
// glyph mask: a pixel with no glyph texel is discarded, a lit texel takes the
// vertex's palette colour * shade * tint exactly as FS_ui paints a rect. The
// menu's glyphs are laid out on the 320x256 logical grid and drawn after the
// scene through the same clip-space UI path (pc.params.z > 0.5).

layout(location = 0) flat in uint vPal;
layout(location = 1) in vec2 vUv;
layout(location = 2) in float vShade;
layout(location = 3) in float vUi;

layout(location = 0) out vec4 fragColor;

layout(set = 0, binding = 0) uniform Ubo {
    mat4 vp;
    vec4 pal[32];
    vec4 params;
} ubo;

layout(set = 0, binding = 2) uniform sampler2D fonttex;

layout(push_constant) uniform Push {
    mat4 model;
    vec4 tint;
    vec4 params;
} pc;

// D341: from u = 1 on the glyph is type.cpp's: the texel's alpha is 1 on the pen's middle line and 32/255 less for
// each texel away. The whole part of u is the style: 1 regular, 2 bold, 3 and 4 the same without smooth edges.
float away(vec2 at) {                     // texels to the pen's middle, between the four nearest
    vec2 p = at * vec2(512.0, 384.0) - 0.5, f = fract(p), b = (floor(p) + 0.5) / vec2(512.0, 384.0), s = 1.0 / vec2(512.0, 384.0);
    float t = mix(texture(fonttex, b).a, texture(fonttex, b + vec2(s.x, 0.0)).a, f.x);
    float u = mix(texture(fonttex, b + vec2(0.0, s.y)).a, texture(fonttex, b + s).a, f.x);
    return (1.0 - mix(t, u, f.y)) * 255.0 / 32.0;
}

void main() {
    float cover = 1.0, px = max(abs(dFdx(vUv.x)) * 512.0, 1e-4);     // texels in a pixel
    if (vUv.x < 1.0) {                                               // the 8x8 font, in the texture's corner
        if (texture(fonttex, vUv * vec2(0.25, 0.125)).a < 0.5) discard;
    } else {
        float style = floor(vUv.x), wide = style == 2.0 || style == 4.0 ? 2.1 : style == 3.0 ? 1.4 : 1.55;
        cover = (wide - away(vec2(vUv.x - style, vUv.y))) / px + 0.5;
        if (style >= 3.0) cover = cover < 0.5 ? 0.0 : 1.0;
        if (cover <= 0.0) discard;
    }
    vec3 c = ubo.pal[vPal].rgb * vShade * pc.tint.rgb;
    fragColor = vec4(c, min(cover, 1.0));
}
