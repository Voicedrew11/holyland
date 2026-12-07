#version 450
#extension GL_GOOGLE_include_directive : require
// The retro look (PORT_SCREEN_RETRO): the picture drawn as a smaller, shallower screen shows it. The game's pixels
// become blocks of the size the player chose, each block one colour of the colour depth's few levels, the values
// between two of them split by an ordered dither; then a worn tape's faults and the usual CRT extras (gaps between
// the lines, a curved tube, dark corners) over it. Every part is a setting (port/include/port/settings.h's
// retro_*, the player menu's Retro).
#include "screen.glsl"

// The game's lines: the grid's beams, two of them a beam when the picture is short on the screen
float game_lines() {
    return screen.grid.y * screen.rows_per_beam;
}

// The ordered dither's thresholds: Bayer's matrices, each value 0..1 with .5 added, so that a value halfway between
// two levels goes up half the time. A cell of the pattern to a block of the picture.
float bayer2(ivec2 p) {
    const float m[4] = float[4](0.0, 2.0, 3.0, 1.0);
    return (m[(p.y & 1) * 2 + (p.x & 1)] + 0.5) / 4.0;
}
float bayer4(ivec2 p) {
    const float m[16] = float[16](0.0, 8.0, 2.0, 10.0, 12.0, 4.0, 14.0, 6.0, 3.0, 11.0, 1.0, 9.0, 15.0, 7.0, 13.0, 5.0);
    return (m[(p.y & 3) * 4 + (p.x & 3)] + 0.5) / 16.0;
}
float bayer8(ivec2 p) {
    const float m[64] = float[64](0.0, 32.0, 8.0, 40.0, 2.0, 34.0, 10.0, 42.0, 48.0, 16.0, 56.0, 24.0, 50.0, 18.0,
                                  58.0, 26.0, 12.0, 44.0, 4.0, 36.0, 14.0, 46.0, 6.0, 38.0, 60.0, 28.0, 52.0, 20.0,
                                  62.0, 30.0, 54.0, 22.0, 3.0, 35.0, 11.0, 43.0, 1.0, 33.0, 9.0, 41.0, 51.0, 19.0,
                                  59.0, 27.0, 49.0, 17.0, 57.0, 25.0, 15.0, 47.0, 7.0, 39.0, 13.0, 45.0, 5.0, 37.0,
                                  63.0, 31.0, 55.0, 23.0, 61.0, 29.0, 53.0, 21.0);
    return (m[(p.y & 7) * 8 + (p.x & 7)] + 0.5) / 64.0;
}
// Not a pattern: a hash of the position, for a grain instead of a grid
float hashed(ivec2 p) {
    uint h = uint(p.x) * 374761393u + uint(p.y) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return float(h & 0xffffu) / 65536.0;
}

// Smooth noise between the hash's points: soft blotches, for the tape's dirt
float blotches(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    float a = hashed(ivec2(i));
    float b = hashed(ivec2(i + vec2(1.0, 0.0)));
    float c = hashed(ivec2(i + vec2(0.0, 1.0)));
    float d = hashed(ivec2(i + vec2(1.0, 1.0)));
    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}

// The picture at a point of the letterbox, as the game's pixels showed it: the block's centre texel
vec3 sample_block(vec2 uv, vec2 grid, float pixels, vec2 texels) {
    vec2 g = uv * grid;
    vec2 cell = floor(g / pixels);
    vec2 centre = (cell + 0.5) * pixels;
    return picture_texel(ivec2(floor(centre * texels)));
}

// A tape's colour: brightness on its own, the colour carried at a quarter of the band
vec3 to_yiq(vec3 c) {
    return vec3(dot(c, vec3(0.299, 0.587, 0.114)), dot(c, vec3(0.596, -0.274, -0.322)),
                dot(c, vec3(0.211, -0.523, 0.312)));
}
vec3 to_rgb(vec3 y) {
    return vec3(y.x + 0.956 * y.y + 0.621 * y.z, y.x - 0.272 * y.y - 0.647 * y.z, y.x - 1.106 * y.y + 1.703 * y.z);
}

// The tint, over the picture (usually grey by then)
vec3 tinted(vec3 c) {
    int t = int(screen.retro_tint + 0.5);
    if (t == 1) {
        return c * vec3(1.10, 0.92, 0.70); // sepia
    }
    if (t == 2) {
        return c * vec3(0.55, 1.00, 0.45); // green phosphor
    }
    if (t == 3) {
        return c * vec3(1.10, 0.72, 0.32); // amber
    }
    if (t == 4) {
        return c * vec3(0.82, 0.95, 1.12); // cold
    }
    if (t == 5) {
        return c * vec3(0.92, 0.55, 1.30); // purple
    }
    if (t == 6) {
        return c * vec3(0.50, 0.72, 1.35); // blue
    }
    if (t == 7) {
        return c * vec3(1.35, 0.40, 0.38); // red
    }
    if (t == 8) {
        return c * vec3(1.30, 0.62, 1.05); // pink
    }
    return c;
}

