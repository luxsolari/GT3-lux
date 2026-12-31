#version 450
#ifdef AUX_OPAQUE
layout(early_fragment_tests) in;
#endif
// The aux G-buffer, four targets:
//   o_dn  (R10G10B10A2_UNORM): the view-space unit normal * 0.5 + 0.5, a 1, 0 on a see-through item (the ghost car)
//   o_vm  (RGBA16F): xy the screen-space velocity in UV units, z roughness, w the material class (0 scenery,
//         0.5 road, 0.85 car matte parts, 1 car paint, 2 car glass)
//   o_alb (RGBA8): rgb the texture's albedo, a the metallic or clearcoat mask
//   o_sf  (RGBA8): the surface for the lamps' light, from its relief map: rg the view-space normal (octahedral), b the
//         gloss (0.5: as its neighbours), a 1; all 0 without a map
layout(location = 0) in vec3 v_view_pos;
layout(location = 1) in vec3 v_view_normal;
layout(location = 2) in vec2 v_uv;
layout(location = 3) in vec4 v_prev_clip;
layout(location = 4) in vec2 v_clip_info;
layout(location = 5) in float v_color_a;
layout(location = 6) in vec3 v_color_rgb;

layout(set = 2, binding = 0) uniform sampler2D u_tex;
layout(set = 2, binding = 1) uniform sampler2D u_relief; // scene/surface_maps.h: rg the slope along u and v, b the gloss

layout(set = 3, binding = 0) uniform AuxFragUniforms {
    vec4 params;   // x: alpha reference (<= 0: off), y: roughness, z: material class (as o_vm.w), w: 1 = has prev_mvp, + 2 = see-through:
                   // every other column alone
    vec4 view_up;  // xyz: world +Y in view space; w: on cars the clearcoat/metal mask, on scenery 1 = wet road
    vec4 inv_res;  // xy: 1/w, 1/h; z: the vertex colour's factor on the albedo (0: not used); w: 1 = u_relief is there
    vec4 mat_diff; // rgb: diffuse tint (the car's paint); w: 1 = clearcoat mask from tex.a * v_color_a,
                   // 2 = a car's sticker, or a window drawn as one
} u;

layout(location = 0) out vec4 o_dn;
layout(location = 1) out vec4 o_vm;
layout(location = 2) out vec4 o_alb;
layout(location = 3) out vec4 o_sf;

vec2 octahedral(vec3 n) {
    n /= abs(n.x) + abs(n.y) + abs(n.z);
    vec2 s = vec2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0);
    return (n.z >= 0.0 ? n.xy : (1.0 - abs(n.yx)) * s) * 0.5 + 0.5;
}

