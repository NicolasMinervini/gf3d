#include "simple_logger.h"

#include "gfc_input.h"
#include "gf3d_camera.h"
#include "tank_projectile.h"
#include "player_tank.h"
#include "gf2d_sprite.h"
#include "gf2d_mouse.h"


typedef struct {
	float moveSpeed;
	float turnSpeed;
    float minDistanceLimit;
    float maxDistanceLimit;
    float barrelLength;

    //0 = cannonball, 1 = AP, 2 = HE, 3 = rocket, 4 = machine gun
    int weaponNum;
    Sprite* weaponTypeDisplay;
    GFC_Vector2D weaponTypeDisplayPosition;

    int bodyType;
    int treadType;
    int barrelType;
    int turretType;
    int engineType;
    int health;
    int currentHealth;

    int framesUntilNextShot;
    int framesBetweenShots;

    //body mesh is the base entity mesh
    Mesh* treadMesh;
    Mesh* turretMesh;
    Mesh* barrelMesh;
}PlayerData;

void player_think(Entity* self);
void player_update(Entity* self);
void player_free(Entity* self);

//add modifiers to player stats based on chosen parts
void setPlayerStats(Entity* self, PlayerData* data) {

    data->moveSpeed = 0.2;
    data->turnSpeed = 0.025;
    data->barrelLength = 2;
    data->health = 5;

    data->framesBetweenShots = 30;
    data->framesUntilNextShot = -1;

    switch (data->bodyType) {
    case 0:
        //generic body
        self->mesh = gf3d_mesh_load_obj("models/tank/TankBody1.obj");
        break;
    case 1:
        //big body
        self->mesh = gf3d_mesh_load_obj("models/tank/TankBody2.obj");
        data->health += 1;
        break;
    default:
        //small body
        self->mesh = gf3d_mesh_load_obj("models/tank/TankBody3.obj");
        data->health -= 1;
        break;
    }

    switch (data->treadType) {
    case 0:
        //full tread
        data->treadMesh = gf3d_mesh_load_obj("models/tank/TankTread1.obj");
        data->turnSpeed *= 1.5;
        data->moveSpeed *= 0.75;
        break;
    case 1:
        //halftrack
        data->treadMesh = gf3d_mesh_load_obj("models/tank/TankTread2.obj");
        break;
    default:
        //wheels
        data->treadMesh = gf3d_mesh_load_obj("models/tank/TankTread3.obj");
        data->turnSpeed *= 0.5;
        data->moveSpeed *= 1.25;
        break;
    }

    switch (data->barrelType) {
    case 0:
        //default barrel
        data->barrelMesh = gf3d_mesh_load_obj("models/tank/TankBarrel1.obj");
        break;
    case 1:
        //silencer
        data->barrelMesh = gf3d_mesh_load_obj("models/tank/TankBarrel2.obj");
        data->framesBetweenShots -= 20;
        data->barrelLength *= 1.5;
        break;
    default:
        //fat barrel
        data->barrelMesh = gf3d_mesh_load_obj("models/tank/TankBarrel3.obj");
        data->framesBetweenShots += 20;
        data->barrelLength *= 0.5;
        break;
    }

    switch (data->turretType) {
    case 0:
        //default turret
        data->turretMesh = gf3d_mesh_load_obj("models/tank/TankTurret1.obj");
        break;
    case 1:
        //small turret
        data->turretMesh = gf3d_mesh_load_obj("models/tank/TankTurret2.obj");
        data->health -= 1;
        data->turnSpeed *= 1.25;
        break;
    default:
        //ball turret
        data->turretMesh = gf3d_mesh_load_obj("models/tank/TankTurret3.obj");
        data->health += 1;
        data->turnSpeed *= 0.75;
        break;
    }

    switch (data->engineType) {
    case 0:
        //engine 1
        data->moveSpeed *= 0.5;
        break;
    case 1:
        //engine 2
        data->moveSpeed *= 1;
        break;
    default:
        //engine 3
        data->moveSpeed *= 1.5;
        break;
    }
}

void ChangeBody(Entity* self, PlayerData* data) {
    data->bodyType += 1;
    if (data->bodyType > 2) {
        data->bodyType = 0;
    }
    slog("Changed body to type %i", data->bodyType);
    setPlayerStats(self, data);
}
void ChangeTread(Entity* self, PlayerData* data) {
    data->treadType += 1;
    if (data->treadType > 2) {
        data->treadType = 0;
    }
    slog("Changed tread to type %i", data->treadType);
    setPlayerStats(self, data);
}
void ChangeTurret(Entity* self, PlayerData* data) {
    data->turretType += 1;
    if (data->turretType > 2) {
        data->turretType = 0;
    }
    slog("Changed turret to type %i", data->turretType);
    setPlayerStats(self, data);
}
void ChangeBarrel(Entity* self, PlayerData* data) {
    data->barrelType += 1;
    if (data->barrelType > 2) {
        data->barrelType = 0;
    }
    slog("Changed barrel to type %i", data->barrelType);
    setPlayerStats(self, data);
}
void ChangeEngine(Entity* self, PlayerData* data) {
    data->engineType += 1;
    if (data->engineType > 2) {
        data->engineType = 0;
    }
    slog("Changed engine to type %i", data->engineType);
    setPlayerStats(self, data);
}

