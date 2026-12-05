/* hud_fade.c: PC-only. What wakes the faded HUD (port/include/port/hud_fade.h), read from the game once a game
   frame, before Hud_Draw:
   - the attack, magic or hotkey button pressed, or a hand key taken (game/hands.c);
   - HP or MP moving by more than a point in a frame: a hit, poison, healing, a spell's cost (the one-point steps of
     regeneration and of a draining ring are left out, or the HUD would never fade);
   - after an attack or a spell, the gauge filling again: the HUD stays until neither gauge climbs (running drains
     the power gauge and it climbs back after, which does not wake it: only a spend does);
   - under water (the breath bar shows);
   - the game frames starting again after a gap (a load, the title, a menu that stopped them). */
#include "common.h"
#include "core/game.h"
#include "gfx/packet.h"
#include "player/player.h"
#include "port/hud_fade.h"
#include "port/platform.h"
#include "hands_cross.h"

extern PlayerState player_state;
extern PadState pad_state;
extern u16 attack_button;
extern u16 magic_button;
extern u16 shortcut_button;

#define GAP_VBLANKS 30 /* no game frame for half a second: play starts again */

static struct {
    unsigned long long vblank;         /* the last update (0: none yet) */
    unsigned long long hands_pressed;  /* hands_feedback.pressed_vblank then */
    s32 hp, mp, power_gauge, magic_gauge;
    int spent;                         /* an attack or spell was made and its gauge may still be filling */
} last;

static int differs_by_more_than_one(s32 a, s32 b) {
    return a - b > 1 || b - a > 1;
}

/* the gauges climb or wait to: the swing's own wait, the weapon still in motion */
static int gauge_recovering(void) {
    return player_state.item_action_step != 0 || player_state.power_gauge_delay > 0 ||
           player_state.magic_gauge_delay > 0 || player_state.power_gauge > last.power_gauge ||
           player_state.magic_gauge > last.magic_gauge;
}

static int woken(unsigned long long now) {
    int pressed = (pad_state.pressed & (attack_button | magic_button | shortcut_button)) != 0;
    int wake = 0;

    if (last.vblank == 0 || now > last.vblank + GAP_VBLANKS) {
        wake = 1;
    }
    if (pressed || hands_feedback.pressed_vblank != last.hands_pressed) {
        last.spent = 1;
        wake = 1;
    }
    if (differs_by_more_than_one(player_state.hp_now, last.hp) ||
        differs_by_more_than_one(player_state.mp_now, last.mp)) {
        wake = 1;
    }
    if (last.spent && !gauge_recovering()) {
        last.spent = pressed; /* (a gauge waits a frame or two before it starts to climb) */
    }
    return wake || last.spent || player_state.breath_max != 0;
}

void HudFade_Update(void) {
    unsigned long long now = port_vblank_count();

    if (port_hud_fade() == PORT_HUD_FADE_OFF) {
        last.vblank = 0; /* turned on later: starts shown */
        return;
    }
    if (woken(now)) {
        port_hud_fade_wake();
    }
    last.vblank = now;
    last.hands_pressed = hands_feedback.pressed_vblank;
    last.hp = player_state.hp_now;
    last.mp = player_state.mp_now;
    last.power_gauge = player_state.power_gauge;
    last.magic_gauge = player_state.magic_gauge;
}

/* (Hud_Draw, ui.patch) a HUD sprite faded: its alpha times the fade's, as every one of them blends by its alpha */
void HudFade_Sprite(ScreenSprite *sprite, float fade) {
    sprite->rgba[3] = (u8)(sprite->rgba[3] * fade + 0.5f);
}

/* (the same) the MP orb's mask, whose alpha is tested against the MP left and must stay: it adds its colour, which
   fades instead */
void HudFade_SpriteColour(ScreenSprite *sprite, float fade) {
    int i;

    for (i = 0; i < 3; i++) {
        sprite->rgba[i] = (u8)(sprite->rgba[i] * fade + 0.5f);
    }
}
