#version 450

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 bPos;
layout(location = 2) in uvec4 aCol;
layout(location = 3) in vec2 aUv;

layout(location = 0) flat out uint vPal;
layout(location = 1) out vec2 vUv;
layout(location = 2) out float vShade;
layout(location = 3) out float vUi;
layout(location = 4) out vec3 vWorld;   // M3i D161: the world position, for FS_lit's normal

layout(location = 5) out vec3 vNrm;     // D320: the normal of a round shape, or 0: then FS_lit takes the face's
layout(location = 6) out vec3 vFig;     // D322: the place on a figure (roomiso's round_part), of use where vUv.y > 1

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

void main() {
    vec3 p = mix(aPos, bPos, pc.params.x);
    vec4 clip;
    if (pc.params.z > 0.5) {
        clip = vec4(p.xy, 0.0, 1.0);
    } else {
        clip = ubo.vp * (pc.model * vec4(p, 1.0));
    }
    gl_Position = clip;
    vPal = aCol.x & 31u;
    vShade = float(aCol.y) / 255.0;
    vUv = aUv;
    vUi = pc.params.z;
    vFig = bPos;
    vNrm = vec3(0.0);
    if (aCol.z != 0u) {                       // two bytes, folded (roomiso's pack_normal)
        vec2 e = (vec2(aCol.zw) - 1.0) / 127.0 - 1.0;
        vNrm = vec3(e, 1.0 - abs(e.x) - abs(e.y));
        if (vNrm.z < 0.0) vNrm.xy = (1.0 - abs(e.yx)) * vec3(e.x < 0.0 ? -1.0 : 1.0, e.y < 0.0 ? -1.0 : 1.0, 0.0).xy;
        vNrm = normalize(vNrm);
    }
    vWorld = (pc.model * vec4(p, 1.0)).xyz;   // M3i D161: world position (UI ignores it)
}
