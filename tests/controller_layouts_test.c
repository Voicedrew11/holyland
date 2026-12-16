/* port/sdk/controller_layouts.c: each layout's buttons in play, no button pressing two of the PS2's buttons, and
   settings.json's names.

     controller_layouts_test */
#include <stdio.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "port/controller_layouts.h"
#include "port/controls.h"

static int failed, checked;

static void check(const char *what, int ok) {
    checked++;
    if (!ok) {
        failed++;
        printf("FAIL %s\n", what);
    } else {
        printf("ok   %s\n", what);
    }
}

#define PAD(name) (BINDING_PAD | SDL_GAMEPAD_BUTTON_##name)
#define TRIGGER(name) (BINDING_TRIGGER | SDL_GAMEPAD_AXIS_##name##_TRIGGER)

/* the one button the layout gives the action (0: none or more than one, -1: left to the player) */
static int only(ControllerLayout layout, int action) {
    int given[4];
    int count = controller_layout_play_bindings(layout, action, given, 4);

    return count < 0 ? -1 : count == 1 ? given[0] : 0;
}

static int gives(ControllerLayout layout, int action, int binding) {
    int given[4];
    int count = controller_layout_play_bindings(layout, action, given, 4);
    int i;

    for (i = 0; i < count; i++) {
        if (given[i] == binding) {
            return 1;
        }
    }
    return 0;
}

/* no button the layout gives presses two of the PS2's buttons, and each it gives it also takes */
static int each_button_once(ControllerLayout layout) {
    int seen[64];
    int seen_count = 0;
    int action;

    for (action = 0; action < ACTION_COUNT; action++) {
        int given[4];
        int count = controller_layout_play_bindings(layout, action, given, 4);
        int i, j;

        for (i = 0; i < count; i++) {
            for (j = 0; j < seen_count; j++) {
                if (seen[j] == given[i]) {
                    return 0;
                }
            }
            if (!controller_layout_takes(layout, given[i]) || seen_count == 64) {
                return 0;
            }
            seen[seen_count++] = given[i];
        }
    }
    return 1;
}

