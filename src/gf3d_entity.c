#include "simple_logger.h"

#include "gfc_matrix.h"

#include "gf3d_entity.h"

typedef struct
{
    Entity* entityList;
    Uint32 maxEntities;
}EntityManager;

static EntityManager entity_manager = { 0 };

void gf3d_entity_system_close()
{
    int i;
    for (i = 0; i < entity_manager.maxEntities;i++)
    {
        if (entity_manager.entityList[i]._inuse) {
            gf3d_entity_free(&entity_manager.entityList[i]);
        }
    }
    free(entity_manager.entityList);
    memset(&entity_manager, 0, sizeof(EntityManager));
}

void gf3d_entity_system_init(Uint32 maxEntities) {
    if (entity_manager.entityList)
    {
        slog("entity manager already exists");
        return;
    }
    if (!maxEntities)
    {
        slog("cannot allocated 0 entities for the entity manager");
        return;
    }
    entity_manager.entityList = gfc_allocate_array(sizeof(Entity), maxEntities);
    if (!entity_manager.entityList)
    {
        slog("failed to allocate %i entities for the entity manager", maxEntities);
        return;
    }
    entity_manager.maxEntities = maxEntities;
    atexit(gf3d_entity_system_close);
}

void gf3d_entity_draw(Entity* self) {
    GFC_Matrix4 mat;
    if (!self)return;
    gfc_matrix4_from_vectors(mat, self->position, self->rotation, self->scale);
    gf3d_mesh_draw(self->mesh, mat, self->colorMod, self->texture, self->lightPos, self->lightColor);
}

void gf3d_entity_draw_all() {
    int i;
    for (i = 0; i < entity_manager.maxEntities; i++) {
        if (entity_manager.entityList[i]._inuse == true) {
            gf3d_entity_draw(&entity_manager.entityList[i]);
        }
    }
}

void gf3d_entity_think(Entity* self)
{
    if (!self)return;
    if (self->think)self->think(self);
}

void gf3d_entity_think_all() {
    int i;
    for (i = 0; i < entity_manager.maxEntities; i++) {
        if (entity_manager.entityList[i]._inuse == true) {
            gf3d_entity_think(&entity_manager.entityList[i]);
        }
    }
}

void gf3d_entity_update(Entity* self)
{
    if (!self)return;
    if (self->update)self->update(self);
}

void gf3d_entity_update_all() {
    int i;
    for (i = 0; i < entity_manager.maxEntities; i++) {
        if (entity_manager.entityList[i]._inuse == true) {
            gf3d_entity_update(&entity_manager.entityList[i]);
        }
    }
}

Entity* gf3d_entity_new() {
    int i;
    for (i = 0; i < entity_manager.maxEntities; i++) {
        if (entity_manager.entityList[i]._inuse)continue;
        memset(&entity_manager.entityList[i], 0, sizeof(Entity)); //get that garbage outta here
        entity_manager.entityList[i]._inuse = 1;
        entity_manager.entityList[i].scale = gfc_vector3d(1, 1, 1);
        //other default values go here
        return &entity_manager.entityList[i];
    }
    return NULL;
}

void gf3d_entity_free(Entity* self) {
    if (!self)return;
    if (self->free)self->free(self);
    gf3d_mesh_free(&self->mesh);
    memset(self, 0, sizeof(Entity));
}
    
/*eol@eof*/
