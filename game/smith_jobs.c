/* smith_jobs.c: PC-only. Smith Job Timers (port_smith_jobs, the Gameplay page): the smith's Receive list shows every
   item he holds, the ones not finished in grey with the time left (src/game/ui/trade.c, ui.patch).

   Kept out of the game's files so the game's interface for mods (cmake/mod_hookable.cmake: every function defined
   in the game's code) stays the same. Game thread only. */
#include "common.h"
#include "core/game.h"
#include "gfx/gs.h"
#include "player/player.h"
#include "ui/menu.h"
#include "ui/menu_draw.h"
#include "port/host.h"
#include <stdio.h>

extern LevelRecord weapon_level_records[70];
extern LevelRecord worn_item_level_records[160];
extern LevelDef item_name_defs[380];
extern ColorBytes menu_draw_color;
extern ClockTime current_play_time;
int PlayTime_SecondsBetween(ClockTime start, ClockTime end);

s32 SmithJobs_SecondsLeft(s32 item_number);
void SmithJobs_DrawTime(s32 item_number, GsPackedWord pen);

/* The seconds of play time before the smith has finished the item numbered item_number (151 to 219: a weapon, 221
   to 379: worn), from current_play_time; 0 or less: done. The negation of Smith_BuildItemRings's test of the item:
   the wait is upgrade_wait_minutes of play time from LevelRecord.last_upgraded. */
s32 SmithJobs_SecondsLeft(s32 item_number) {
    LevelRecord *record = item_number < 220 ? &weapon_level_records[item_number - 150] :
                                              &worn_item_level_records[item_number - 220];

    return item_name_defs[item_number].upgrade_wait_minutes * 60 -
           PlayTime_SecondsBetween(record->last_upgraded.time, current_play_time);
}

/* A row of Receive's list before its name is drawn: the colour the name takes (the menus' grey, 0x40, while the
   smith is still at work on the item, else menu_draw_color) and the time left, m:ss in the menus' half-width glyphs
   (0x0800 + (character - 0x20): the digits' cells on every disc), at the row's right end (the cursor bar's, less a
   glyph: the names start a glyph in from its left). */
void SmithJobs_DrawTime(s32 item_number, GsPackedWord pen) {
    ColorBytes grey = menu_draw_color;
    char digits[16];
    u16 text[16];
    s32 left;
    s32 length;
    s32 i;

    if (!port_smith_jobs() || (left = SmithJobs_SecondsLeft(item_number)) <= 0) {
        MenuText_SetColor(menu_draw_color);
        return;
    }
    grey.red = grey.green = grey.blue = 0x40;
    MenuText_SetColor(grey);
    if (left > 999 * 60 + 59) {
        left = 999 * 60 + 59;
    }
    length = snprintf(digits, sizeof(digits), "%d:%02d", (int)(left / 60), (int)(left % 60));
    for (i = 0; i < length; i++) {
        text[i] = (u16)(0x0800 | (digits[i] - 0x20));
    }
    text[length] = 0xFFFF;
    pen.f.lo16 = 0x6FE0 + 0x1240 - 0xA0 - length * 0xA0;
    MenuText_SetPen(pen);
    MenuText_DrawLine(text, 0x1A);
}