Entity* player_spawn()
{
	Entity* self;
	PlayerData* data;
	self = gf3d_entity_new();
	if (!self)return;

	//self->mesh = gf3d_mesh_load_obj("models/Tonk.obj");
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
        data->minDistanceLimit = -47;
        data->maxDistanceLimit = 47;
        
        data->bodyType = 0;
        data->turretType = 0;
        data->barrelType = 0;
        data->treadType = 0;
        data->engineType = 0;

        data->weaponNum = 1;
        data->weaponTypeDisplay = gf2d_sprite_load_image("images/ammunition/armorpiercing.png");
        data->weaponTypeDisplayPosition = gfc_vector2d(1130, 580);

		self->data = data;

        setPlayerStats(self, data);

        data->currentHealth = data->health;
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

//temporary level border. Clamps player into square area
float positionClamp(float in, float minlim, float maxlim) {
    if (in > maxlim) { in = maxlim; }
    else if (in < minlim) { in = minlim; }
    return in;
}

void switchWeapons(Entity* self) {
    PlayerData* data;
    data = self->data;

    gf2d_sprite_free(data->weaponTypeDisplay);

    switch (data->weaponNum)
    {
    case 0:
        data->weaponTypeDisplay = gf2d_sprite_load_image("images/ammunition/armorpiercing.png");
        data->weaponNum = 1;
        break;
    case 1:
        data->weaponTypeDisplay = gf2d_sprite_load_image("images/ammunition/highexplosive.png");
        data->weaponNum = 2;
        break;
    case 2:
        data->weaponTypeDisplay = gf2d_sprite_load_image("images/ammunition/rocket.png");
        data->weaponNum = 3;
        break;
    case 3:
        data->weaponTypeDisplay = gf2d_sprite_load_image("images/ammunition/machinegun.png");
        data->weaponNum = 4;
        break;
    case 4:
        data->weaponTypeDisplay = gf2d_sprite_load_image("images/ammunition/cannonball.png");
        data->weaponNum = 0;
        break;
    default:
        data->weaponTypeDisplay = gf2d_sprite_load_image("images/ammunition/armorpiercing.png");
        data->weaponNum = 1;
        break;
    }
}

void player_think(Entity* self) {
    GFC_Vector3D lookDir;
    GFC_Vector3D camPos;
    PlayerData* data;
    data = self->data;

    lookDir = gf3d_camera_get_direction();

    //---- movement ----

    if (gfc_input_command_held("walkforward")) {
        self->position.x += data->moveSpeed * lookDir.x;
        self->position.y += data->moveSpeed * lookDir.y;
    }
    if (gfc_input_command_held("walkback")) {
        self->position.x -= data->moveSpeed * lookDir.x;
        self->position.y -= data->moveSpeed * lookDir.y;
    }

    //---- temporary map boundaries ----

    self->position.x = positionClamp(self->position.x, data->minDistanceLimit, data->maxDistanceLimit);
    self->position.y = positionClamp(self->position.y, data->minDistanceLimit, data->maxDistanceLimit);

    //---- turning ----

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

    //---- shooting ----

    if (data->framesUntilNextShot > 0) {
        data->framesUntilNextShot -= 1;
    }

    if (data->framesUntilNextShot <= 0 && gfc_input_command_held("jump")) {
        Entity proj;
        proj = *spawn_projectile(
            self->position.x + (lookDir.x * data->barrelLength),
            self->position.y + (lookDir.y * data->barrelLength),
            self->position.z + 1.5,
            self->rotation,
            lookDir,
            data->weaponNum);
        data->framesUntilNextShot = data->framesBetweenShots;
    }

    //---- changing ammunition type ----

    if (gf2d_mouse_button_pressed(0) == 1) {
        GFC_Vector2D mousepos = gf2d_mouse_get_position();
        if (mousepos.x >= data->weaponTypeDisplayPosition.x && mousepos.y >= data->weaponTypeDisplayPosition.y) {
            switchWeapons(self);
        }
    }

    //---- camera position ----
    
    camPos = self->position;
    camPos.z = self->position.z + 2.25;
    gf3d_camera_set_position(camPos);
    //gf3d_camera_look_at(self->position, &camPos);

    //---- debug change parts ----

    if (gfc_input_command_pressed("panup")) {
        ChangeBody(self, data);
    }
    if (gfc_input_command_pressed("pandown")) {
        ChangeTread(self, data);
    }
    if (gfc_input_command_pressed("panleft")) {
        ChangeBarrel(self, data);
    }
    if (gfc_input_command_pressed("panright")) {
        ChangeTurret(self, data);
    }
    if (gfc_input_command_pressed("crouch")) {
        ChangeEngine(self, data);
    }
}

void player_update(Entity* self) {
    PlayerData* data;
    GFC_Matrix4 mat;
    
    data = self->data;
    gf2d_sprite_draw_image(data->weaponTypeDisplay, data->weaponTypeDisplayPosition);

    gfc_matrix4_from_vectors(mat, self->position, self->rotation, self->scale);
    gf3d_mesh_draw(data->barrelMesh, mat, self->colorMod, self->texture, self->lightPos, self->lightColor);
    gf3d_mesh_draw(data->turretMesh, mat, self->colorMod, self->texture, self->lightPos, self->lightColor);
    gf3d_mesh_draw(data->treadMesh, mat, self->colorMod, self->texture, self->lightPos, self->lightColor);
}


/*eol@eof*/
