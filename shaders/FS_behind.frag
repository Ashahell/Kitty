#version 450
// FS_behind.frag: D343: the outline of a figure behind something (PIPE_OUTLINE): a lighter shade of
// what stands before it there, or a darker one where that is light. Binding 3 is the picture without
// the figure (take_behind).

layout(location = 0) flat in uint vPal;      // VS_iso's, all four unused here
layout(location = 1) in vec2 vUv;
layout(location = 2) in float vShade;
layout(location = 3) in float vUi;

layout(location = 0) out vec4 fragColor;

layout(set = 0, binding = 3) uniform sampler2D behind;

void main() {
    // The mean around the place, so tiles and cobbles do not make the line spotted.
    vec2 size = vec2(textureSize(behind, 0)), d = 2.0 * size / vec2(320.0, 256.0);
    vec3 c = vec3(0.0);
    for (int y = -1; y <= 1; y++)
        for (int x = -1; x <= 1; x++) c += texture(behind, (gl_FragCoord.xy + vec2(x, y) * d) / size).rgb;
    c /= 9.0;
    bool light = dot(c, vec3(0.299, 0.587, 0.114)) > 0.5;
    fragColor = vec4(light ? c * 0.55 : mix(c, vec3(1.0), 0.5), 1.0);
}
