// What the screen shaders share (port/platform/present_vk_screen.cpp): the picture, where its letterbox is in the
// window, and the game's grid (port_screen_grid: its columns, its lines as beams). Ported from Verdite1's.
layout(set = 0, binding = 0) uniform sampler2D picture;
layout(push_constant) uniform ScreenConstants {
    vec4 rect;           // x, y, width, height in pixels of the pass's target
    vec2 grid;           // the game's columns and beams
    float rows_per_beam; // the game's lines in a beam: 1, or 2 averaged
    // Hyllian's (port/include/port/screen_shader.h's PORT_CRT_MASK_)
    float mask_layout;   // PHOSPHOR_LAYOUT
    float curvature;     // 1: on
    float scanlines;     // SCANLINES_STRENGTH
    float brightness;    // BRIGHTBOOST
    // The retro shader's (screen_retro.frag; port/include/port/screen_shader.h's PortRetroLook)
    float retro_pixels;         // game pixels a block
    float retro_bits;           // bits a colour channel
    float retro_dither;         // PORT_RETRO_DITHER_
    float retro_dither_amount;  // 0..1
    float retro_gray;           // 0 or 1
    float retro_tint;           // PORT_RETRO_TINT_
    float retro_gamma;          // 1: the picture's
    float retro_contrast;
    float retro_saturation;
    float retro_scanlines;      // 0..1
    float retro_curvature;      // 0 or 1
    float retro_vignette;       // 0..1
    float retro_brightness;     // 1..2
    float retro_vhs_chroma;     // game pixels the colour comes apart
    float retro_vhs_wobble;     // 0..1
    float retro_vhs_noise;      // 0..1
    float retro_vhs_cut;        // 0..1
    float retro_vhs_slip;       // 0..1
    float retro_vhs_bars;       // 0..1
    float retro_time;           // the clock, seconds
} screen;

layout(location = 0) out vec4 out_color;

// 0..1 across the letterbox, top left first.
vec2 screen_uv() {
    return (gl_FragCoord.xy - screen.rect.xy) / screen.rect.zw;
}

// One of the picture's texels, clamped to its edge.
vec3 picture_texel(ivec2 texel) {
    ivec2 size = textureSize(picture, 0);
    return texelFetch(picture, clamp(texel, ivec2(0), size - 1), 0).rgb;
}

// A cell of the game's grid: the picture's texel at the centre of each of the cell's game lines (averaged), at
// whatever resolution the picture was drawn.
vec3 game_pixel(ivec2 cell) {
    vec2 size = vec2(textureSize(picture, 0));
    vec2 texels_a_cell = size / screen.grid;
    float x = (float(cell.x) + 0.5) * texels_a_cell.x;
    if (screen.rows_per_beam < 1.5) {
        return picture_texel(ivec2(floor(vec2(x, (float(cell.y) + 0.5) * texels_a_cell.y))));
    }
    // (each of the two game lines' centres: a quarter and three quarters down the cell)
    vec3 upper = picture_texel(ivec2(floor(vec2(x, (float(cell.y) + 0.25) * texels_a_cell.y))));
    vec3 lower = picture_texel(ivec2(floor(vec2(x, (float(cell.y) + 0.75) * texels_a_cell.y))));
    return 0.5 * (upper + lower);
}

// Bilinear between the picture's texels; pos in texels, their centres at .5.
vec3 picture_bilinear(vec2 pos) {
    vec2 p = pos - 0.5;
    ivec2 i = ivec2(floor(p));
    vec2 f = p - floor(p);
    vec3 top = mix(picture_texel(i), picture_texel(i + ivec2(1, 0)), f.x);
    vec3 bottom = mix(picture_texel(i + ivec2(0, 1)), picture_texel(i + ivec2(1, 1)), f.x);
    return mix(top, bottom, f.y);
}

// Sharp bilinear (after Themaister's and rsn8887's, public domain): each texel a flat square, blended with its
// neighbour over one window pixel at its edge.
vec3 picture_sharp(vec2 uv) {
    vec2 texel = uv * vec2(textureSize(picture, 0));
    vec2 scale = max(screen.rect.zw / vec2(textureSize(picture, 0)), vec2(1.0));
    vec2 region = 0.5 - 0.5 / scale;
    vec2 from_centre = fract(texel) - 0.5;
    vec2 f = (from_centre - clamp(from_centre, -region, region)) * scale + 0.5;
    return picture_bilinear(floor(texel) + f);
}

// The picture's values are display values; light adds up in linear ones.
vec3 to_linear(vec3 c) {
    return pow(c, vec3(2.2));
}
vec3 to_display(vec3 c) {
    return pow(clamp(c, 0.0, 1.0), vec3(1.0 / 2.2));
}
