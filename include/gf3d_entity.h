#ifndef __ENTITY_H__
#define __ENTITY_H__

#include "gfc_types.h"
#include "gfc_text.h"
#include "gfc_vector.h"
#include "gfc_matrix.h"
#include "gf3d_mesh.h"

typedef struct Entity_S{
	Uint8 _inuse;				//dumb boring memory usage thing
	GFC_TextLine name;

	GFC_Vector3D position;
	GFC_Vector3D rotation;
	GFC_Vector3D scale;

	Texture* texture;
	GFC_Color colorMod;
	GFC_Vector3D lightPos;
	GFC_Color lightColor;
	Mesh* mesh;

	void (*think)(struct Entity_S *self);		//the entity decides what to do
	void (*update)(struct Entity_S* self);		//the entity does what it decided
	void (*free)(struct Entity_S* self);		//custom free stuff for more complex entities
	void* data;									//stuff or something idk
}Entity;

void gf3d_entity_system_init(Uint32 maxEntities);

void gf3d_entity_draw_all();

void gf3d_entity_think_all();

void gf3d_entity_update_all();

Entity* gf3d_entity_new();

void gf3d_entity_draw(Entity* self);

void gf3d_entity_free(Entity* self);

#endif
