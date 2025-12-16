#ifndef __GF3D_SHADERS_H__
#define __GF3D_SHADERS_H__


#include "gf3d_entity.h"

Entity* spawn_projectile(float x, float y, float z, GFC_Vector3D dir, GFC_Vector3D lookdir, int type);
void projectile_update(Entity* self);

#endif