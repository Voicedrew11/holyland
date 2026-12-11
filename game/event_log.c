/* The game's events, each with the game time it happened at (KF4_EVENT_LOG, port/include/port/game_pass.h;
   docs/plans/delta-time.md V3): what two runs at different rates must agree on, though their memory need not.

   Each event is a hook on the game function that makes it (the mods' hooks, port/platform/mod_hooks.c): the
   table below names the function, and its replacement writes the line and calls the game's own. A new event is
   a new replacement and a new row. Nothing of the game's is changed, and with KF4_EVENT_LOG unset nothing is hooked.

   A line: the game time (passes; a fraction once the game runs by delta time), the event, then its fields as
   name=value. A creature is `e=<where>:<its type>`, where is the global it lies in and the offset (`name+0x1a0`),
   or its EE address when it is in game RAM: the same in two runs and in two builds, whatever the program's layout.
   A function is its name. Lines in one pass keep the order the game made them in.

   The game's thread. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "entity/entity.h"
#include "port/game_pass.h"
#include "port/host.h"
#include "port/image_symbols.h"
#include "port/mod_api.h"

#define MOD_ID "event-log"

static FILE *out;

static void line_start(const char *event) {
    fprintf(out, "%u %s", (unsigned)port_game_pass(), event);
}

static void line_end(void) {
    fputc('\n', out);
}

/* a creature: the global it lies in and where in it (or its EE address in game RAM), and its type (`-` for none) */
static void field_entity(const char *name, const Entity *entity) {
    const ImageSymbol *symbol = port_image_symbol_at((uintptr_t)entity);
    unsigned type = 0xFFFFu;
    EEWord word = 0;

    if (entity == NULL) {
        fprintf(out, " %s=-", name);
        return;
    }
    if (entity->spawn_info != NULL) {
        type = (unsigned)entity->spawn_info->type_id;
    }
    if (symbol != NULL) {
        fprintf(out, " %s=%s+0x%llx:%u", name, symbol->name,
                (unsigned long long)((uintptr_t)entity - symbol->start), type);
        return;
    }
    if (!ee_word_try(entity, &word)) {
        word = 0;
    }
    fprintf(out, " %s=%x:%u", name, (unsigned)word, type);
}

static void field_int(const char *name, int value) {
    fprintf(out, " %s=%d", name, value);
}

/* a function the game passes (a creature's attack or action): its name, the same in any build; without the
   program's symbols (not Linux) its EE address, the same in two runs of one build */
static void field_function(const char *name, const void *function) {
    const ImageSymbol *symbol = port_image_symbol_at((uintptr_t)function);
    EEWord word = 0;

    if (symbol != NULL && symbol->start == (uintptr_t)function) {
        fprintf(out, " %s=%s", name, symbol->name);
    } else if (function != NULL && ee_word_try(function, &word)) {
        fprintf(out, " %s=%x", name, (unsigned)word);
    } else {
        fprintf(out, " %s=%p", name, function); /* (a function outside the program's image: not expected) */
    }
}

/* ---- The events: one replacement each ------------------------------------------------------------ */

/* hits */
static void (*Attack_HitEntity_game)(void *, void *, Entity *, f32);
static void Attack_HitEntity_logged(void *request, void *extra, Entity *entity, f32 scale) {
    line_start("hit_entity");
    field_entity("e", entity);
    fprintf(out, " scale=%g", (double)scale);
    line_end();
    Attack_HitEntity_game(request, extra, entity, scale);
}

static void (*Attack_HitPlayer_game)(void *, void *);
static void Attack_HitPlayer_logged(void *request, void *extra) {
    line_start("hit_player");
    line_end();
    Attack_HitPlayer_game(request, extra);
}

static int (*Player_LoseHp_game)(int);
static int Player_LoseHp_logged(int amount) {
    line_start("player_hp_lost");
    field_int("amount", amount);
    line_end();
    return Player_LoseHp_game(amount);
}

