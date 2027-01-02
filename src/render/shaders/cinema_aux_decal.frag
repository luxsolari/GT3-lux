#version 450
// Paint on the ground (lane lines, kerb and grid markings) over the aux G-buffer's albedo. The course draws it as blended
// layers, which the G-buffer's own pass leaves out: without this the lamps light the bare road and at night, when they are
// all the light there is, the lines are gone. Writes the albedo alone, blended; the road under it keeps its normal and its
// material. Only on a surface: a see-through roof between a camera above it and the road painted the whole picture white.
layout(location = 0) in vec3 v_view_pos;
layout(location = 2) in vec2 v_uv;
layout(location = 4) in vec2 v_clip_info;
layout(location = 5) in float v_color_a;
layout(location = 6) in vec3 v_color_rgb;

layout(set = 2, binding = 0) uniform sampler2D u_tex;
layout(set = 2, binding = 1) uniform sampler2D u_depth; // the G-buffer's (reversed)

layout(set = 3, binding = 0) uniform AuxFragUniforms { // (cinema_aux.frag's)
    vec4 params;
    vec4 view_up; // xyz: world +Y in view space
    vec4 inv_res; // z: the vertex colour's factor on the albedo (0: not used)
    vec4 mat_diff; // xy: the projection's [3][2] and [2][2]
} u;

layout(location = 0) out vec4 o_alb;

void main() {
    // (the derivatives before any discard)
    vec3 n = cross(dFdx(v_view_pos), dFdy(v_view_pos));
    vec4 tex = texture(u_tex, v_uv);
    if (v_clip_info.x > 0.0 || v_clip_info.y > 0.0) discard;
    // What lies on the ground only, not a tree's edge or a sign in front of something else.
    if (abs(dot(n, u.view_up.xyz)) < 0.80 * length(n)) discard;
    // How far behind this layer's own plane the surface seen through it lies (before it: hidden).
    float under = u.mat_diff.x / max(texelFetch(u_depth, ivec2(gl_FragCoord.xy), 0).r + u.mat_diff.y, 1e-7);
    float ratio = under / max(-v_view_pos.z, 1e-3) - 1.0;
    if (abs(ratio) * abs(dot(n, v_view_pos)) > 0.12 * length(n)) discard;
    vec3 shade = u.inv_res.z > 0.0 ? v_color_rgb * u.inv_res.z : vec3(1.0);
    shade *= max(1.0, 0.75 / max(dot(shade, vec3(0.2126, 0.7152, 0.0722)), 0.05)); // (as the road under it)
    // Light paint only: painted shadows and tyre marks are blended layers too, and the beams must not sink into them.
    float light = smoothstep(0.22, 0.42, max(max(tex.r, tex.g), tex.b));
    o_alb = vec4(clamp(tex.rgb * shade, vec3(0.0), vec3(1.0)), clamp(tex.a * v_color_a, 0.0, 1.0) * light);
    if (o_alb.a < 0.004) discard;
}
