/* arachnophobia.c: PC-only. Arachnophobia mode, the game's side (game/arachnophobia.h). */
#include "arachnophobia.h"

#include "arachnophobia_billboard.h"
#include "arachnophobia_picture.h"
#include "common.h"
#include "gfx/gs.h"
#include "map/map.h"
#include "port/host.h"
#include "port/platform.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* The picture: a box of the square it fills (tools/arachnophobia_puppy.py) */
typedef struct {
    int x0, y0, x1, y1;
} PuppyBox;
#include "arachnophobia_puppy.inc"

/* One spider: its chr.prm record and the picture's colours for it */
typedef struct {
    u16 record;       /* EntitySpawnInfo.type_id, EntityPoolSlot.head.fields.unk2 */
    uint8_t tint[3];  /* R, G, B the picture's colours are multiplied by, out of 255 */
} Spider;

static const Spider spiders[] = {
    {6, {255, 255, 255}},   /* Spider, chr/c0006.chr */
    {151, {120, 160, 255}}, /* Blue Spider, c0151: a blue puppy */
    {7, {255, 255, 255}},   /* Giant Spider, c0007: the Blue Spider's model, larger */
};

/* The picture's height for the model's reach (ModelInstance.radius: the Spider's is 100, its legs' span about 200 and
   its body about 55 high), standing on the model's position (the world's y is down: up is negative y) */
#define HEIGHT_PER_RADIUS 1.8f
#define SPIDER_COUNT (sizeof(spiders) / sizeof(spiders[0]))

#define MOST_PARTS 64 /* (a spider's model has 39 or 44) */

extern f32 world_screen_matrix[0x60];
extern f32 world_view_matrix[0x10];
extern f32 view_screen_matrix[0x10];
extern int packet_quadwords_used; /* gfx/packet_buffer.c */
extern int packet_buffers_size;
u32 *Packet_Alloc(int quadwords);
void Packet_AppendToChain(u32 *packet, u32 *packet_end);
void GsDraw_QueueFlush(void);
int NativeDraw_CameraMode(void);
int NativeDraw_Picture(ModelInstance *model, int kind, const void *owner, u32 part, const f32 place[4][4],
                       const void *block, u32 qwords, u32 key, u32 gen, const f32 tint[3]);

/* the pictures' tables, built once a run from each spider's own (a model's table is the same each time it is loaded);
   a spider's table is at most two 256 x 256 pictures and their colours, 0x20A40 bytes */
#define TABLE_ROOM 0x24000
typedef struct {
    int tried; /* picture_build was asked (size 0: it refused the table) */
    size_t size;
    PicturePlace place;
    /* the native draw's mesh (billboard_block), made again when the model's reach or alpha changes */
    uint32_t mesh[BILLBOARD_BLOCK_QWORDS * 4] __attribute__((aligned(16)));
    u32 mesh_gen; /* 0: not made yet */
    float mesh_half_width, mesh_half_height;
    uint8_t mesh_alpha;
    uint8_t colours[256 * 4]; /* the picture's colours with the spider's tint */
    uint8_t bytes[TABLE_ROOM] __attribute__((aligned(16))); /* (DMA reads the chunks a quadword at a time) */
} PuppyTable;
static PuppyTable tables[SPIDER_COUNT];

#define RD_KIND_ENTITY_DRAW 5        /* port/render.h's RD_KIND_ENTITY */
#define PICTURE_PART 0x100u          /* the picture's part number in the draw's identity: past any model's parts */
#define MESH_KEY 0xFE000000u         /* the meshes' keys for the native draw's cache, past any EE address */

