#include "simple_logger.h"

#include "gfc_input.h"
#include "gf3d_camera.h"
#include "tank_dummy.h"
#include "player_tank.h"


typedef struct {
	float moveSpeed;
	float turnSpeed;
    float minDistanceLimit;
    float maxDistanceLimit;
    float barrelLength;
}PlayerData;

void player_think(Entity* self);
void player_update(Entity* self);
void player_free(Entity* self);

Entity* player_spawn()
{
	Entity* self;
	PlayerData* data;
	self = gf3d_entity_new();
	if (!self)return;

	self->mesh = gf3d_mesh_load_obj("models/Tonk.obj");
    self->texture = gf3d_texture_load("images/tonkGrey.png");
	self->free = player_free;
	self->think = player_think;
	self->update = player_update;
	self->position = gfc_vector3d(0, 0, 0.1);
    self->rotation = gfc_vector3d(0, 0, 0);
    self->scale = gfc_vector3d(1, 1, 1);
    self->colorMod = GFC_COLOR_WHITE;
    self->lightColor = GFC_COLOR_WHITE;
    self->lightPos = gfc_vector3d(0, 1, 0);

	data = gfc_allocate_array(sizeof(PlayerData), 1);
	if (data) {
		data->moveSpeed = 0.2;
		data->turnSpeed = 0.025;
        data->minDistanceLimit = -47;
        data->maxDistanceLimit = 47;
        data->barrelLength = 2;
		self->data = data;
	}

    gf3d_camera_set_position(self->position);
    gf3d_camera_look_at(gfc_vector3d(0, 1, 0), &self->position);
}

void player_free(Entity *self) {
    PlayerData* data;
    if (!self)return;
    if (!self->data)return;
    data = (PlayerData*)self->data;
    free(data);
    self->data = NULL;
}

float positionClamp(float in, float minlim, float maxlim) {
    if (in > maxlim) { in = maxlim; }
    else if (in < minlim) { in = minlim; }
    return in;
}

void player_think(Entity* self) {
    GFC_Vector3D lookDir;
    GFC_Vector3D camPos;
    PlayerData* data;
    data = self->data;

    lookDir = gf3d_camera_get_direction();

    if (gfc_input_command_held("walkforward")) {
        self->position.x += data->moveSpeed * lookDir.x;
        self->position.y += data->moveSpeed * lookDir.y;
    }
    if (gfc_input_command_held("walkback")) {
        self->position.x -= data->moveSpeed * lookDir.x;
        self->position.y -= data->moveSpeed * lookDir.y;
    }
    self->position.x = positionClamp(self->position.x, data->minDistanceLimit, data->maxDistanceLimit);
    self->position.y = positionClamp(self->position.y, data->minDistanceLimit, data->maxDistanceLimit);

    if (gfc_input_command_held("walkleft")) {
        //movePos.x += moveSpeed;
        self->rotation.z += data->turnSpeed;
        gf3d_camera_yaw(data->turnSpeed);
    }
    if (gfc_input_command_held("walkright")) {
        //movePos.x -= moveSpeed;
        self->rotation.z -= data->turnSpeed;
        gf3d_camera_yaw(-data->turnSpeed);
    }

    if (gfc_input_command_pressed("jump")) {
        Entity dummy;
        slog("bup");
        dummy = *spawn_dummy(
            self->position.x + (lookDir.x * data->barrelLength),
            self->position.y + (lookDir.y * data->barrelLength),
            self->position.z + 1.5,
            self->rotation,
            lookDir);
        
    }
    
    camPos = self->position;
    camPos.z = self->position.z + 2.25;
    gf3d_camera_set_position(camPos);
    //gf3d_camera_look_at(self->position, &camPos);
}

void player_update(Entity* self) {
    
}


/*eol@eof*/
