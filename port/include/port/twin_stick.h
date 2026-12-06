/* Modern twin-stick controls (port/sdk/twin_stick.c), ported from Verdite1 (the KF1 port's
   patches/Analog.cs): the left stick walks and steps sideways, the right stick turns and looks. On the
   PS2 the left stick is the d-pad (it walks and turns) and the right stick only looks up and down, each
   all or nothing past half its throw (Input_ReadPort).

   The speeds stay the game's: a stick at full throw walks, turns and looks at the top speeds the
   d-pad and L2 / R2 reach (Player_Move's top_speed, top_turn, top_look: weight, ailments, water and
   running all still apply), and less in proportion. The right stick's turn and look are those times the
   Stick Turn Speed (port_twin_stick_view_speed: 1x, the game's, unless the player opts in to up to 3x). Turning and looking are direct, with no easing: the
   stick asks for a speed and gets it, and the view stops when the stick is let go. Pushing the right
   stick up looks up (the PS2's right stick is the other way round). Walking is direct too; released,
   the game slows the player as it always has. With twin-stick off (the PS2's controls, Verdite1's
   "3D") the game's own easing is untouched.

   The game sees the sticks as its own buttons, so all that reads them still works: running (the action
   button with a direction), the ladders, the masks that stop the player moving. Only the size of each
   speed is the stick's.

   Off by default (settings.json "controls": "twin_stick"; the player menu's Controls tab). Off while a pad
   script plays or one is recorded, so runs stay the same (KF4_TWIN_STICK_SCRIPTED=1 keeps it on, to test
   it: tests/twin_stick.pad). */
#ifndef PORT_TWIN_STICK_H
#define PORT_TWIN_STICK_H

/* The four axis bytes of the pad's report, 0x80 at rest: right x, right y, left x, left y (up and left
   are the low values) */
typedef struct {
    unsigned char right_x, right_y, left_x, left_y;
} PadSticks;

/* The game's buttons for moving (forward_button to look_up_button: Input_SetDefaultControls, and the
   game's own controls option), as pad bits */
typedef struct {
    unsigned short forward, back, turn_left, turn_right, step_left, step_right, look_up, look_down;
} MoveButtons;

/* The player's four speeds a frame (PlayerState): walk (+ forward), strafe (+ right), turn (radians,
   + right), look (radians, + the way look_down_button moves it: up on the screen) */
typedef struct {
    float walk, strafe, turn, look;
} PlayerSpeeds;

/* This frame's limits (Player_Move's locals) */
typedef struct {
    float top_speed, top_turn, top_look;
} SpeedLimits;

/* 1 while twin-stick controls apply: the setting is on and no pad script plays or is recorded */
int port_twin_stick_on(void);
void port_twin_stick_replayed(int on); /* (port/sdk/libpad.c) a recording's ts= at this vblank: on, off, or -1 none */
int port_twin_stick_setting(void);
void port_twin_stick_set(int on);

/* Stick Turn Speed (settings.json "controls": "stick_turn_speed", the Controls tab): the right stick's top turn and
   look speeds in percent of the game's, PORT_TWIN_STICK_VIEW_SPEED_MIN (the game's, the default) to _MAX; a value
   outside is clamped. The d-pad, keys and the PS2's layout keep the game's speeds. */
#define PORT_TWIN_STICK_VIEW_SPEED_MIN 100
#define PORT_TWIN_STICK_VIEW_SPEED_MAX 300
int port_twin_stick_view_speed(void);
void port_twin_stick_set_view_speed(int percent);
/* The setting as a multiplier while twin-stick controls apply (port_twin_stick_on), else 1: what Auto attack
   tracking matches with a controller (port_attack_tracking_scale) */
float port_twin_stick_view_scale(void);

/* Invert Right Stick X / Y (settings.json "controls": "invert_stick_x", "invert_stick_y", the Controls tab): the
   controller's right stick read the other way along that axis, in both layouts (port/sdk/libpad.c flips the byte as
   it reads the controller, so keys bound to the right stick's directions, pad scripts and replays are untouched).
   Off by default. */
int port_right_stick_invert_x(void);
int port_right_stick_invert_y(void);
void port_right_stick_set_invert_x(int on);
void port_right_stick_set_invert_y(int on);

/* An axis byte (0x80 the middle) mirrored about the middle: 0x80 stays, 0x00 becomes 0xFF, 0xFF becomes 0x01 */
unsigned char stick_byte_inverted(unsigned char byte);

/* (Player_Update) The held buttons with the sticks' own (the d-pad and L2 / R2 bits Input_ReadPort
   added from them: what `held` has that `pad_held`, the pad's report, has not) put back as twin-stick
   ones: the left stick forward, back and the two side steps, the right stick the two turns and the
   two looks (up: look_down_button), each from out of its deadzone. */
unsigned short twin_stick_held(unsigned short held, unsigned short pad_held, PadSticks sticks, MoveButtons buttons);

/* (the game loop, after each Input_Update in play) The pad's held or pressed buttons (`buttons`, with
   `pad_buttons` the pad's own report of the same) without those the sticks made (Input_ReadPort: the d-pad
   from the left stick, L2 / R2 from the right) that are bound to one of `actions` (attack, magic, ...). In
   twin-stick play the sticks only walk, turn and look: on the PS2 pushing the right stick up pressed R2, so
   with Attack on R2 it attacked (issue #267). The sticks' moving buttons are left for twin_stick_held. */
unsigned short twin_stick_without_actions(unsigned short buttons, unsigned short pad_buttons, unsigned short actions);

/* (Player_Update, for Ladder_DispatchPad only) twin_stick_held's buttons as a ladder should read them. A
   ladder lets go of the player at a side step, or a turn without forward or back, so: of the left stick's
   buttons only its main direction's (mostly up or down climbs, mostly sideways steps off), and none of the
   right stick's turns (it turns the view as the mouse does, pressing nothing). Buttons the pad itself holds
   (`pad_held`: keys, the d-pad) are kept. */
unsigned short twin_stick_ladder_held(unsigned short held, unsigned short pad_held, PadSticks sticks,
                                      MoveButtons buttons);

/* (Player_Move, after the buttons have moved the speeds to `after`) The speeds with each axis the
   sticks drive set by them: an axis is driven while its stick is out of the deadzone and `buttons`,
   the held buttons as Player_Move has them, still has its bits (the game's masks took nothing away).
   A turn or look the stick drove last call and nothing asks for now is stopped (0). The rest are
   `after`. Remembers which of the two the stick drove (port_twin_stick_state keeps it). */
PlayerSpeeds twin_stick_speeds(PlayerSpeeds after, PadSticks sticks, SpeedLimits limits, MoveButtons move,
                               unsigned short buttons);

/* Save states: which of the turn and look the stick drove */
struct PortStateIo; /* (savestate.h) */
void port_twin_stick_state(struct PortStateIo *io);

#endif