/* the model being drawn with its changes, until Arachnophobia_EndDraw */
static struct {
    ModelInstance *model;
    const Spider *spider;
    sptr texture_data; /* its own */
    uint64_t hidden;   /* the parts hidden for this draw, bit n for part n (the others were hidden already) */
    int picture;       /* the picture's table was sent: draw it after the model */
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
    if (!port_arachnophobia() || entity == NULL || entity->spawn_info == NULL) {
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

/* the spider's table holding the picture, built from the model's the first time; NULL if it has none */
static const PuppyTable *table_of(const Spider *spider, const ModelInstance *model) {
    PuppyTable *table = &tables[spider - spiders];
    const uint8_t *own = (const uint8_t *)model->texture_data;

    if (!table->tried) {
        const IndexedPicture puppy = {PUPPY_SIDE, puppy_texels, table->colours};
        int i;

        table->tried = 1;
        for (i = 0; i < 256 * 4; i++) {
            int channel = i % 4;
            table->colours[i] = channel == 3 ? puppy_colours[i]
                                             : (uint8_t)(puppy_colours[i] * spider->tint[channel] / 255);
        }
        table->size = picture_build(own, picture_table_size(own, TABLE_ROOM), &puppy, table->bytes,
                                    sizeof(table->bytes), &table->place);
        if (table->size == 0) {
            port_event("arachnophobia: spider %d's textures are not as expected; it is drawn as nothing", spider->record);
        }
    }
    return table->size != 0 ? table : NULL;
}

static void hide_parts(ModelInstance *model) {
    int i;

    drawing.hidden = 0;
    if (model->parts == NULL || model->part_count > MOST_PARTS) {
        return;
    }
    for (i = 0; i < model->part_count; i++) {
        ModelPart *part = &model->parts[i];

        if (!(MODEL_PART_FLAG_WORD(part) & MODEL_PART_BIT40)) {
            MODEL_PART_FLAG_WORD(part) |= MODEL_PART_BIT40;
            drawing.hidden |= (uint64_t)1 << i;
        }
    }
}

/* the model's changes start: what it was is kept for Arachnophobia_EndDraw */
static void begin(ModelInstance *model, const Spider *spider) {
    if (drawing.model != NULL) {
        Arachnophobia_EndDraw(drawing.model);
    }
    drawing.model = model;
    drawing.spider = spider;
    drawing.texture_data = model->texture_data;
    drawing.picture = 0;
    hide_parts(model);
}

void Arachnophobia_BeginDraw(ModelInstance *model) {
    const Spider *spider;
    const PuppyTable *table;

    if (!port_arachnophobia()) {
        return;
    }
    spider = spider_of_model(model);
    if (spider == NULL) {
        return;
    }
    begin(model, spider);
    table = table_of(spider, model);
    if (table != NULL) {
        model->texture_data = (sptr)table->bytes;
        drawing.picture = 1;
    }
}

void Arachnophobia_BeginShadow(ModelInstance *shadow, const Entity *entity) {
    const Spider *spider = spider_of_entity(entity);

    if (spider != NULL) {
        begin(shadow, spider);
    }
}

/* ---- The picture's triangles ------------------------------------------------------------------------------------------ */

#define GS_ST 0x02
#define GS_RGBAQ 0x01
#define GS_XYZF2 0x04
#define GS_FOGCOL 0x3D
#define PRIM_TRIANGLE 3
#define PRIM_TME 0x10
#define PRIM_FGE 0x20
#define PRIM_ABE 0x40
#define CELLS (BILLBOARD_SIDE - 1)
#define VERTICES (CELLS * CELLS * 6) /* two triangles a cell of the grid */
#define STATE_REGISTERS 3
#define PICTURE_QUADWORDS (1 + STATE_REGISTERS + 1 + VERTICES * 3) /* an A+D tag and its registers, then a PACKED tag
                                                                      and ST, RGBAQ, XYZF2 a vertex */

static int colour_level(f32 tint) {
    return tint <= 0.0f ? 0 : tint >= 255.0f ? 255 : (int)tint;
}

static u64 *put_register(u64 *at, int reg, u64 value) {
    at[0] = value;
    at[1] = (u64)reg;
    return at + 2;
}

static u64 float_bits(float f) {
    u32 bits;

    memcpy(&bits, &f, sizeof(bits));
    return bits;
}

/* One vertex in PACKED's ST, RGBAQ and XYZF2 (Q 1: the texture coordinates are the screen's, as a flat mesh's) */
static u64 *put_vertex(u64 *at, const BillboardPoint *p, float s, float t, const u8 rgba[4]) {
    at[0] = float_bits(s) | float_bits(t) << 32;
    at[1] = float_bits(1.0f);
    at[2] = (u64)rgba[0] | (u64)rgba[1] << 32;
    at[3] = (u64)rgba[2] | (u64)rgba[3] << 32;
    at[4] = ((u64)p->x & 0xFFFF) | ((u64)p->y & 0xFFFF) << 32;
    at[5] = ((u64)p->z & 0xFFFFFF) << 4 | (u64)p->fog << 36;
    return at + 6;
}

/* One VIF DIRECT packet of GIF data appended to the game's chain (as game/hud_packet.c's): the picture's texture, the
   model's fog colour, and the grid's triangles, in the GS state the game set for the model */
static void queue_picture(const ModelInstance *model, const PicturePlace *place, const BillboardPoint grid[BILLBOARD_POINTS]) {
    static const int corners[6][2] = {{0, 0}, {1, 0}, {0, 1}, {1, 0}, {1, 1}, {0, 1}}; /* (across, down) in a cell */
    float s0 = (float)puppy_box.x0 / PUPPY_SIDE, s1 = (float)puppy_box.x1 / PUPPY_SIDE;
    float t0 = (float)puppy_box.y0 / PUPPY_SIDE, t1 = (float)puppy_box.y1 / PUPPY_SIDE;
    u8 rgba[4];
    u32 *start;
    u64 *at;
    int cell;
    int k;

    rgba[0] = (u8)colour_level(model->colour_red);
    rgba[1] = (u8)colour_level(model->colour_green);
    rgba[2] = (u8)colour_level(model->colour_blue);
    rgba[3] = (u8)colour_level(model->alpha < 128.0f ? model->alpha : 128.0f);
    if (NativeDraw_CameraMode() == 1) { /* the mirror image: the picture upside down */
        float t = t0;

        t0 = t1;
        t1 = t;
    }
    GsDraw_QueueFlush(); /* the VU1's own GIF packets out before ours */
    start = Packet_Alloc(2 + PICTURE_QUADWORDS + 1);
    start[0] = 0x10000000u | (u32)(PICTURE_QUADWORDS + 1); /* DMA cnt */
    start[1] = start[2] = start[3] = 0;
    start[4] = start[5] = start[6] = 0;                    /* VIF NOP */
    start[7] = 0x50000000u | (u32)PICTURE_QUADWORDS;       /* VIF DIRECT */
    at = (u64 *)(start + 8);
    at[0] = (u64)STATE_REGISTERS | (u64)1 << 60; /* NREG 1 */
    at[1] = 0xE;                                 /* A+D */
    at += 2;
    at = put_register(at, GS_REG_TEXFLUSH, 0);
    at = put_register(at, GS_REG_TEX0_1, picture_tex0(place));
    at = put_register(at, GS_FOGCOL, (u64)((const MapFogBlockValues *)model->fog_block)->unk10);
    at[0] = (u64)VERTICES | (u64)1 << 15 /* EOP */ | (u64)1 << 46 /* PRE */ |
            (u64)(PRIM_TRIANGLE | PRIM_TME | PRIM_FGE | (rgba[3] < 0x80 ? PRIM_ABE : 0)) << 47 | (u64)3 << 60 /* NREG 3, PACKED */;
    at[1] = GS_ST | GS_RGBAQ << 4 | GS_XYZF2 << 8;
    at += 2;
    for (cell = 0; cell < CELLS * CELLS; cell++) {
        for (k = 0; k < 6; k++) {
            const BillboardPoint *p = &grid[(cell / CELLS + corners[k][1]) * BILLBOARD_SIDE + cell % CELLS + corners[k][0]];

            at = put_vertex(at, p, s0 + (s1 - s0) * p->across, t0 + (t1 - t0) * p->down, rgba);
        }
    }
    Packet_AppendToChain(start, (u32 *)at);
}

/* the picture as a part of the spider's model, drawn natively: its mesh made again when what it holds changed */
static int draw_native(ModelInstance *model, PuppyTable *table, const float centre[3], float half_width,
                       float half_height, uint8_t alpha) {
    f32 place[4][4] __attribute__((aligned(16)));
    f32 tint[3];

    if (table->mesh_gen == 0 || table->mesh_half_width != half_width || table->mesh_half_height != half_height ||
        table->mesh_alpha != alpha) {
        const BillboardTexels texels = {(float)puppy_box.x0 / PUPPY_SIDE, (float)puppy_box.y0 / PUPPY_SIDE,
                                        (float)puppy_box.x1 / PUPPY_SIDE, (float)puppy_box.y1 / PUPPY_SIDE};

        billboard_block(table->mesh, half_width, half_height, &texels, picture_tex0(&table->place), alpha);
        table->mesh_gen++;
        table->mesh_half_width = half_width;
        table->mesh_half_height = half_height;
        table->mesh_alpha = alpha;
    }
    billboard_place(world_view_matrix, centre, &place[0][0]);
    tint[0] = model->colour_red;
    tint[1] = model->colour_green;
    tint[2] = model->colour_blue;
    return NativeDraw_Picture(model, RD_KIND_ENTITY_DRAW, model, PICTURE_PART, place, table->mesh,
                              BILLBOARD_BLOCK_QWORDS, MESH_KEY | (u32)(table - tables), table->mesh_gen, tint);
}

/* the picture at the spider: standing on the model's position, HEIGHT_PER_RADIUS times its reach tall and as wide as
   the picture's box makes it */
static void draw_picture(ModelInstance *model, const Spider *spider) {
    PuppyTable *table = &tables[spider - spiders];
    float half_height = model->radius * HEIGHT_PER_RADIUS * 0.5f;
    float half_width = half_height * (float)(puppy_box.x1 - puppy_box.x0) / (float)(puppy_box.y1 - puppy_box.y0);
    uint8_t alpha = (uint8_t)colour_level(model->alpha < 128.0f ? model->alpha : 128.0f);
    float centre[3];
    float fog[4];
    BillboardPoint grid[BILLBOARD_POINTS];

    if (model->fog_block == NULL || packet_quadwords_used + 2 + PICTURE_QUADWORDS + 1 + 64 > packet_buffers_size / 16) {
        return;
    }
    centre[0] = model->position.x;
    centre[1] = model->position.y - half_height;
    centre[2] = model->position.z;
    if (port_native_draw(PORT_ND_SKINNED) && draw_native(model, table, centre, half_width, half_height, alpha)) {
        return;
    }
    memcpy(fog, model->fog_block, sizeof(fog));
    if (billboard_grid(world_screen_matrix, view_screen_matrix, centre, half_width, half_height, fog, grid)) {
        queue_picture(model, &table->place, grid);
    }
}

void Arachnophobia_EndDraw(ModelInstance *model) {
    int i;

    if (drawing.model == NULL || drawing.model != model) {
        return;
    }
    model->texture_data = drawing.texture_data;
    for (i = 0; i < model->part_count && i < MOST_PARTS; i++) {
        if (drawing.hidden & ((uint64_t)1 << i)) {
            MODEL_PART_FLAG_WORD(&model->parts[i]) &= ~MODEL_PART_BIT40;
        }
    }
    if (drawing.picture) {
        draw_picture(model, drawing.spider);
    }
    drawing.model = NULL;
    drawing.spider = NULL;
    drawing.hidden = 0;
    drawing.picture = 0;
}

int Arachnophobia_Replaced(const Entity *entity) {
    return spider_of_entity(entity) != NULL;
}
