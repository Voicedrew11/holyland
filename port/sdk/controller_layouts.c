/* A controller's layouts in play: port/include/port/controller_layouts.h */
#include <stddef.h>
#include <string.h>

#include "port/controller_layouts.h"
#include "port/controls.h"

#ifdef KF4_HAVE_SDL
#include <SDL3/SDL.h>
#define PAD(name) (BINDING_PAD | SDL_GAMEPAD_BUTTON_##name)
#define TRIGGER(name) (BINDING_TRIGGER | SDL_GAMEPAD_AXIS_##name##_TRIGGER)
#else
#define PAD(name) BINDING_NONE
#define TRIGGER(name) BINDING_NONE
#endif

/* What presses an action in play under a layout: one line a button (an action may have two), or BINDING_NONE for
   an action the layout leaves to the sticks */
typedef struct {
    ControllerLayout layout;
    int action;
    int binding;
} PlayBinding;

static const PlayBinding play_bindings[] = {
    /* Modern: Verdite2's Shortcuts layout (patches/shortcuts/PadLayout.cs) */
    {CONTROLLER_LAYOUT_MODERN, ACTION_SQUARE, PAD(RIGHT_SHOULDER)},
    {CONTROLLER_LAYOUT_MODERN, ACTION_TRIANGLE, PAD(LEFT_SHOULDER)},
    {CONTROLLER_LAYOUT_MODERN, ACTION_SELECT, PAD(WEST)},
    {CONTROLLER_LAYOUT_MODERN, ACTION_L1, BINDING_NONE},
    {CONTROLLER_LAYOUT_MODERN, ACTION_R1, BINDING_NONE},
    {CONTROLLER_LAYOUT_MODERN, ACTION_L2, BINDING_NONE},
    {CONTROLLER_LAYOUT_MODERN, ACTION_R2, BINDING_NONE},
    /* Modern (Triggers): issue 243's */
    {CONTROLLER_LAYOUT_MODERN_TRIGGERS, ACTION_SQUARE, TRIGGER(RIGHT)},
    {CONTROLLER_LAYOUT_MODERN_TRIGGERS, ACTION_TRIANGLE, TRIGGER(LEFT)},
    {CONTROLLER_LAYOUT_MODERN_TRIGGERS, ACTION_CROSS, PAD(RIGHT_SHOULDER)},
    {CONTROLLER_LAYOUT_MODERN_TRIGGERS, ACTION_CROSS, PAD(SOUTH)},
    {CONTROLLER_LAYOUT_MODERN_TRIGGERS, ACTION_SELECT, PAD(LEFT_SHOULDER)},
    {CONTROLLER_LAYOUT_MODERN_TRIGGERS, ACTION_L1, BINDING_NONE},
    {CONTROLLER_LAYOUT_MODERN_TRIGGERS, ACTION_R1, BINDING_NONE},
    {CONTROLLER_LAYOUT_MODERN_TRIGGERS, ACTION_L2, BINDING_NONE},
    {CONTROLLER_LAYOUT_MODERN_TRIGGERS, ACTION_R2, BINDING_NONE},
};

static const char *const layout_ids[CONTROLLER_LAYOUT_COUNT] = {"original", "modern", "modern_triggers"};

const char *controller_layout_id(ControllerLayout layout) {
    return layout >= 0 && layout < CONTROLLER_LAYOUT_COUNT ? layout_ids[layout] : layout_ids[0];
}

int controller_layout_from_id(const char *id) {
    int layout;

    if (id == NULL) {
        return -1;
    }
    for (layout = 0; layout < CONTROLLER_LAYOUT_COUNT; layout++) {
        if (strcmp(id, layout_ids[layout]) == 0) {
            return layout;
        }
    }
    return -1;
}

int controller_layout_play_bindings(ControllerLayout layout, int action, int *bindings, int max) {
    int decided = 0, count = 0;
    size_t i;

    for (i = 0; i < sizeof(play_bindings) / sizeof(play_bindings[0]); i++) {
        const PlayBinding *line = &play_bindings[i];

        if (line->layout != layout || line->action != action) {
            continue;
        }
        decided = 1;
        if (line->binding != BINDING_NONE && count < max) {
            bindings[count++] = line->binding;
        }
    }
    return decided ? count : -1;
}

int controller_layout_takes(ControllerLayout layout, int binding) {
    size_t i;

    if (binding == BINDING_NONE) {
        return 0;
    }
    for (i = 0; i < sizeof(play_bindings) / sizeof(play_bindings[0]); i++) {
        if (play_bindings[i].layout == layout && play_bindings[i].binding == binding) {
            return 1;
        }
    }
    return 0;
}

int controller_layout_keeps(ControllerLayout layout, int action, int binding, const int *own_defaults,
                            int default_count) {
    int i;

    if (controller_layout_takes(layout, binding)) {
        return 0;
    }
    if (controller_layout_play_bindings(layout, action, NULL, 0) < 0) {
        return 1; /* an action the layout leaves alone */
    }
    for (i = 0; i < default_count; i++) {
        if (own_defaults[i] == binding) {
            return 0; /* the default the layout moved the action off */
        }
    }
    return 1;
}
