#include "simple_logger.h"
#include "gf3d_entity.h"
#include "tank_dummy.h"
#include "gf3d_camera.h"

Entity* spawn_dummy(float x, float y, float z, GFC_Vector3D dir, GFC_Vector3D lookdir) {
	Entity* self;
	self = gf3d_entity_new();
	if (!self)return;

	self->mesh = gf3d_mesh_load_obj("models/primitives/sphere.obj");
	self->texture = gf3d_texture_load("images/default.png");
	self->position = gfc_vector3d(x, y, z);
	self->rotation = gfc_vector3d(dir.x, dir.y, dir.z);
	self->scale = gfc_vector3d(.2, .2, .2);
	self->colorMod = GFC_COLOR_WHITE;
	self->lightColor = GFC_COLOR_WHITE;
	self->lightPos = lookdir; //LIGHTPOS IS BEING USED FOR VELOCITY HERE
	self->update = dummy_update;

	return self;
}

void dummy_update(Entity* self) {
	self->position.x += self->lightPos.x;
	self->position.y += self->lightPos.y;
}

/*eol@eof*/
