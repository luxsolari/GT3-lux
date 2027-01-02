#version 450
// The cars' emissive light, added to the HDR scene.
layout(location = 0) in vec3 v_world;
layout(location = 1) in vec3 v_normal;
layout(location = 2) in vec2 v_uv;
layout(location = 3) in vec4 v_color;
layout(location = 4) in float v_fwd_dot;

layout(location = 0) out vec4 o_hdr;

layout(set = 2, binding = 0) uniform sampler2D u_tex;

layout(set = 3, binding = 0) uniform EmissiveFragUBO {
    vec4 cam_pos;   // xyz = eye world pos, w = mode (0 = lamp lens, 1 = additive car glow, 2 = the scenery's glow map, 3 = a lamp of the scenery's the game recolors: params.y its vertex colors' scale, 4 = its baked lights: the same, 5 = a car's shape beside a lamp without a lens: `lamps`)
    vec4 emission;  // rgb = mat.emission + mat.lamp_emission * item.lamp, w = alpha reference (< 0: off)
    vec4 params;    // x = tint, y = alpha, z = inv_scale, w = how many lamps
    vec4 cull_info; // x = cull (0=none, +1=back, -1=front), y = textured (0/1), z = alpha_blend (0/1), w = ray tracing on
    vec4 lamps[8];  // xyz = world place, w = strength
} u;

