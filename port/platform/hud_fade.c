/* The HUD's fade when idle: its setting and timing (port/include/port/hud_fade.h). The alpha is worked out from the
   vblank count, so it moves smoothly at any picture rate and reads the same on the game's thread (the HUD's packets)
   and the overlay's (the minimap). */
#include <stdatomic.h>
#include <string.h>

#include "cJSON.h"
#include "port/hud_fade.h"
#include "port/platform.h"
#include "port/settings.h"

#define IDLE_VBLANKS 240 /* 4 s with nothing woken, then */
#define FADE_VBLANKS 48  /* 0.8 s down to the setting's low */
#define RISE_VBLANKS 8   /* back up in about an eighth of a second */

const char *const port_hud_fade_names[PORT_HUD_FADE_COUNT] = {
    [PORT_HUD_FADE_OFF] = "off",
    [PORT_HUD_FADE_DIM] = "dim",
    [PORT_HUD_FADE_HIDE] = "hide",
};

static _Atomic int fade_setting = PORT_HUD_FADE_OFF;
static _Atomic unsigned long long woken_vblank;  /* the last wake (0: none yet) */
static _Atomic unsigned long long rising_vblank; /* the wake that started the climb back from a fade */
static _Atomic float rising_from;                /* the alpha it climbed from */

PortHudFade port_hud_fade(void) {
    return (PortHudFade)atomic_load(&fade_setting);
}

static float low_alpha(PortHudFade fade) {
    return fade == PORT_HUD_FADE_HIDE ? 0.0f : 0.25f;
}

/* `part` of `length` vblanks since `at`, 0 to 1 */
static float progress(unsigned long long now, unsigned long long at, unsigned long long length) {
    if (now <= at) {
        return 0.0f;
    }
    return now - at >= length ? 1.0f : (float)(now - at) / (float)length;
}

static float alpha_at(unsigned long long now) {
    PortHudFade fade = port_hud_fade();
    unsigned long long woken = atomic_load(&woken_vblank);
    float low, out, in;

    if (fade == PORT_HUD_FADE_OFF || woken == 0) {
        return 1.0f;
    }
    low = low_alpha(fade);
    out = 1.0f - (1.0f - low) * progress(now, woken + IDLE_VBLANKS, FADE_VBLANKS);
    in = atomic_load(&rising_from);
    in += (1.0f - in) * progress(now, atomic_load(&rising_vblank), RISE_VBLANKS);
    return out < in ? out : in;
}

float port_hud_fade_alpha(void) {
    return alpha_at(port_vblank_count());
}

void port_hud_fade_wake(void) {
    unsigned long long now = port_vblank_count();
    float alpha = alpha_at(now);

    /* a climb already under way goes on from where it started */
    if (alpha < 1.0f && progress(now, atomic_load(&rising_vblank), RISE_VBLANKS) >= 1.0f) {
        atomic_store(&rising_from, alpha);
        atomic_store(&rising_vblank, now);
    }
    atomic_store(&woken_vblank, now != 0 ? now : 1);
}

void port_hud_fade_set(PortHudFade fade) {
    if (fade < 0 || fade >= PORT_HUD_FADE_COUNT) {
        return;
    }
    atomic_store(&fade_setting, fade);
    port_hud_fade_wake(); /* shown for a while, so the change is seen */
    port_settings_changed();
}

void port_hud_fade_settings_read(const void *mods_json) {
    const cJSON *item = cJSON_GetObjectItemCaseSensitive((const cJSON *)mods_json, "hud_fade");
    int i;

    for (i = 0; cJSON_IsString(item) && i < PORT_HUD_FADE_COUNT; i++) {
        if (strcmp(item->valuestring, port_hud_fade_names[i]) == 0) {
            atomic_store(&fade_setting, i);
            return;
        }
    }
}

void port_hud_fade_settings_write(void *mods_json) {
    cJSON *mods = mods_json;
    cJSON *value = cJSON_CreateString(port_hud_fade_names[port_hud_fade()]);

    if (value == NULL) {
        return;
    }
    if (cJSON_GetObjectItemCaseSensitive(mods, "hud_fade") != NULL) {
        cJSON_ReplaceItemInObjectCaseSensitive(mods, "hud_fade", value);
    } else {
        cJSON_AddItemToObject(mods, "hud_fade", value);
    }
}
