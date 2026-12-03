/* arachnophobia.h: PC-only. Arachnophobia mode (port_arachnophobia(), port/host.h: the player menu's Graphics tab,
   settings.json display.arachnophobia, --arachnophobia; off by default): the spiders are drawn without their legs, in a
   plain white skin with a smiling face where their eyes were, and make no sound of their own. Only what is seen and
   heard changes: they move, attack, are hit and die as before, and their webs and other effects are left as they are.

   The spiders are three chr.prm records (EntitySpawnInfo.type_id): 6 the Spider, 151 the Blue Spider, 7 the Giant
   Spider; each has its legs (eight chains of four parts) and the place of its face on its pictures in a table.

   - The legs: while the model is drawn they are hidden parts (MODEL_PART_BIT40), which Model_DrawSkinned and its
     native draw leave out; then put back as they were. The same for its shadow (Model_DrawPosed, NativeDraw_Shadow).
   - The skin: while the model's textures are sent its texture_data is a white copy of its table
     (game/arachnophobia_skin.h), built once a run for each spider, with the face of game/arachnophobia_faces.inc
     (tools/arachnophobia_faces.py); then put back. The copy is at another address, so ModelTexture_SendForModel
     sends it, and the real one again once the mode is off. The parts' second pass, the shine, is blended to nothing
     while the model is drawn (ALPHA_2), so the white is the skin times the light: lit as the model was, not greyed
     and mottled, and never brighter.
   - The sounds: the entity's cues (entity/entity_events.c) are not played.

   With the mode off nothing here changes anything. Everything runs on the game's thread; nothing is kept in a save
   state (each change lasts one draw). */
#ifndef GAME_ARACHNOPHOBIA_H
#define GAME_ARACHNOPHOBIA_H

#include "entity/entity.h"
#include "model/model.h"

/* (Entity_DrawAll before an opaque entity's textures are sent; Entity_PrepareModelDraw, the draw list's) a spider's
   model, while the mode is on, gets its white skin and loses its legs until Arachnophobia_EndDraw */
void Arachnophobia_BeginDraw(ModelInstance *model);
/* (Entity_DrawPoolModels, before an entity's shadow is drawn) the shadow of a spider, while the mode is on, loses its
   legs until Arachnophobia_EndDraw: the shadow is its pool block's model in the entity's pose, drawn flat */
void Arachnophobia_BeginShadow(ModelInstance *shadow, const Entity *entity);
/* (after the model's parts are drawn: Entity_DrawAll, Entity_DrawSkinnedParts, Entity_DrawPoolModels) the model as it
   was; nothing for a model left alone */
void Arachnophobia_EndDraw(ModelInstance *model);

/* (EntityEvent_StartFrameCues, EntityEvent_StartCue, EntityEvent_StartCueAlways) 1 if the entity's sound is not
   played: a spider while the mode is on */
int Arachnophobia_Silenced(const Entity *entity);

#endif