/* deaths and what they leave */
static void (*EntityEvent_OnDeath_game)(Entity *);
static void EntityEvent_OnDeath_logged(Entity *entity) {
    line_start("death");
    field_entity("e", entity);
    line_end();
    EntityEvent_OnDeath_game(entity);
}

static s32 (*MapItem_DropFromEnemy_game)(Entity *);
static s32 MapItem_DropFromEnemy_logged(Entity *entity) {
    s32 dropped = MapItem_DropFromEnemy_game(entity);

    line_start("item_drop");
    field_entity("e", entity);
    field_int("result", dropped);
    line_end();
    return dropped;
}

static int (*Gold_DropFromEntity_game)(Entity *);
static int Gold_DropFromEntity_logged(Entity *entity) {
    int dropped = Gold_DropFromEntity_game(entity);

    line_start("gold_drop");
    field_entity("e", entity);
    field_int("result", dropped);
    line_end();
    return dropped;
}

static void (*Player_AddExperience_game)(int);
static void Player_AddExperience_logged(int amount) {
    line_start("experience");
    field_int("amount", amount);
    line_end();
    Player_AddExperience_game(amount);
}

/* the creatures' minds */
static void (*EntityAi_SetState_game)(Entity *, u8);
static void EntityAi_SetState_logged(Entity *entity, u8 state) {
    line_start("state");
    field_entity("e", entity);
    field_int("from", entity != NULL ? entity->state : -1);
    field_int("to", state);
    line_end();
    EntityAi_SetState_game(entity, state);
}

static int (*EntityAi_StartAttack_game)(Entity *, void (*)(Entity *), int, int, int);
static int EntityAi_StartAttack_logged(Entity *entity, void (*handler)(Entity *), int run, int bit57, int bits58) {
    line_start("attack_start");
    field_entity("e", entity);
    field_function("attack", (const void *)handler);
    line_end();
    return EntityAi_StartAttack_game(entity, handler, run, bit57, bits58);
}

static int (*EntityAi_StartAction_game)(Entity *, void (*)(Entity *), int);
static int EntityAi_StartAction_logged(Entity *entity, void (*handler)(Entity *), int run_now) {
    line_start("action_start");
    field_entity("e", entity);
    field_function("action", (const void *)handler);
    line_end();
    return EntityAi_StartAction_game(entity, handler, run_now);
}

/* effects, magic, sounds */
static int (*Effect_Spawn_game)(int, void *, void *, Entity *, u16, void *);
static int Effect_Spawn_logged(int effect_id, void *position, void *rotation, Entity *owner_entity, u16 param,
                               void *owner) {
    line_start("effect");
    field_int("id", effect_id);
    field_entity("owner", owner_entity);
    field_int("param", param);
    line_end();
    return Effect_Spawn_game(effect_id, position, rotation, owner_entity, param, owner);
}

static int (*Player_CastMagic_game)(int);
static int Player_CastMagic_logged(int magic_id) {
    line_start("cast");
    field_int("magic", magic_id);
    line_end();
    return Player_CastMagic_game(magic_id);
}

static int (*Sound_PlayTracked_game)(int, int, float *);
static int Sound_PlayTracked_logged(int sound, int unused, float *position) {
    line_start("sound_tracked");
    field_int("id", sound);
    line_end();
    return Sound_PlayTracked_game(sound, unused, position);
}

static int (*Sound_PlayMap_game)(int);
static int Sound_PlayMap_logged(int value) {
    line_start("sound_map");
    field_int("id", value);
    line_end();
    return Sound_PlayMap_game(value);
}

static s32 (*Sound_PlayCommon_game)(s32);
static s32 Sound_PlayCommon_logged(s32 value) {
    line_start("sound_common");
    field_int("id", value);
    line_end();
    return Sound_PlayCommon_game(value);
}

static int (*Sound_PlayMapAt_game)(u8, void *);
static int Sound_PlayMapAt_logged(u8 sound, void *position) {
    line_start("sound_map_at");
    field_int("id", sound);
    line_end();
    return Sound_PlayMapAt_game(sound, position);
}

