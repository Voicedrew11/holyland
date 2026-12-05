/* The HUD's fade when idle (issue 302): the game's HUD (health and magic orbs, the power and magic bars, the
   breath bar), the hands mod's cross, the automap's minimap and the ailment timers fade together after a few seconds
   in which nothing they show happened, and come back when something does. Walking and looking about do not bring
   them back; attacking, casting, using an item, a hand key, taking a hit or healing do, and they stay while a spent
   gauge fills again or the player is under water.

   The setting and the fade's timing are here (port/platform/hud_fade.c); what wakes the HUD is read from the game
   each game frame by game/hud_fade.c. Not faded: the enemy health bar and the hit log (they show on a hit), the
   game's notices, the pause label, the player menu's notices. */
#ifndef PORT_HUD_FADE_H
#define PORT_HUD_FADE_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    PORT_HUD_FADE_OFF,  /* always shown (the default, the PS2's) */
    PORT_HUD_FADE_DIM,  /* down to a quarter */
    PORT_HUD_FADE_HIDE, /* down to nothing */
    PORT_HUD_FADE_COUNT
} PortHudFade;

/* settings.json's mods.hud_fade names, also shown */
extern const char *const port_hud_fade_names[PORT_HUD_FADE_COUNT];

PortHudFade port_hud_fade(void);
void port_hud_fade_set(PortHudFade fade);  /* the player menu's Interface tab; the HUD shows again for a while */
void port_hud_fade_settings_read(const void *mods); /* settings.json's "mods" (a cJSON *) */
void port_hud_fade_settings_write(void *mods);

/* (the game's thread) something the HUD shows just happened: it comes back, and fades again after a while */
void port_hud_fade_wake(void);
/* (any thread) the HUD's alpha now: 1 shown, down to 0.25 (Dim) or 0 (Hide); always 1 when the setting is off */
float port_hud_fade_alpha(void);

/* (GameLoop_DrawFrame, before Hud_Draw; game/hud_fade.c) reads what wakes the HUD this game frame */
void HudFade_Update(void);

#ifdef __cplusplus
}
#endif

#endif