void main() {
    // With ray tracing on (cull_info.w) the lamps take its calibration below; off, they are drawn as without it.
    bool rt_on = u.cull_info.w > 0.5;
    // The model's own back-face culling, so single-sided recessed lamp housings do not show through the body.
    // (the scenery's lights and the bare lamps' pictures always: a sign's back would shine through its building)
    bool culled = rt_on || u.cam_pos.w > 1.5;
    if (culled && u.cull_info.x > 0.5 && !gl_FrontFacing) discard;
    if (culled && u.cull_info.x < -0.5 && gl_FrontFacing) discard;

    if (u.cam_pos.w > 4.5) {
        // The red of the picture around a lamp that is on, where it faces back: what the lens would be.
        float near = 0.0;
        for (int i = 0; i < int(u.params.w + 0.5); ++i)
            near = max(near, u.lamps[i].w * (1.0 - smoothstep(0.05, 0.14, distance(v_world, u.lamps[i].xyz))));
        vec4 c = u.cull_info.y > 0.5 ? texture(u_tex, v_uv) : vec4(1.0);
        if (near <= 0.0 || (u.emission.w >= 0.0 && c.a * v_color.a <= u.emission.w)) discard;
        c.rgb *= u.emission.rgb;
        if (u.params.y > 0.0) c.rgb = clamp(c.rgb * v_color.rgb * u.params.y, 0.0, 1.0);
        float most = max(max(c.r, c.g), c.b);
        float red = clamp(((c.r - max(c.g, c.b) * 1.45) / max(most, 0.02)) * 2.5, 0.0, 1.0) * smoothstep(0.1, 0.7, most);
        c.gb *= 1.0 - 0.75 * red; // (bright red light would wash out to pink)
        float back = 1.0, toward = 1.0;
        if (dot(v_normal, v_normal) > 1e-6) { // (an unlit picture may have no normals)
            vec3 n = normalize(gl_FrontFacing ? v_normal : -v_normal);
            back = 1.0 - smoothstep(-0.15, 0.25, gl_FrontFacing ? v_fwd_dot : -v_fwd_dot);
            toward = max(dot(n, normalize(u.cam_pos.xyz - v_world)), 0.0);
        }
        float k = near * red * back;
        o_hdr = vec4(pow(c.rgb, vec3(1.5)) * (k * (1.2 + 2.8 * pow(toward, 0.8)) * u.params.z * u.params.x), 0.85 * k);
        return;
    }
    if (u.cam_pos.w > 1.5) {
        vec4 g = texture(u_tex, v_uv);
        if (u.cam_pos.w > 3.5) {
            // Where the picture is as bright as a light (scene/surface_maps.h kBakedLightFrom), by how much; the rest of
            // the surface is only lit, and stays as it is.
            float a = clamp(g.a * v_color.a, 0.0, 1.0);
            if (u.emission.w >= 0.0 && a <= u.emission.w) discard;
            g.rgb = clamp(g.rgb * v_color.rgb * (u.params.y / max(u.params.z, 1e-3)), 0.0, 1.0);
            float share = smoothstep(0.5, 0.95, max(max(g.r, g.g), g.b));
            o_hdr = vec4(pow(g.rgb, vec3(2.2)) * (share * u.params.x * (u.cull_info.z > 0.5 ? a : 1.0)), 0.0);
            return;
        }
        if (u.cam_pos.w > 2.5) g = clamp(g * v_color * u.params.y, 0.0, 1.0), g.rgb *= g.a;
        o_hdr = vec4(pow(g.rgb, vec3(2.2)) * u.params.x, 0.0);
        return;
    }

    vec4 t = u.cull_info.y > 0.5 ? texture(u_tex, v_uv) : vec4(1.0);
    float alpha = clamp(t.a * v_color.a, 0.0, 1.0);
    if (u.emission.w >= 0.0 && (rt_on ? alpha : t.a * v_color.a) <= u.emission.w) discard;
    bool alpha_blend = rt_on && (u.cull_info.z > 0.5);
    if (alpha_blend && alpha <= 0.01) discard;

    if (u.cam_pos.w > 0.5) {
        // Additive car glows (brake rotors, exhaust flames).
        vec3 base = max(t.rgb * v_color.rgb * u.params.x, vec3(0.0));
        float a = clamp(t.a * v_color.a * u.params.y, 0.0, 1.0);
        vec3 hdr = pow(base, vec3(2.2)) * (5.5 * a);
        o_hdr = vec4(hdr, 0.0); // (a: how much of the picture under it the light covers; a glow only adds)
        return;
    }

    vec3 n_em = normalize(v_normal);
    float fwd_dot = v_fwd_dot;
    if (!gl_FrontFacing) {
        n_em = -n_em;
        fwd_dot = -fwd_dot;
    }
    vec3 to_cam = normalize(u.cam_pos.xyz - v_world);
    float facing = max(dot(n_em, to_cam), 0.0);
    vec3 lens = max(t.rgb * u.emission.rgb, vec3(0.0));
    float is_red_off = clamp((lens.r - max(lens.g, lens.b)) * 3.0, 0.0, 1.0);
    float head_w = smoothstep(0.28, 0.58, fwd_dot);
    vec3 hdr_srgb;
    float cover = 0.0; // a rear red lamp takes the place of what is lit under it (another car's headlamps), so it stays red
    if (!rt_on) {
        // White and amber lenses facing forward: the headlight lobe. White emissive panels on the sides and roof (lit
        // race number panels) stay at 0.35, so the black number on them stays legible instead of blooming white.
        float white_mul = mix(0.35, 2.5 + 22.0 * pow(facing, 1.8), head_w);
        float red_mul = 2.2 + 6.5 * pow(facing, 0.8);
        hdr_srgb = pow(lens, vec3(1.5)) * (mix(white_mul, red_mul, is_red_off) * u.params.z * u.params.x);
        cover = is_red_off;
    } else {
        float l_max = max(max(lens.r, lens.g), lens.b);
        // Brightness-normalized red chromaticity (R > 1.45*max(G,B)): catches dim pure-red running
        // taillights (down to ~0.12 sRGB) while keeping neutral bezels and yellow/amber headlights at 0.
        float gb_max = max(lens.g, lens.b);
        float is_red = clamp(((lens.r - gb_max * 1.45) / max(l_max, 0.02)) * 2.5, 0.0, 1.0);
        // Many cars share one emissive lamp material across both the bright bulb and its dark grey/silver
        // bezel or gasket (up to ~0.20-0.25 sRGB), while dim running taillights sit around 0.14-0.44 sRGB.
        // Gate neutral/white bezels below 0.22..0.40 and red lamp borders below 0.06..0.18.
        float emit_gate = mix(smoothstep(0.22, 0.40, l_max), smoothstep(0.06, 0.18, l_max), is_red);
        // Moderate-emission materials (0.25..0.45) are only real lamps when rear-facing red (running taillights)
        // or forward-facing and not upward-pointing interior dash/trim.
        float e_max = max(max(u.emission.r, u.emission.g), u.emission.b);
        float rear_w = 1.0 - smoothstep(-0.15, 0.25, fwd_dot);
        float low_emit_allow = max(is_red * rear_w, head_w * (1.0 - smoothstep(0.62, 0.78, n_em.y)));
        emit_gate *= mix(low_emit_allow, 1.0, smoothstep(0.42, 0.46, e_max));
        float white_mul = mix(0.35, 3.0 + 32.0 * pow(facing, 1.8), head_w);
        float red_mul = 2.4 + 7.0 * pow(facing, 0.8);
        float hdr_mul = mix(white_mul, red_mul, is_red) * emit_gate;
        hdr_srgb = pow(lens, vec3(1.5)) * (hdr_mul * u.params.z * u.params.x * (alpha_blend ? alpha : 1.0));
        cover = is_red * emit_gate * (alpha_blend ? alpha : 1.0);
    }
    vec3 hdr_lin = max(hdr_srgb, vec3(0.0));
    cover *= 0.85 * (1.0 - smoothstep(-0.15, 0.25, fwd_dot));
    o_hdr = vec4(hdr_lin, cover);
}