int main(void) {
    int layout;
    int action;
    int undecided = 1;

    for (action = 0; action < ACTION_COUNT; action++) {
        undecided &= controller_layout_play_bindings(CONTROLLER_LAYOUT_ORIGINAL, action, NULL, 0) == -1;
    }
    check("Original leaves every action to the player's bindings", undecided);
    check("Original takes no button", !controller_layout_takes(CONTROLLER_LAYOUT_ORIGINAL, PAD(WEST)));

    check("Modern: RB attacks", only(CONTROLLER_LAYOUT_MODERN, ACTION_SQUARE) == PAD(RIGHT_SHOULDER));
    check("Modern: LB casts", only(CONTROLLER_LAYOUT_MODERN, ACTION_TRIANGLE) == PAD(LEFT_SHOULDER));
    check("Modern: X uses the shortcut", only(CONTROLLER_LAYOUT_MODERN, ACTION_SELECT) == PAD(WEST));
    check("Modern: cross and circle left as they are", only(CONTROLLER_LAYOUT_MODERN, ACTION_CROSS) == -1 &&
                                                        only(CONTROLLER_LAYOUT_MODERN, ACTION_CIRCLE) == -1);
    check("Modern: side steps and looking to the sticks",
          only(CONTROLLER_LAYOUT_MODERN, ACTION_L1) == 0 && only(CONTROLLER_LAYOUT_MODERN, ACTION_R1) == 0 &&
              only(CONTROLLER_LAYOUT_MODERN, ACTION_L2) == 0 && only(CONTROLLER_LAYOUT_MODERN, ACTION_R2) == 0);
    check("Modern: start, the d-pad and the hands left as they are",
          only(CONTROLLER_LAYOUT_MODERN, ACTION_START) == -1 && only(CONTROLLER_LAYOUT_MODERN, ACTION_UP) == -1 &&
              only(CONTROLLER_LAYOUT_MODERN, ACTION_WEAPON_SWAP) == -1);

    check("Triggers: RT attacks", only(CONTROLLER_LAYOUT_MODERN_TRIGGERS, ACTION_SQUARE) == TRIGGER(RIGHT));
    check("Triggers: LT casts", only(CONTROLLER_LAYOUT_MODERN_TRIGGERS, ACTION_TRIANGLE) == TRIGGER(LEFT));
    check("Triggers: RB and A act", gives(CONTROLLER_LAYOUT_MODERN_TRIGGERS, ACTION_CROSS, PAD(RIGHT_SHOULDER)) &&
                                        gives(CONTROLLER_LAYOUT_MODERN_TRIGGERS, ACTION_CROSS, PAD(SOUTH)));
    check("Triggers: LB uses the shortcut", only(CONTROLLER_LAYOUT_MODERN_TRIGGERS, ACTION_SELECT) ==
                                                PAD(LEFT_SHOULDER));
    check("Triggers: X left free (no action of the layout's)",
          !controller_layout_takes(CONTROLLER_LAYOUT_MODERN_TRIGGERS, PAD(WEST)));

    /* the player's own buttons in play (issue 361) */
    {
        static const int cross_defaults[2] = {PAD(SOUTH), 0};
        static const int square_defaults[2] = {PAD(WEST), 0};
        static const int l2_defaults[2] = {TRIGGER(LEFT), 0};
        static const int circle_defaults[2] = {PAD(EAST), 0};

        check("Triggers: L3 bound to cross runs",
              controller_layout_keeps(CONTROLLER_LAYOUT_MODERN_TRIGGERS, ACTION_CROSS, PAD(LEFT_STICK),
                                      cross_defaults, 2));
        check("Modern: L3 bound to cross runs", controller_layout_keeps(CONTROLLER_LAYOUT_MODERN, ACTION_CROSS,
                                                                        PAD(LEFT_STICK), cross_defaults, 2));
        check("Triggers: square's default X no longer attacks",
              !controller_layout_keeps(CONTROLLER_LAYOUT_MODERN_TRIGGERS, ACTION_SQUARE, PAD(WEST),
                                       square_defaults, 2));
        check("Modern: L2's default LT no longer looks",
              !controller_layout_keeps(CONTROLLER_LAYOUT_MODERN, ACTION_L2, TRIGGER(LEFT), l2_defaults, 2));
        check("Triggers: a taken button stays the layout's, even bound by the player",
              !controller_layout_keeps(CONTROLLER_LAYOUT_MODERN_TRIGGERS, ACTION_CROSS, TRIGGER(RIGHT),
                                       cross_defaults, 2));
        check("Modern: square bound to Y by the player attacks",
              controller_layout_keeps(CONTROLLER_LAYOUT_MODERN, ACTION_SQUARE, PAD(NORTH), square_defaults, 2));
        check("Modern: circle's own default kept", controller_layout_keeps(CONTROLLER_LAYOUT_MODERN, ACTION_CIRCLE,
                                                                           PAD(EAST), circle_defaults, 2));
        check("Original keeps every binding",
              controller_layout_keeps(CONTROLLER_LAYOUT_ORIGINAL, ACTION_SQUARE, PAD(WEST), square_defaults, 2));
    }

    for (layout = 0; layout < CONTROLLER_LAYOUT_COUNT; layout++) {
        char what[96];

        snprintf(what, sizeof(what), "%s: no button presses two actions", controller_layout_id(layout));
        check(what, each_button_once((ControllerLayout)layout));
        snprintf(what, sizeof(what), "%s: its name read back", controller_layout_id(layout));
        check(what, controller_layout_from_id(controller_layout_id(layout)) == layout);
    }
    check("an unknown name is no layout", controller_layout_from_id("verdite") == -1 &&
                                              controller_layout_from_id(NULL) == -1);
    check("at most `max` written", controller_layout_play_bindings(CONTROLLER_LAYOUT_MODERN_TRIGGERS, ACTION_CROSS,
                                                                   NULL, 0) == 0);

    printf("%d of %d checks passed\n", checked - failed, checked);
    return failed != 0;
}