void main() {
    bool columns = u.params.w > 1.5;
    vec3 px = dFdx(v_view_pos), py = dFdy(v_view_pos);
    vec2 tx = dFdx(v_uv), ty = dFdy(v_uv);
#ifndef AUX_OPAQUE
    if (v_clip_info.x > 0.0 || v_clip_info.y > 0.0) discard;
#endif
    vec4 tex = texture(u_tex, v_uv);
#ifndef AUX_OPAQUE
    if (columns && (int(gl_FragCoord.x) & 1) == 0) discard;
#endif
#ifndef AUX_OPAQUE
    if (u.params.x > 0.0) {
        if (tex.a * v_color_a <= u.params.x) discard;
        // A sticker's clear parts leave the paint under them.
        if (u.mat_diff.w > 1.5 && tex.a * v_color_a < 0.5) discard;
    }
#endif

    vec3 n = v_view_normal;
    float nlen = length(n);
    if (nlen > 1e-4) {
        n /= nlen;
    } else {
        vec3 dx = dFdx(v_view_pos);
        vec3 dy = dFdy(v_view_pos);
        vec3 fn = cross(dx, dy);
        float fl = length(fn);
        n = fl > 1e-6 ? (fn / fl) : vec3(0.0, 0.0, 1.0);
    }
    vec3 view_dir = normalize(-v_view_pos);
    if (dot(n, view_dir) < 0.0) n = -n;

    // The velocity per pixel, from the undivided previous clip position (no matrix in the fragment shader).
    vec2 vel = vec2(0.0);
    if (mod(u.params.w, 2.0) > 0.5 && v_prev_clip.w > 0.05) {
        vec2 cur_uv = gl_FragCoord.xy * u.inv_res.xy;
        vec2 prev_ndc = v_prev_clip.xy / v_prev_clip.w;
        vec2 prev_uv = vec2(prev_ndc.x * 0.5 + 0.5, 0.5 - prev_ndc.y * 0.5);
        vel = clamp(cur_uv - prev_uv, vec2(-0.20), vec2(0.20));
    }

    float mat_class = u.params.z;
    float roughness = u.params.y;
    float metal_mask = u.view_up.w;

    // Car bodies with kFrameAlpha keep their reflectivity per pixel in tex.a * v_color_a. The GS's TEST.DATE
    // (DATM 0) skips the reflection where the frame alpha is exactly 0x80 (255 here), and alpha 0 reflects
    // nothing: both are matte (plastic, diffusers, vents, plates). 0x7F (253) is the glossiest paint.
    if (u.mat_diff.w > 1.5) {
        // Taken for glass, which returns next to nothing of the lamps' light, liveries' stickers were black at night. The
        // dark ones stay so: tinted windows are drawn this way too.
        if (max(max(tex.r, tex.g), tex.b) > 0.16) {
            mat_class = 1.0;
            roughness = 0.30;
            metal_mask = 0.55;
        }
    } else if (mat_class > 0.75 && mat_class < 1.5 && u.mat_diff.w > 0.5) {
        float gloss = clamp(tex.a * v_color_a, 0.0, 1.0);
        if (gloss < 0.10 || gloss > 0.996) {
            mat_class = 0.85; // a car's matte part
            roughness = 0.84;
            metal_mask = 0.0;
        } else {
            metal_mask = smoothstep(0.10, 0.72, gloss);
            roughness = mix(0.32, 0.18, metal_mask);
        }
    }

    // Flat, gray, not green scenery is road (class 0.5): only it gets the road's grain normals.
    if (mat_class < 0.25 && u.params.z < 0.25) {
        float up = dot(n, normalize(u.view_up.xyz));
        float flat_road = smoothstep(0.91, 0.985, up);
        float green_dom = clamp((tex.g - max(tex.r, tex.b)) * 6.0, 0.0, 1.0);
        float sat = max(max(tex.r, tex.g), tex.b) - min(min(tex.r, tex.g), tex.b);
        float asphalt = flat_road * (1.0 - green_dom) * (1.0 - smoothstep(0.22, 0.42, sat));
        if (asphalt > 0.35) {
            mat_class = 0.5;
            roughness = u.view_up.w > 0.5 ? 0.30 : 0.62;
            metal_mask = asphalt;
        } else {
            roughness = 0.88;
            metal_mask = 0.0;
        }
    }

    // (the road's test above reads the texture alone) A course's colour and baked shading are largely in its vertex colours.
    vec3 shade = u.inv_res.z > 0.0 ? v_color_rgb * u.inv_res.z : vec3(1.0);
    // Only the lamps and relights read this colour. On the road, painted shadows (trees, bridges) are brought up to a
    // least brightness, or a headlamp's beam would sink into them; their tint stays.
    if (u.inv_res.z > 0.0 && mat_class < 0.65) {
        float shade_l = dot(shade, vec3(0.2126, 0.7152, 0.0722));
        if (mat_class > 0.25) {
            shade *= max(1.0, 0.75 / max(shade_l, 0.05));
        } else if (u.params.x <= 0.0) {
            // Walls and roofs too: a tunnel's baked darkness is the want of light, not the masonry's colour, and with it every
            // texel fell to the lamps' least albedo, one flat grey. Added, not scaled: near black, a colour's last step or two
            // would come out as a red or a blue wall. Not foliage (cutouts), whose baked shade is its shape.
            shade += vec3(max(0.60 - shade_l, 0.0));
        }
    }
    vec3 surf_alb = clamp(tex.rgb * u.mat_diff.rgb * shade, vec3(0.0), vec3(1.0));
    // R10G10B10A2_UNORM: 4 bytes a pixel, half of RGBA16F.
    o_dn = vec4(n * 0.5 + 0.5, columns ? 0.0 : 1.0);
    o_vm = vec4(vel, roughness, mat_class);
    o_alb = vec4(surf_alb, clamp(metal_mask, 0.0, 1.0));
    o_sf = vec4(0.0);
    if (u.inv_res.w > 0.5) {
        // The slope laid into the surface along its texture's axes (their directions from the screen's derivatives: the
        // models carry no tangents).
        vec3 relief = texture(u_relief, v_uv).rgb;
        vec2 slope = relief.rg * 2.0 - 1.0;
        vec3 qy = cross(py, n), qx = cross(n, px);
        vec3 along_u = qy * tx.x + qx * ty.x, along_v = qy * tx.y + qx * ty.y;
        float side = dot(px, qy) < 0.0 ? -1.0 : 1.0;
        float lu = length(along_u), lv = length(along_v);
        vec3 nn = n;
        if (lu > 1e-12) nn += along_u * (side * slope.x / lu);
        if (lv > 1e-12) nn += along_v * (side * slope.y / lv);
        o_sf = vec4(octahedral(normalize(nn)), relief.b, 1.0);
    }
}