static int (*Sound_PlayCommonAt_game)(float, int, float *);
static int Sound_PlayCommonAt_logged(float range, int sound, float *position) {
    line_start("sound_common_at");
    field_int("id", sound);
    line_end();
    return Sound_PlayCommonAt_game(range, sound, position);
}

static int (*Sound_PlayFootstep_game)(int);
static int Sound_PlayFootstep_logged(int sound) {
    line_start("footstep");
    field_int("id", sound);
    line_end();
    return Sound_PlayFootstep_game(sound);
}

static int (*Sound_StartTagged_game)(s8, u8, int);
static int Sound_StartTagged_logged(s8 sound, u8 voice, int volume) {
    line_start("sound_tagged");
    field_int("id", sound);
    line_end();
    return Sound_StartTagged_game(sound, voice, volume);
}

/* the world */
static int (*Script_Start_game)(int, int);
static int Script_Start_logged(int script_id, int argument) {
    line_start("script");
    field_int("id", script_id);
    field_int("arg", argument);
    line_end();
    return Script_Start_game(script_id, argument);
}

static int (*MapItem_StartPickup_game)(void *);
static int MapItem_StartPickup_logged(void *node) {
    int started = MapItem_StartPickup_game(node);

    line_start("pickup");
    field_int("result", started);
    line_end();
    return started;
}

static void (*MapChange_StartToMap_game)(int);
static void MapChange_StartToMap_logged(int map) {
    line_start("map_change");
    field_int("to", map);
    line_end();
    MapChange_StartToMap_game(map);
}

static void (*MapChange_StartToPosition_game)(int, void *);
static void MapChange_StartToPosition_logged(int map, void *position) {
    line_start("map_change");
    field_int("to", map);
    line_end();
    MapChange_StartToPosition_game(map, position);
}

/* ---- The table ---------------------------------------------------------------------------------- */

typedef struct {
    const char *function; /* the game's */
    void *logged;         /* its replacement above */
    void **game;          /* where the game's own is kept */
} EventHook;

#define EVENT(name) {#name, (void *)name##_logged, (void **)&name##_game}

static const EventHook events[] = {
    EVENT(Attack_HitEntity),      EVENT(Attack_HitPlayer),        EVENT(Player_LoseHp),
    EVENT(EntityEvent_OnDeath),   EVENT(MapItem_DropFromEnemy),   EVENT(Gold_DropFromEntity),
    EVENT(Player_AddExperience),  EVENT(EntityAi_SetState),       EVENT(EntityAi_StartAttack),
    EVENT(EntityAi_StartAction),  EVENT(Effect_Spawn),            EVENT(Player_CastMagic),
    EVENT(Sound_PlayTracked),     EVENT(Sound_PlayMap),           EVENT(Sound_PlayCommon),
    EVENT(Sound_PlayMapAt),       EVENT(Sound_PlayCommonAt),      EVENT(Sound_PlayFootstep),
    EVENT(Sound_StartTagged),     EVENT(Script_Start),
    EVENT(MapItem_StartPickup),   EVENT(MapChange_StartToMap),    EVENT(MapChange_StartToPosition),
};

void kf4_event_log_start(void) {
    const char *path = getenv("KF4_EVENT_LOG");
    int hooked = 0;

    if (path == NULL || *path == '\0') {
        return;
    }
    out = fopen(path, "w");
    if (out == NULL) {
        fprintf(stderr, "[events] KF4_EVENT_LOG: cannot write %s\n", path);
        return;
    }
    for (size_t i = 0; i < sizeof(events) / sizeof(events[0]); i++) {
        hooked += port_mod_hook(MOD_ID, events[i].function, events[i].logged, events[i].game);
    }
    fprintf(stderr, "[events] logging %d of %zu events to %s\n", hooked, sizeof(events) / sizeof(events[0]), path);
}
