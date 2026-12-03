/* arachnophobia.c: PC-only. Arachnophobia mode, the game's side (game/arachnophobia.h). */
#include "arachnophobia.h"

#include "arachnophobia_skin.h"
#include "common.h"
#include "gfx/gs.h"
#include "port/host.h"

#include <stddef.h>
#include <stdint.h>

/* One spider: its chr.prm record, its model's legs and its face's texels */
typedef struct {
    u16 record;     /* EntitySpawnInfo.type_id, EntityPoolSlot.head.fields.unk2 */
    u16 part_count; /* its model's parts: the legs are counted on this model, so another is left whole */
    u8 first_leg;   /* the legs are parts first_leg to first_leg + LEG_PARTS - 1 */
    SkinFace face;
} Spider;

#define LEG_PARTS 32 /* eight legs of four parts, each hanging off the one before */

/* ALPHA_2, the blend of the parts' second pass (context 2: the shine, a picture of the map's mapped by the normals,
   which every batch of the spiders' has): the game's, Cd * As + Cs (Entity_DrawAll and Entity_PrepareModelDraw set
   it), the frame scaled by the shine's alpha and its colour added, which greys and mottles plain white; and none, Cd:
   the frame as the first pass left it, the skin times the light */
#define SHINE_ADDED 9
#define SHINE_NONE 0x45

void Packet_BeginGsRegisters(void);
void Packet_AddGsRegister(int reg, s64 value);
void Packet_EndGsRegisters(void);

#include "arachnophobia_faces.inc"
#define FACE(runs) {0, runs, sizeof(runs) / sizeof(runs[0])}

static const Spider spiders[] = {
    {6, 39, 7, FACE(face_spider)},         /* Spider, chr/c0006.chr */
    {151, 44, 12, FACE(face_blue_spider)}, /* Blue Spider, c0151 */
    {7, 44, 12, FACE(face_giant_spider)},  /* Giant Spider, c0007: the Blue Spider's model, larger */
};
#define SPIDER_COUNT (sizeof(spiders) / sizeof(spiders[0]))

/* the white skins, built once a run (a model's table is the same each time it is loaded); a spider's table is at
   most two 256 x 256 pictures and their colours, 0x20A40 bytes */
#define SKIN_ROOM 0x24000
typedef struct {
    int tried; /* skin_build was asked (size 0: it refused the table) */
    size_t size;
    uint8_t bytes[SKIN_ROOM] __attribute__((aligned(16))); /* (DMA reads the chunks a quadword at a time) */
} Skin;
static Skin skins[SPIDER_COUNT];

/* the model being drawn with its changes, until Arachnophobia_EndDraw */
static struct {
    ModelInstance *model;
    sptr texture_data; /* its own */
    int shine_off;     /* the second pass's blend queued as SHINE_NONE */
    uint32_t hidden;  /* the legs hidden for this draw, bit n for part first_leg + n (the others were hidden already) */
    const Spider *spider;
} drawing;

static const Spider *spider_of_record(int record) {
    size_t i;

    for (i = 0; i < SPIDER_COUNT; i++) {
        if (spiders[i].record == record) {
            return &spiders[i];
        }
    }
    return NULL;
}

/* the entity's spider while the mode is on, or NULL */
static const Spider *spider_of_entity(const Entity *entity) {
    if (!port_arachnophobia() || entity->spawn_info == NULL) {
        return NULL;
    }
    return spider_of_record(entity->spawn_info->type_id);
}

/* the spider whose pool block holds the model's texture table, or NULL: the model is not a spider's */
static const Spider *spider_of_model(const ModelInstance *model) {
    int i;

    if (model->texture_data == 0) {
        return NULL;
    }
    for (i = 0; i < ENTITY_POOL_SLOT_COUNT; i++) {
        const EntityPoolSlot *slot = &entity_pool_slots[i];
        const Spider *spider;

        if (slot->head.fields.kind != ENTITY_POOL_READY || slot->base_address == NULL) {
            continue;
        }
        spider = spider_of_record(slot->head.fields.unk2);
        if (spider != NULL && model->texture_data == (sptr)(slot->base_address + ((const EntityPoolData *)slot->base_address)->texture_data)) {
            return spider;
        }
    }
    return NULL;
}

/* the spider's white skin, built from the model's table the first time; 0 if it has none */
static sptr skin_of(const Spider *spider, const ModelInstance *model) {
    Skin *skin = &skins[spider - spiders];
    const uint8_t *table = (const uint8_t *)model->texture_data;

    if (!skin->tried) {
        skin->tried = 1;
        skin->size = skin_build(table, skin_table_size(table, SKIN_ROOM), &spider->face, skin->bytes, sizeof(skin->bytes));
    }
    return skin->size != 0 ? (sptr)skin->bytes : 0;
}

static void hide_legs(const Spider *spider, ModelInstance *model) {
    int i;

    drawing.hidden = 0;
    if (model->parts == NULL || model->part_count != spider->part_count) {
        return;
    }
    for (i = 0; i < LEG_PARTS; i++) {
        ModelPart *part = &model->parts[spider->first_leg + i];

        if (!(MODEL_PART_FLAG_WORD(part) & MODEL_PART_BIT40)) {
            MODEL_PART_FLAG_WORD(part) |= MODEL_PART_BIT40;
            drawing.hidden |= 1u << i;
        }
    }
}

/* the second pass's blend, queued in the packet chain before the model's draws */
static void set_shine(s64 alpha) {
    Packet_BeginGsRegisters();
    Packet_AddGsRegister(GS_REG_ALPHA_2, alpha);
    Packet_EndGsRegisters();
}

/* the model's changes start: what it was is kept for Arachnophobia_EndDraw */
static void begin(ModelInstance *model, const Spider *spider) {
    if (drawing.model != NULL) {
        Arachnophobia_EndDraw(drawing.model);
    }
    drawing.model = model;
    drawing.spider = spider;
    drawing.texture_data = model->texture_data;
    hide_legs(spider, model);
}

void Arachnophobia_BeginDraw(ModelInstance *model) {
    const Spider *spider;
    sptr skin;

    if (!port_arachnophobia()) {
        return;
    }
    spider = spider_of_model(model);
    if (spider == NULL) {
        return;
    }
    begin(model, spider);
    skin = skin_of(spider, model);
    if (skin != 0) {
        model->texture_data = skin;
    }
    set_shine(SHINE_NONE);
    drawing.shine_off = 1;
}

void Arachnophobia_BeginShadow(ModelInstance *shadow, const Entity *entity) {
    const Spider *spider = spider_of_entity(entity);

    if (spider != NULL) {
        begin(shadow, spider);
    }
}

void Arachnophobia_EndDraw(ModelInstance *model) {
    int i;

    if (drawing.model == NULL || drawing.model != model) {
        return;
    }
    model->texture_data = drawing.texture_data;
    if (drawing.shine_off) {
        set_shine(SHINE_ADDED);
    }
    for (i = 0; i < LEG_PARTS; i++) {
        if (drawing.hidden & (1u << i)) {
            MODEL_PART_FLAG_WORD(&model->parts[drawing.spider->first_leg + i]) &= ~MODEL_PART_BIT40;
        }
    }
    drawing.model = NULL;
    drawing.spider = NULL;
    drawing.hidden = 0;
    drawing.shine_off = 0;
}

int Arachnophobia_Silenced(const Entity *entity) {
    return spider_of_entity(entity) != NULL;
}
