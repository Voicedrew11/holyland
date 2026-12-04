/* automap_guide.c: PC-only. What the automap (game/automap.c, docs/port/AUTOMAP.md) says that the game's data
   does not: the creatures' names, and hand-written guide notes for locks, puzzles and odd objects. The map's
   cheats stand in for an online guide, so these tables grow as the game is played through; everything else
   the map shows comes from the player's disc and the game's memory as it runs.

   - Creatures: the game names no monster anywhere in its data. These are the names of Prima's official
     strategy guide (2004) as the community's creature list has them (cleanhit.wiki, KF4:Creatures), placed on
     the chr.prm records by hit points, experience, resistances and drops (decomp/docs/GAME_DATA.md,
     "Monsters"; the decomp's enemy/ files carry the same names). A record not listed shows as
     "Creature (#record)".
   The names and hints are in English (OWN_WORD) and given in the language played (port/own_text.h).
   - Hints: by map and map object (its index in the map's object list, the map file's order: the same every
     visit; the full map's hover label shows it with the hints cheat, e.g. "#45"), or by map and entity spawn
     (the spawn record's index, "spawn #8"). Shown with the hints cheat. Write what the player needs to know,
     not the game's text. */
#include <stddef.h>

#include "port/automap.h"
#include "port/own_text.h"

typedef struct {
    int record;
    const char *name;
} CreatureName;

static const CreatureName creature_names[] = {
    {0, OWN_WORD("Maneater")},
    {2, OWN_WORD("Green Slime")},
    {3, OWN_WORD("Poison Slime")},
    {5, OWN_WORD("Scorpion")},
    {6, OWN_WORD("Spider")},
    {7, OWN_WORD("Giant Spider")},
    {8, OWN_WORD("Acid Crawler (large)")},
    {9, OWN_WORD("Dragon Fly")},
    {10, OWN_WORD("Blood Bat")},
    {11, OWN_WORD("Beetle (small)")},
    {12, OWN_WORD("Critter")},
    {13, OWN_WORD("Snake")},
    {14, OWN_WORD("Lava Lizard")},
    {15, OWN_WORD("Fire Lord")},
    {16, OWN_WORD("Salamander")},
    {17, OWN_WORD("Widdacona")},
    {18, OWN_WORD("Phagos")},
    {19, OWN_WORD("Beetle (very large)")},
    {20, OWN_WORD("Giant Beetle")},
    {21, OWN_WORD("Living Statue")},
    {22, OWN_WORD("Stone Guardian")},
    {23, OWN_WORD("Sentinel")},
    {24, OWN_WORD("Living Armor")},
    {25, OWN_WORD("Golden Statue")},
    {27, OWN_WORD("Sol")},
    {30, OWN_WORD("Watcher")},
    {31, OWN_WORD("Slasher")},
    {32, OWN_WORD("Giant")},
    {33, OWN_WORD("Malformed Giant")},
    {34, OWN_WORD("Earth King")},
    {35, OWN_WORD("Genan")},
    {36, OWN_WORD("Fadin")},
    {37, OWN_WORD("Master Fadin")},
    {38, OWN_WORD("Lava Face")},
    {39, OWN_WORD("Beetle (white)")},
    {40, OWN_WORD("Makara")},
    {41, OWN_WORD("Aqualizard")},
    {42, OWN_WORD("Beetle (medium)")},
    {43, OWN_WORD("Seafang")},
    {44, OWN_WORD("Widda (large)")},
    {45, OWN_WORD("Widda Queen")},
    {46, OWN_WORD("Widda Archer (large)")},
    {47, OWN_WORD("Skull")},
    {49, OWN_WORD("Dark Flower")},
    {50, OWN_WORD("Skeleton Soldier (round shield)")},
    {51, OWN_WORD("Skeleton Soldier (square shield)")},
    {52, OWN_WORD("Skeleton Soldier (axe)")},
    {53, OWN_WORD("Skeleton Archer (small)")},
    {54, OWN_WORD("Skeleton")},
    {55, OWN_WORD("Zombie")},
    {56, OWN_WORD("Living Dead")},
    {57, OWN_WORD("Ancient King")},
    {58, OWN_WORD("High Skeleton (small)")},
    {59, OWN_WORD("Minion")},
    {60, OWN_WORD("Bell")},
    {61, OWN_WORD("Mummy")},
    {62, OWN_WORD("Ancient Mummy")},
    {64, OWN_WORD("Giant Leader")},
    {66, OWN_WORD("Malice")},
    {67, OWN_WORD("Fire Elemental")},
    {68, OWN_WORD("Earth Elemental")},
    {69, OWN_WORD("Wind Elemental")},
    {70, OWN_WORD("Water Elemental")},
    {71, OWN_WORD("Dark Succubus")},
    {72, OWN_WORD("Dark Knight")},
    {73, OWN_WORD("Dark Soldier")},
    {74, OWN_WORD("Fire Genie")},
    {75, OWN_WORD("Greater Demon")},
    {76, OWN_WORD("Dark Archer")},
    {78, OWN_WORD("Dark Sorcerer")},
    {80, OWN_WORD("Ice Golem")},
    {81, OWN_WORD("Larva")},
    {82, OWN_WORD("Dark Puppet")},
    {83, OWN_WORD("Dark Bird")},
    {84, OWN_WORD("Para Stool")},
    {85, OWN_WORD("Reaper")},
    {86, OWN_WORD("Crow")},
    {87, OWN_WORD("Stool")},
    {91, OWN_WORD("Eye pedestal")},
    {92, OWN_WORD("Expedition Archer")},
    {93, OWN_WORD("Expedition Soldier")},
    {97, OWN_WORD("Lee Maynor")},
    {98, OWN_WORD("Widda (armored)")},
    {99, OWN_WORD("The Dark One")},
    {150, OWN_WORD("Skeleton Soldier")},
    {151, OWN_WORD("Blue Spider")},
    {152, OWN_WORD("Beetle")},
    {154, OWN_WORD("Skeleton with a hammer")},
    {155, OWN_WORD("Mutant Wall")},
    {156, OWN_WORD("Mutant Floor")},
    {157, OWN_WORD("Mutant Ceiling")},
    {158, OWN_WORD("Lava Bird")},
    {159, OWN_WORD("Onyx")},
    {160, OWN_WORD("Widda")},
    {161, OWN_WORD("Widda Archer (small)")},
    {164, OWN_WORD("High Skeleton (large)")},
    {165, OWN_WORD("Acid Crawler (small)")},
    {167, OWN_WORD("High Skeleton Soldier")},
    {168, OWN_WORD("Skeleton Archer (large)")},
    {171, OWN_WORD("Widda Archer")},
};

