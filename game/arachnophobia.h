/* arachnophobia.h: PC-only. Arachnophobia mode (port_arachnophobia(), port/host.h: the player menu's Graphics tab,
   settings.json display.arachnophobia, --arachnophobia; off by default): each spider is drawn as a picture of a
   puppy, standing where it is and always facing the camera, and its sounds and the effects its moves start are left
   out. Only what is seen and heard changes: it moves, attacks, is hit and dies as before; its shots, webs and the
   game's other effects are left as they are. The picture takes the spider's tint (red when hit, an ailment's colour)
   and its fade.

   The spiders are three chr.prm records (EntitySpawnInfo.type_id): 6 the Spider, 151 the Blue Spider, 7 the Giant
   Spider.

   - The spider: while its model is drawn every part is hidden (MODEL_PART_BIT40), which Model_DrawSkinned and its
     native draw leave out; then put back as they were. The same for its shadow (Model_DrawPosed, NativeDraw_Shadow).
   - The picture: while the model's textures are sent its texture_data is a copy of its table with the picture in
     its first picture's place (game/arachnophobia_picture.h; the picture is game/arachnophobia_puppy.inc, made by
     tools/arachnophobia_puppy.py), built once a run for each spider. So the game sends it where the spider's own
     textures go, as it sends theirs (ModelTexture_SendForModel sends the real table again for the next model that
     uses it: another address). After the model, the picture on a rectangle standing at the spider and turned to
     the camera (game/arachnophobia_billboard.h): a part of the spider's model to the native draw
     (NativeDraw_Picture), so that the pictures between game frames move it with the spider and the camera; GIF
     triangles without it (--renderer gs). In the GS state the game set for the model (its Z test and write, its
     alpha test), lit and fogged as the model, blended only while it fades.
   - The sounds and effects: the entity's cues and its moves' effects (entity/entity_events.c) are not started.

   With the mode off nothing here changes anything. Everything runs on the game's thread; nothing is kept in a save
   state (each change lasts one draw). */
#ifndef GAME_ARACHNOPHOBIA_H
#define GAME_ARACHNOPHOBIA_H

#include "entity/entity.h"
#include "model/model.h"

/* (Entity_DrawAll before an opaque entity's textures are sent; Entity_PrepareModelDraw, the draw list's) a spider's
   model, while the mode is on, gets the picture's table and loses its parts until Arachnophobia_EndDraw */
void Arachnophobia_BeginDraw(ModelInstance *model);
/* (Entity_DrawPoolModels, before an entity's shadow is drawn) the shadow of a spider, while the mode is on, loses its
   parts until Arachnophobia_EndDraw: the shadow is its pool block's model in the entity's pose, drawn flat */
void Arachnophobia_BeginShadow(ModelInstance *shadow, const Entity *entity);
/* (after the model's parts are drawn: Entity_DrawAll, Entity_DrawSkinnedParts, Entity_DrawPoolModels) the model as it
   was, and after a spider's model the picture; nothing for a model left alone */
void Arachnophobia_EndDraw(ModelInstance *model);

/* (EntityEvent_StartFrameCues, EntityEvent_StartCue, EntityEvent_StartCueAlways, EntityEvent_StartFrameEffects,
   EntityEvent_Respawn) 1 if the entity's sound or effect is not started: a spider while the mode is on */
int Arachnophobia_Replaced(const Entity *entity);

#endif
