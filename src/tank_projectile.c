#include "simple_logger.h"
#include "gf3d_entity.h"
#include "tank_projectile.h"
#include "gf3d_camera.h"

typedef struct {
	float moveSpeed;
	float gravity;
	float gravityVel;
	float damage;
}ProjectileData;

Entity* spawn_projectile(float x, float y, float z, GFC_Vector3D dir, GFC_Vector3D lookdir, int type) {
	Entity* self;
	ProjectileData* data;
	self = gf3d_entity_new();
	if (!self)return;

	data = gfc_allocate_array(sizeof(ProjectileData), 1);

	//0 = cannonball, 1 = AP, 2 = HE, 3 = rocket, 4 = machine gun
    switch (type)
    {
    case 0:
		self->mesh = gf3d_mesh_load_obj("models/projectiles/cannonball.obj");
		self->texture = gf3d_texture_load("images/tonkGrey.png");
		if (data) {
			data->moveSpeed = .5;
			data->gravity = .15;
			data->gravityVel = 0;
			data->damage = 1;
		}
        break;
    case 1:
		self->mesh = gf3d_mesh_load_obj("models/projectiles/armorpiercing.obj");
		self->texture = gf3d_texture_load("images/tonkGrey.png");
		if (data) {
			data->moveSpeed = 1;
			data->gravity = 0;
			data->gravityVel = 0;
			data->damage = 1;
		}
        break;
    case 2:
		self->mesh = gf3d_mesh_load_obj("models/projectiles/highexplosive.obj");
		self->texture = gf3d_texture_load("images/tonkGrey.png");
		if (data) {
			data->moveSpeed = 1;
			data->gravity = 0;
			data->gravityVel = 0;
			data->damage = 1;
		}
        break;
    case 3:
		self->mesh = gf3d_mesh_load_obj("models/projectiles/rocket.obj");
		self->texture = gf3d_texture_load("images/tonkGrey.png");
		if (data) {
			data->moveSpeed = 3;
			data->gravity = 0;
			data->gravityVel = 0;
			data->damage = 1;
		}
        break;
    case 4:
		self->mesh = gf3d_mesh_load_obj("models/projectiles/machinegun.obj");
		self->texture = gf3d_texture_load("images/tonkGrey.png");
		if (data) {
			data->moveSpeed = 2;
			data->gravity = 0;
			data->gravityVel = 0;
			data->damage = 1;
		}
        break;
    default:
		self->mesh = gf3d_mesh_load_obj("models/primitives/sphere.obj");
		self->texture = gf3d_texture_load("images/default.png");
		if (data) {
			data->moveSpeed = 1;
			data->gravity = 0;
			data->gravityVel = 0;
			data->damage = 1;
		}
        break;
    }

	if (data) {
		self->data = data;
	}

	self->position = gfc_vector3d(x, y, z);
	self->rotation = gfc_vector3d(dir.x, dir.y, dir.z);
	self->scale = gfc_vector3d(1.5, 1.5, 1.5);
	self->colorMod = GFC_COLOR_WHITE;
	self->lightColor = GFC_COLOR_WHITE;
	self->lightPos = lookdir; //LIGHTPOS IS BEING USED FOR VELOCITY HERE
	self->update = projectile_update;

	return self;
}

void projectile_update(Entity* self) {
	ProjectileData* data;
	data = self->data;
	if (self->data) {
		if (data->gravity != 0) {
			data->gravityVel += data->gravity * 0.01;
			self->position.z -= data->gravityVel;
		}
		self->position.x += self->lightPos.x * data->moveSpeed;
		self->position.y += self->lightPos.y * data->moveSpeed;
	}
}

/*eol@eof*/