const char *Automap_CreatureName(int record) {
    size_t i;

    for (i = 0; i < sizeof(creature_names) / sizeof(creature_names[0]); i++) {
        if (creature_names[i].record == record) {
            return port_own_text(creature_names[i].name);
        }
    }
    return NULL;
}

/* ---- Whose page a person's variant record is -------------------------------------------------------
   A person's name is read from his Recollection page (record 100 + page), or his model's; a variant record
   with neither is listed here with the record whose page is his. */
static const struct {
    int record, page_record;
} person_pages[] = {
    {162, 104}, /* Lynn Genne later in the story (map 004, by her father's grave) */
};

int Automap_PersonPage(int record) {
    size_t i;

    for (i = 0; i < sizeof(person_pages) / sizeof(person_pages[0]); i++) {
        if (person_pages[i].record == record) {
            return person_pages[i].page_record;
        }
    }
    return -1;
}

/* ---- What a hazard is -----------------------------------------------------------------------------
   Hazard effect 4 (CollisionMesh.hazard_strips, Collision_GetSurfaceEffect) is lava on every map that has it,
   and the automap draws it as lava (PORT_AUTOMAP_FIRE) everywhere. The game has no "sea" kind of it: the
   player standing in it (Player_CollideWithMap sets ground_effect_kind) takes 10 HP a frame
   (Player_UpdateStatus), moves and sinks slowly (Player_Move's row 4 of player_top_speed and player_gravity:
   6 and 0.03), and steps with footstep sound 0x27; an entity in it takes up to 50 less its fire resistance
   (EntityCollision_ApplySurfaceEffect: EntityParams.resist_fire). Water is another strip list
   (CollisionMesh.water_strips: swimming, status bits 38-39), drawn blue; poisoned or corroding water is
   hazard effects 1-3 or 5 laid on water strips.
   The maps with effect 4, each looked at in the game standing in it (November 2026): 000 Village Ruins (the
   lava north and east of the save point's ruin), 018 and 019 The Forge, 024 The Cavern of Lava, 025 The Fire
   Lord's Domain, 099 Palace of Oath Exterior (the pools beside the path), 102 The Ancient City, Level 3,
   East, and 116 The Treasury. 000 and 099 were listed here as the sea until then, and drawn as deep water. */

/* ---- Hints ------------------------------------------------------------------------------------------
   AUTOMAP_OBJECT: a map object (map, object index); AUTOMAP_SPAWN: an entity (map, spawn index). */
enum { AUTOMAP_OBJECT, AUTOMAP_SPAWN };

typedef struct {
    int what;
    int map;
    int index; /* -1: every one of its kind on the map (the spawns: every spawn of that chr record, see below) */
    int record; /* AUTOMAP_SPAWN with index -1: the chr.prm record */
    const char *hint;
} AutomapHint;

static const AutomapHint hints[] = {
    /* The King's Throne, Upper (006): the eight eye pedestals before the room whose ceiling drops (Prima's
       walkthrough). The pedestal spawned in mode 1 is the one that does not follow the player. */
    {AUTOMAP_SPAWN, 6, -1, 91,
     OWN_WORD("Find the eye that does not follow you and strike it: that closes all the eyes (the pressure plate "
              "past them drops the ceiling of the room beyond)")},
    /* The King's Throne, Lower (007): the bell (record 60) */
    {AUTOMAP_SPAWN, 7, -1, 60, OWN_WORD("Strike or shoot the bell to bring down the skeletons around it")},
};

const char *Automap_ObjectHint(int map, int object) {
    size_t i;

    for (i = 0; i < sizeof(hints) / sizeof(hints[0]); i++) {
        if (hints[i].what == AUTOMAP_OBJECT && hints[i].map == map && hints[i].index == object) {
            return port_own_text(hints[i].hint);
        }
    }
    return NULL;
}

const char *Automap_SpawnHint(int map, int spawn, int record) {
    size_t i;

    for (i = 0; i < sizeof(hints) / sizeof(hints[0]); i++) {
        if (hints[i].what == AUTOMAP_SPAWN && hints[i].map == map &&
            (hints[i].index == spawn || (hints[i].index < 0 && hints[i].record == record))) {
            return port_own_text(hints[i].hint);
        }
    }
    return NULL;
}
