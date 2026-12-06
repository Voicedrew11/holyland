// The scene renderer's normal maps (SCN_BUMP: port/gs/scene/normal_map.h), program 0x000's placed draws of the world.
// The vertex stage gives each triangle the light's direction in its texture's own space (U, V, out of the surface);
// the fragment stage brightens or darkens each pixel's colour by its normal's light over a flat one's, so that a flat
// texel is as without. The light is the part's own (its directional and point lights) and, where they give little,
// one at 45 degrees to the surface from above. With the shading's light switched on (dest_offset.y's bit 29), where
// the game's shading grows across a triangle the light comes from the brighter side instead. The draw's record: dest_offset.x the normal map's place in the table,
// dest_offset.y the strength in 256ths, its bit 30 to show the light's source instead (green the game's, red the fallback's).
#ifdef PCR_STAGE_VERTEX
layout(location = 8) flat out vec4 v_light; // (xyz the direction; w the game's lights' share of it)

float bump_luma(vec3 c) {
    return dot(c, vec3(0.299, 0.587, 0.114));
}

// tri: the triangle's corners in the mesh; shade: their lit colours' brightness (0 to 255), used when from_shading.
// All three corners work out the same. w: the game's lights' share of the light, or below 0 the shading's share, negated
vec4 bump_light(uvec3 tri, uint record, vec3 shade, bool from_shading) {
    vec3 p0 = vec3(mesh.q[tri.x * 4u].xyz), e1 = vec3(mesh.q[tri.y * 4u].xyz) - p0,
         e2 = vec3(mesh.q[tri.z * 4u].xyz) - p0;
    vec2 t0 = vec2(mesh.q[tri.x * 4u + 2u].xy), d1 = (vec2(mesh.q[tri.y * 4u + 2u].xy) - t0) / 4096.0,
         d2 = (vec2(mesh.q[tri.z * 4u + 2u].xy) - t0) / 4096.0;
    vec3 sum = vec3(mesh.q[tri.x * 4u + 1u].xyz) + vec3(mesh.q[tri.y * 4u + 1u].xyz) +
               vec3(mesh.q[tri.z * 4u + 1u].xyz);
    float det = d1.x * d2.y - d2.x * d1.y;
    if (abs(det) < 1e-9 || dot(sum, sum) == 0.0) {
        return vec4(0.0, 0.0, 1.0, 0.0);
    }
    vec3 n = normalize(sum);
    // the directions U and V grow along the surface (their signs kept: a mirrored texture's bumps stay as drawn)
    vec3 u = (e1 * d2.y - e2 * d1.y) / det, v = (e2 * d1.x - e1 * d2.x) / det;
    u -= n * dot(n, u);
    v -= n * dot(n, v);
    if (dot(u, u) == 0.0 || dot(v, v) == 0.0) {
        return vec4(0.0, 0.0, 1.0, 0.0);
    }
    u = normalize(u);
    v = normalize(v);
    mat4 dirs = draws[record].light_dir, cols = draws[record].light_col;
    vec3 light = vec3(0.0);
    float game = 0.0;
    for (int k = 0; k < 3; k++) {
        vec3 to = vec3(dirs[0][k], dirs[1][k], dirs[2][k]);
        float w = bump_luma(cols[k].rgb) * max(dot(n, to), 0.0);
        if (w > 0.0) {
            light += normalize(to) * w;
            game += w;
        }
    }
    vec3 middle = p0 + (e1 + e2) / 3.0;
    for (int l = 0; l < draws[record].info.x && l < 4; l++) {
        vec4 at = draws[record].point_pos[l];
        vec3 to = at.xyz - middle;
        float p = dot(to, to);
        float w = bump_luma(draws[record].point_col[l].rgb) / 128.0 * max(1.0 - p * at.w, 0.0);
        if (w > 0.0 && p > 0.0 && dot(n, to) > 0.0) {
            light += to * (w / sqrt(p));
            game += w;
        }
    }
    // up in the world (the game's Y is down) and to one side, in the part's space
    mat3 model = mat3(draws[record].model);
    vec3 up = transpose(model) * vec3(0.4, -0.85, 0.35);
    up -= n * dot(n, up);
    vec3 fallback = dot(up, up) > 1e-6 ? normalize(n + normalize(up)) : normalize(n + u);
    float other = max(0.25 - game, 0.0);
    light += fallback * other;
    float share = game / max(game + other, 1e-6);
    vec3 face = cross(e1, e2);
    float area = dot(face, face);
    if (from_shading && area > 0.0) {
        // the way the brightness grows across the triangle, and how much it does over its size for how bright it is
        vec3 grows = (cross(e2, face) * (shade.y - shade.x) + cross(face, e1) * (shade.z - shade.x)) / area;
        grows -= n * dot(n, grows);
        float steep = length(grows);
        float change = steep * sqrt(sqrt(area)) / (dot(shade, vec3(1.0 / 3.0)) + 8.0);
        float amount = clamp(change * 4.0, 0.0, 1.0);
        if (steep > 0.0 && amount > 0.0) {
            vec3 toward = normalize(n + 1.5 * grows / steep);
            light = mix(normalize(light + n * 1e-4), toward, amount);
            share = -amount;
        }
    }
    vec3 l = vec3(dot(light, u), dot(light, v), dot(light, n));
    float length_l = length(l);
    l = length_l > 0.0 ? l / length_l : vec3(0.0, 0.0, 1.0);
    // (not lower over the surface than this: the ratio to a flat texel's light would run away)
    l.z = max(l.z, 0.45);
    return vec4(normalize(l), share);
}
#else
layout(location = 8) flat in vec4 v_light;

// c, the pixel's colour before the fog; uv in the texture's texels, uv_dx and uv_dy its change a pixel
uvec3 bumped(uvec3 c, vec2 uv, vec2 dx, vec2 dy) {
    if ((pc.dest_offset.y & (1 << 30)) != 0) {
        if (v_light.w < 0.0) { // (blue: the shading's)
            return uvec3(uint((1.0 + v_light.w) * 255.0), 0u, uint(-v_light.w * 255.0));
        }
        return uvec3(uint((1.0 - v_light.w) * 255.0), uint(v_light.w * 255.0), 0u);
    }
    vec2 size = vec2(sampled_size());
    uint at = uint(pc.dest_offset.x);
#ifdef PCR_MOLTENVK
    vec3 t = textureGrad(sampler2D(u_table[nonuniformEXT(at)], u_samplers[PCR_SAMPLER_AT]), uv / size, dx / size,
                         dy / size).rgb;
#else
    vec3 t = textureGrad(sampler2D(u_table[at], u_samplers[PCR_SAMPLER_AT]), uv / size, dx / size, dy / size).rgb;
#endif
    vec3 n = vec3((t.xy * 255.0 - 128.0) / 127.0, t.z);
    n.xy *= float(pc.dest_offset.y & 0xFFFF) / 256.0; // (the strength: the slopes scaled)
    float ratio = clamp(dot(normalize(n), v_light.xyz) / v_light.z, 0.45, 1.6);
    return min(uvec3(vec3(c) * ratio + 0.5), uvec3(255u));
}
#endif
