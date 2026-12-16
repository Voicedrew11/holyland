/* A controller's layouts in play (port/sdk/controller_layouts.c): which pad buttons press the PS2's buttons while
   the player is in control. Original is the player's own bindings (Key Bindings), the PS2's layout unless changed.
   The others move attack, magic and the shortcut (the quick-slot item) off the face buttons, as Verdite2's
   Shortcuts mode does, so the thumbs stay on the sticks:

       Modern              RB attack (square), LB magic (triangle), X shortcut (select); A, B as ever
       Modern (Triggers)   RT attack, LT magic, RB action (cross, A too), LB shortcut; B as ever

   They change play only: the menus keep the player's bindings, so a menu's buttons and the hints it shows stay the
   same. In play, a button a layout takes presses only what the layout gives it, and the actions it moves lose their
   default controller buttons, keeping those the player bound themselves; L1, R1, L2 and R2 (side steps and
   looking) are left to the sticks (twin-stick, which choosing a modern layout turns on). Mouse, keys, the d-pad
   (the hands mod's in play) and Start are untouched.

   Settings.json: "controls": {"controller_layout": "original" | "modern" | "modern_triggers"}. A new layout is a
   new entry in the table. */
#ifndef PORT_CONTROLLER_LAYOUTS_H
#define PORT_CONTROLLER_LAYOUTS_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    CONTROLLER_LAYOUT_ORIGINAL,
    CONTROLLER_LAYOUT_MODERN,
    CONTROLLER_LAYOUT_MODERN_TRIGGERS,
    CONTROLLER_LAYOUT_COUNT
} ControllerLayout;

/* settings.json's name ("modern_triggers"), and back (-1: no layout of that name) */
const char *controller_layout_id(ControllerLayout layout);
int controller_layout_from_id(const char *id);

/* In play under `layout`: whether it decides what presses `action` (an ACTION_ of port/include/port/controls.h).
   When it does, the controller bindings (BINDING_PAD / BINDING_TRIGGER) that press it are written to
   `bindings` (at most `max`) and their count returned, 0 for none; -1 when the action is left to the player's own
   controller binding. */
int controller_layout_play_bindings(ControllerLayout layout, int action, int *bindings, int max);

/* Whether `layout` takes the controller binding `binding` in play: a player's own binding to it does nothing
   there */
int controller_layout_takes(ControllerLayout layout, int binding);

/* Whether the player's own controller binding `binding` of `action` presses it in play under `layout`. The layout
   replaces the action's default controller buttons (`own_defaults`, `default_count` of them), but a button the
   player chose themselves still presses it (issue 361: L3 added to Cross for running), unless the layout takes that
   button for something of its own. */
int controller_layout_keeps(ControllerLayout layout, int action, int binding, const int *own_defaults,
                            int default_count);

#ifdef __cplusplus
}
#endif

#endif