void main() {
    vec2 uv = screen_uv();
    // A curved tube: the picture read through a barrel, black beyond its edges
    if (screen.retro_curvature > 0.5) {
        vec2 c = uv * 2.0 - 1.0;
        c *= 1.0 + 0.10 * dot(c, c);
        uv = c * 0.5 + 0.5;
        if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0) {
            out_color = vec4(0.0, 0.0, 0.0, 1.0);
            return;
        }
    }

    const float columns = screen.grid.x;
    const float lines = game_lines();
    const vec2 size = vec2(textureSize(picture, 0));
    const vec2 texels = size / vec2(columns, lines); // the picture's texels a game pixel
    const vec2 grid = vec2(columns, lines);
    const float pixels = clamp(screen.retro_pixels, 1.0, 8.0);
    const float frame = floor(screen.retro_time * 30.0); // the tape's pictures, 30 a second
    const float line = floor(uv.y * lines);

    // The tape's faults, all off unless a preset turns them on
    const float band = fract(screen.retro_time * 0.045); // the tracking band, drifting up the picture
    const float in_band =
        screen.retro_vhs_cut > 0.0 ? smoothstep(0.05, 0.0, abs(uv.y - band)) * screen.retro_vhs_cut : 0.0;
    const float head_h = 0.03 * screen.retro_vhs_bars; // the head switch's strip along the bottom
    const float head = head_h > 0.0 ? smoothstep(head_h, head_h * 0.4, uv.y) : 0.0;

    vec2 at = uv;
    if (screen.retro_vhs_wobble > 0.0) {
        // every line shifts a little of its own, each picture, and far more inside the band (game pixels)
        at.x -= (hashed(ivec2(int(line), int(frame))) - 0.5) * (0.7 + 16.0 * in_band) * screen.retro_vhs_wobble /
                columns;
    }
    if (head > 0.0) {
        // the head switch drags the bottom lines sideways, ragged
        at.x -= head * (12.0 + 8.0 * hashed(ivec2(int(line), int(frame) + 7))) * screen.retro_vhs_bars / columns;
    }
    if (screen.retro_vhs_slip > 0.0 && hashed(ivec2(int(frame), 91)) < 0.01) {
        // now and then the picture jumps up and wraps round, as a cassette's does
        at.y -= (0.02 + hashed(ivec2(int(frame), 7)) * 0.06) * screen.retro_vhs_slip;
    }
    at = fract(at);

    // The picture: brightness sharp, the colour smeared to the right and late, as a tape's is
    vec3 c;
    if (screen.retro_vhs_chroma > 0.0) {
        float y = to_yiq(sample_block(at, grid, pixels, texels)).x;
        vec2 chroma = vec2(0.0);
        float weight = 0.0;
        for (int i = 0; i < 4; i++) {
            float w = 1.0 - float(i) * 0.25;
            chroma += to_yiq(sample_block(at - vec2(screen.retro_vhs_chroma * (1.0 + float(i) * 1.5) / columns, 0.0),
                                          grid, pixels, texels))
                          .yz *
                      w;
            weight += w;
        }
        c = to_rgb(vec3(y, chroma / weight * 0.9));
    } else {
        c = sample_block(at, grid, pixels, texels);
    }

    // The picture's own colour, then the player's: colour, contrast, gamma, grey, tint
    float luma = dot(c, vec3(0.299, 0.587, 0.114));
    c = mix(vec3(luma), c, screen.retro_saturation);
    c = (c - 0.5) * screen.retro_contrast + 0.5;
    c = pow(clamp(c, 0.0, 1.0), vec3(1.0 / max(screen.retro_gamma, 0.01)));
    if (screen.retro_gray > 0.5) {
        c = vec3(dot(c, vec3(0.299, 0.587, 0.114)));
    }

    // The colour depth, the value between two levels split by the dither (or rounded, with none)
    const float levels = exp2(clamp(screen.retro_bits, 1.0, 8.0)) - 1.0;
    float d = 0.5;
    const int pattern = int(screen.retro_dither + 0.5);
    if (pattern > 0) {
        const ivec2 p = ivec2(floor(uv * grid / pixels));
        float v = pattern == 1 ? bayer2(p) : pattern == 2 ? bayer4(p) : pattern == 3 ? bayer8(p) : hashed(p);
        d = mix(0.5, v, clamp(screen.retro_dither_amount, 0.0, 1.0));
    }
    c = floor(clamp(c, 0.0, 1.0) * levels + d) / levels;
    // The tint last, over the shades it has: a grey ramp stays a ramp of the tint's one colour
    c = tinted(c);

    // The tape's grain, a picture's own, and the white specks the band and the head switch carry
    if (screen.retro_vhs_noise > 0.0) {
        float grain = hashed(ivec2(gl_FragCoord.xy) + ivec2(int(frame) * 127, int(frame) * 13));
        c += (grain - 0.5) * 0.09 * screen.retro_vhs_noise;
        float speck = step(0.992 - 0.006 * (in_band + head),
                           hashed(ivec2(int(gl_FragCoord.x / 3.0), int(line) + int(frame) * 31)));
        c = mix(c, vec3(0.88), speck * max(in_band, head) * screen.retro_vhs_noise);
    }
    // A worn tape's blacks are washed out, and its colour a little warm
    if (screen.retro_vhs_noise + screen.retro_vhs_chroma + screen.retro_vhs_wobble + screen.retro_vhs_cut +
            screen.retro_vhs_bars + screen.retro_vhs_slip >
        0.0) {
        c = c * 0.94 + 0.02;
        c *= vec3(1.02, 1.0, 0.97);
    }

    // The gaps between the game's lines (the beams), brighter at their centres to keep the picture's brightness
    if (screen.retro_scanlines > 0.0) {
        float from_centre = fract(uv.y * lines) - 0.5;
        float beam = exp(-from_centre * from_centre / (2.0 * 0.3 * 0.3));
        c *= mix(1.0, beam * 1.3, clamp(screen.retro_scanlines, 0.0, 1.0));
    }
    // Dark corners
    if (screen.retro_vignette > 0.0) {
        vec2 q = (uv - 0.5) * 2.0;
        c *= 1.0 - clamp(screen.retro_vignette, 0.0, 1.0) * smoothstep(0.30, 1.40, dot(q, q));
    }
    out_color = vec4(clamp(c * screen.retro_brightness, 0.0, 1.0), 1.0);
}
