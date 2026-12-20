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

void main() {
    if (texture(fonttex, vUv).a < 0.5) discard;
    vec3 c = ubo.pal[vPal].rgb * vShade * pc.tint.rgb;
    fragColor = vec4(c, 1.0);
}
