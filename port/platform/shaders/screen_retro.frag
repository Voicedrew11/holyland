#version 450
#extension GL_GOOGLE_include_directive : require
// The retro look (PORT_SCREEN_RETRO): the picture drawn as a smaller, shallower screen shows it. The game's pixels
// become blocks of the size the player chose, each block one colour of the colour depth's few levels, the values
// between two of them split by an ordered dither; then the usual CRT extras (gaps between the lines, a curved tube,
// dark corners) over it. Every part is a setting (port/include/port/settings.h's retro_*, the player menu's Retro).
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
// Not a pattern: a hash of the block, for a grain instead of a grid
float hashed(ivec2 p) {
    uint h = uint(p.x) * 374761393u + uint(p.y) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return float(h & 0xffffu) / 65536.0;
}

// Smooth noise between the hash's points: the tape's dirt, a blotch to a few blocks
float blotches(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    float a = hashed(ivec2(i));
    float b = hashed(ivec2(i + vec2(1.0, 0.0)));
    float c = hashed(ivec2(i + vec2(0.0, 1.0)));
    float d = hashed(ivec2(i + vec2(1.0, 1.0)));
    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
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
    const float pixels = clamp(screen.retro_pixels, 1.0, 8.0);
    // The tape slips: now and then the whole picture jumps up a little and wraps round, as a cassette's does (5
    // pictures in 100). The offY the effect takes is a tenth of the picture at most.
    const float picture = floor(screen.retro_time * 30.0);
    if (screen.retro_vhs_slip > 0.0 && hashed(ivec2(int(picture), 91)) < 0.05) {
        uv.y -= hashed(ivec2(int(picture), 7)) * 0.1 * screen.retro_vhs_slip;
    }
    // The track sways it: one slow wave down the picture (cos((y + cos(t / 4)) * 100) / distortion), three game
    // pixels either way at most
    if (screen.retro_vhs_wobble > 0.0) {
        uv.x += cos((uv.y + cos(screen.retro_time * 0.25)) * 100.0) * screen.retro_vhs_wobble * 3.0 / columns;
    }
    uv = fract(uv); // (the tape's own wrap: what leaves one edge comes in at the other)

    const vec2 g = uv * vec2(columns, lines);
    const vec2 cell = floor(g / pixels);                        // the block, in game pixels
    const vec2 centre = (cell + 0.5) * pixels;                  // its centre
    ivec2 texel = ivec2(floor(centre * texels));                // the picture there (display values)

    // The tape's colour comes apart from its brightness, most at the edges (the effect's amount * distance from
    // the middle): red one way, blue the other
    vec3 c;
    const float apart = screen.retro_vhs_chroma * distance(uv, vec2(0.5)) * 2.0 * texels.x;
    if (apart >= 0.5) {
        int o = int(apart);
        c = vec3(picture_texel(texel + ivec2(o, 0)).r, picture_texel(texel).g,
                 picture_texel(texel - ivec2(o, 0)).b);
    } else {
        c = picture_texel(texel);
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
        const ivec2 p = ivec2(cell);
        float v = pattern == 1 ? bayer2(p) : pattern == 2 ? bayer4(p) : pattern == 3 ? bayer8(p) : hashed(p);
        d = mix(0.5, v, clamp(screen.retro_dither_amount, 0.0, 1.0));
    }
    c = floor(clamp(c, 0.0, 1.0) * levels + d) / levels;
    // The tint last, over the shades it has: a grey ramp stays a ramp of the tint's one colour
    c = tinted(c);

    // The tape's dirt: a noise field that is mostly nothing with a few bright dashes in it, divided into the
    // picture as the effect does (col2 = noise / col) and cut at the dashes' brightness: the white streaks of a
    // worn tape, brightest over the picture's dark parts
    if (screen.retro_vhs_noise > 0.0) {
        vec2 dirt = vec2(uv.x * 6.0, uv.y * 110.0) + vec2(hashed(ivec2(int(picture), 3)) * 2.0 - 0.2,
                                                          screen.retro_time * 0.02 +
                                                              hashed(ivec2(int(picture), 5)) * 0.05);
        float raw = 0.65 * blotches(dirt) + 0.35 * blotches(dirt * 2.3 + 17.0);
        float dash = smoothstep(0.74, 0.96, raw) * (0.45 + 0.55 * raw);
        if (dash > 0.0) {
            vec3 dust = vec3(dash) / max(c, vec3(0.05));
            dust = mix(c, dust, screen.retro_vhs_noise);
            c = mix(c, dust, step(screen.retro_vhs_cut, dash));
        }
    }
    // The bars a tape's picture sits between: the top and the bottom cut where |y - 0.5| passes
    if (screen.retro_vhs_bars > 0.0) {
        float edge = 0.5 - 0.15 * screen.retro_vhs_bars;
        c *= 1.0 - ceil(clamp(abs(screen_uv().y - 0.5) - edge, 0.0, 1.0));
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
