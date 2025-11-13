#include "gf3d_mesh.h"

#include "gfc_primitives.h"
#include "gf3d_buffers.h"
#include "gf3d_swapchain.h"
#include "gf3d_vgraphics.h"
#include "gf3d_pipeline.h"
#include "gf3d_commands.h"
#include "gf3d_obj_load.h"
#include "gf3d_camera.h"
#include "simple_logger.h"

#define MESH_ATTRIBUTE_COUNT 3

extern int __DEBUG;

typedef struct
{
    Mesh* mesh_list;      /**<pre-allocated space for sprites*/
    Uint32          max_meshes;      /**<maximum concurrent sprites supported*/
    Uint32          mesh_count;
    Uint32          chain_length;     /**<length of swap chain*/
    VkDevice        device;           /**<logical vulkan device*/
    Pipeline*       pipe;             /**<the pipeline associated with sprite rendering*/
    VkBuffer        faceBuffer;       /**<memory handle for the face buffer (always two faces)*/
    VkDeviceMemory  faceBufferMemory; /**<memory habdle for tge face memory*/
    VkVertexInputAttributeDescription   attributeDescriptions[MESH_ATTRIBUTE_COUNT];
    VkVertexInputBindingDescription     bindingDescription;
    float           drawOrder;
    Texture         defaultTexture;
}MeshManager;


MeshUBO gf2d_sprite_get_uniform_buffer(
    Mesh* sprite,
    GFC_Vector3D position,
    GFC_Vector3D scale,
    GFC_Vector4D rotation,
    GFC_Color color,
    GFC_Vector4D clip,
    GFC_Vector3D flip,
    Uint32 frame);

void gf3d_mesh_create_vertex_buffer(Mesh* mesh);
void gf3d_mesh_delete(Mesh* mesh);
VkVertexInputBindingDescription* gf3d_mesh_manager_get_bind_description();
void gf3d_mesh_setup_face_buffers(MeshPrimitive* prim);

static MeshManager mesh_manager = { 0 };

void gf3d_mesh_manager_close()
{
    int i;
    for (i = 0; i < mesh_manager.max_meshes;i++)
    {
        gf3d_mesh_delete(&mesh_manager.mesh_list[i]);
    }
    if (mesh_manager.mesh_list)
    {
        free(mesh_manager.mesh_list);
    }
    if (mesh_manager.faceBuffer != VK_NULL_HANDLE)
    {
        vkDestroyBuffer(mesh_manager.device, mesh_manager.faceBuffer, NULL);
    }
    if (mesh_manager.faceBufferMemory != VK_NULL_HANDLE)
    {
        vkFreeMemory(mesh_manager.device, mesh_manager.faceBufferMemory, NULL);
    }
    gf3d_pipeline_free(mesh_manager.pipe);
    gf3d_texture_free(&mesh_manager.defaultTexture);

    memset(&mesh_manager, 0, sizeof(MeshManager));
    if (__DEBUG)slog("mesh manager closed");
}

void gf3d_mesh_init(Uint32 mesh_max)
{
    Uint32 count = 0;
    if (mesh_max == 0)
    {
        slog("cannot intilizat mesh manager for 0 sprites");
        return;
    }
    mesh_manager.chain_length = gf3d_swapchain_get_chain_length();
    mesh_manager.mesh_list = (Mesh*)gfc_allocate_array(sizeof(Mesh), mesh_max);
    mesh_manager.mesh_count = mesh_max;
    mesh_manager.max_meshes = mesh_max;
    mesh_manager.device = gf3d_vgraphics_get_default_logical_device();

    gf3d_mesh_get_attribute_descriptions(&count);
    mesh_manager.pipe = gf3d_pipeline_create_from_config(
        gf3d_vgraphics_get_default_logical_device(),
        "config/model_pipeline.cfg",
        gf3d_vgraphics_get_view_extent(),
        mesh_max,
        gf3d_mesh_manager_get_bind_description(),
        gf3d_mesh_get_attribute_descriptions(NULL),
        count,
        sizeof(MeshUBO),
        VK_INDEX_TYPE_UINT16
    );
    mesh_manager.defaultTexture = *gf3d_texture_load("images/default.png");
    if (__DEBUG)slog("mesh manager initiliazed");
    atexit(gf3d_mesh_manager_close);
}

Mesh* gf3d_mesh_new()
{
    int i;
    for (i = 0; i < mesh_manager.max_meshes; i++)
    {
        if (mesh_manager.mesh_list[i]._inuse == false) {
            mesh_manager.mesh_list[i]._inuse = 1;
            mesh_manager.mesh_list[i]._refCount = 1;
            mesh_manager.mesh_list[i].primitives = gfc_list_new();
            return &mesh_manager.mesh_list[i];
        }
    }
    for (i = 0; i < mesh_manager.max_meshes; i++)
    {
        if (mesh_manager.mesh_list[i]._refCount == 0) {
            gf3d_mesh_delete(&mesh_manager.mesh_list[i]);
            mesh_manager.mesh_list[i]._inuse = 1;
            mesh_manager.mesh_list[i]._refCount = 1;
            mesh_manager.mesh_list[i].primitives = gfc_list_new();
            return &mesh_manager.mesh_list[i];
        }
    }
    slog("gf3d_mesh_new: no free slots for new meshes");
    return NULL;
}

//####################################################################
void gf3d_mesh_delete(Mesh* mesh)
{
    if (!mesh)
    {
        return;
    }
    else if(mesh->_inuse) {
        return;
    }

    MeshPrimitive* primitive;
    int primitiveCount = gfc_list_get_count(mesh->primitives);
    for (int i = 0;i < primitiveCount;i++) {
        primitive = gfc_list_get_nth(mesh->primitives, i);
        if (primitive == NULL) { continue; }
        free(primitive);
    }
    
    memset(mesh, 0, sizeof(mesh));
}

VkVertexInputBindingDescription* gf3d_mesh_get_bind_description() {
    return &mesh_manager.bindingDescription;
}

void gf3d_mesh_create_vertex_buffer(Mesh* mesh) {
    int i, c;
    MeshPrimitive* prim;
    if (!mesh)return;
    c = gfc_list_count(mesh->primitives);
    for (i = 0;i < c; i++)
    {
        prim = gfc_list_nth(mesh->primitives, i);
        if (!prim)continue;
        gf3d_mesh_create_vertex_buffer_from_vertices(prim);
    }
}

MeshPrimitive* gf3d_mesh_primitive_new()
{
    return gfc_allocate_array(sizeof(MeshPrimitive), 1);;
}

void gf3d_mesh_free(Mesh* mesh)
{
    if (!mesh)return;
    mesh->_inuse--;
    if (mesh->_inuse <= 0)gf3d_mesh_delete(mesh);
}

void gf3d_mesh_reset_pipes()
{
    Uint32 bufferFrame = gf3d_vgraphics_get_current_buffer_frame();

    gf3d_pipeline_reset_frame(mesh_manager.pipe, bufferFrame);
    mesh_manager.drawOrder = 0;
}

void gf3d_mesh_submit_pipe_commands()
{
    gf3d_pipeline_submit_commands(mesh_manager.pipe);
}

VkCommandBuffer gf3d_mesh_get_model_command_buffer()
{
    if (!mesh_manager.pipe)
    {
        return VK_NULL_HANDLE;
    }
    return mesh_manager.pipe->commandBuffer;
}

void gf3d_mesh_primitive_queue_render(MeshPrimitive* prim, Pipeline* pipe, void* uboData, Texture* texture)
{
    if ((!prim) || (!pipe) || (!uboData))return;
    if (!texture)texture = &mesh_manager.defaultTexture;
    gf3d_pipeline_queue_render(
        pipe,
        prim->vertexBuffer,
        prim->vertexCount,
        prim->faceBuffer,
        uboData,
        texture);
}

void gf3d_mesh_queue_render(Mesh* mesh, Pipeline* pipe, void* uboData, Texture* texture)
{
    int i, c;
    MeshPrimitive* prim;
    if ((!mesh) || (!pipe) || (!uboData))return;
    c = gfc_list_count(mesh->primitives);
    for (i = 0;i < c; i++)
    {
        prim = gfc_list_nth(mesh->primitives, i);
        if (!prim)continue;
        gf3d_mesh_primitive_queue_render(prim, pipe, uboData, texture);
    }
}

//####################################################################

Pipeline* gf3d_mesh_get_pipeline() {
    return mesh_manager.pipe;
}

void gf3d_mesh_render_generic(Mesh* mesh, Pipeline* pipe, VkDescriptorSet* descriptorSet)
{
    if (!mesh)
    {
        slog("cannot render a NULL mesh");
        return;
    }
    MeshPrimitive* primitive;
    int primitiveCount = gfc_list_get_count(mesh->primitives);
    for (int i = 0;i < primitiveCount;i++) {
        primitive = gfc_list_get_nth(mesh->primitives, i);
        if (primitive == NULL) { continue; }
        gf3d_pipeline_call_render(pipe, descriptorSet, primitive->vertexBuffer, primitive->vertexCount, primitive->faceBuffer);
    }
}

MeshUBO gf3d_mesh_get_ubo(GFC_Matrix4 modelMat, GFC_Color colorMod) {
    /*
    ModelViewProjection viewProjection = gf3d_vgraphics_get_mvp();
    MeshUBO ubo = { 0 };
    
    gfc_matrix4_copy(ubo.model, modelMat);
    gfc_matrix4_copy(ubo.view, viewProjection.view);
    gfc_matrix4_copy(ubo.proj, viewProjection.proj);
    gfc_vector4d_copy(ubo.color, gfc_color_to_vector4(colorMod));
    ubo.camera = gfc_vector3dw(gf3d_camera_get_position(), 1.0);

    return ubo;
    */
    MeshUBO ubo = { 0 };
    gfc_matrix4_copy(ubo.model, modelMat);
    gf3d_vgraphics_get_view(&ubo.view);
    gf3d_vgraphics_get_projection_matrix(&ubo.proj);
    ubo.color = gfc_color_to_vector4(colorMod);
    ubo.camera = gfc_vector3dw(gf3d_camera_get_position(), 1);
    return ubo;
}

void gf3d_mesh_render(Mesh* mesh, VkCommandBuffer commandBuffer, VkDescriptorSet* descriptorSet)
{
    if (!mesh)
    {
        slog("cannot render a NULL mesh");
        return;
    }
    MeshPrimitive* primitive;
    int primitiveCount = gfc_list_get_count(mesh->primitives);
    for (int i = 0;i < primitiveCount;i++) {
        primitive = gfc_list_get_nth(mesh->primitives, i);
        if (primitive == NULL) { continue; }
        gf3d_pipeline_queue_render(mesh_manager.pipe, primitive->vertexBuffer, primitive->vertexCount, primitive->faceBuffer, gf3d_mesh_get_ubo, &mesh_manager.defaultTexture);
    }
}

void gf3d_mesh_create_vertex_buffer_from_vertices(MeshPrimitive* primitive) {
    void* data = NULL;
    VkDevice device = gf3d_vgraphics_get_default_logical_device();
    Vertex* vertices;
    Uint32 vcount;
    size_t bufferSize;
    VkBuffer stagingBuffer;
    VkDeviceMemory stagingBufferMemory;

    if (!primitive)
    {
        slog("no mesh primitive provided");
        return;
    }

    vertices = primitive->objData->faceVertices;
    vcount = primitive->objData->face_vert_count;
    bufferSize = sizeof(Vertex) * vcount;

    gf3d_buffer_create(bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &stagingBuffer, &stagingBufferMemory);

    vkMapMemory(device, stagingBufferMemory, 0, bufferSize, 0, &data);
    memcpy(data, vertices, (size_t)bufferSize);
    vkUnmapMemory(device, stagingBufferMemory);

    gf3d_buffer_create(bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &primitive->vertexBuffer, &primitive->vertexBufferMemory);

    gf3d_buffer_copy(stagingBuffer, primitive->vertexBuffer, bufferSize);

    vkDestroyBuffer(device, stagingBuffer, NULL);
    vkFreeMemory(device, stagingBufferMemory, NULL);

    primitive->vertexCount = vcount;

    gf3d_mesh_setup_face_buffers(primitive);
}

void gf3d_mesh_setup_face_buffers(MeshPrimitive* prim)
{
    /*void* data = NULL;
    Face* faces = NULL;
    Uint32 fcount;

    VkDevice device = gf3d_vgraphics_get_default_logical_device();
    VkDeviceSize bufferSize;

    VkBuffer stagingBuffer;
    VkDeviceMemory stagingBufferMemory;

    if ((!prim) || (!prim->objData))return;
    faces = prim->objData->outFace;
    fcount = prim->objData->face_count;
    if ((!faces) || (!fcount))return;
    bufferSize = sizeof(Face) * fcount;

    gf3d_buffer_create(bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &stagingBuffer, &stagingBufferMemory);

    vkMapMemory(device, stagingBufferMemory, 0, bufferSize, 0, &data);
    memcpy(data, faces, (size_t)bufferSize);
    vkUnmapMemory(device, stagingBufferMemory);

    gf3d_buffer_create(bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &prim->faceBuffer, &prim->faceBufferMemory);

    gf3d_buffer_copy(stagingBuffer, prim->faceBuffer, bufferSize);

    prim->faceCount = fcount;
    vkDestroyBuffer(device, stagingBuffer, NULL);
    vkFreeMemory(device, stagingBufferMemory, NULL);*/
    
    VkDevice device;
    VkDeviceSize bufferSize;
    VkBuffer stagingBuffer;
    VkDeviceMemory stagingBufferMemory;
    ObjData* objData;
    void* data;
    if (!prim || !prim->objData) {
        slog("Cannot make vertex buffer from NULL primitive or NULL obj data");
        return;
    }

    device = mesh_manager.device;
    objData = prim->objData;
    bufferSize = objData->face_count * sizeof(Face);

    gf3d_buffer_create(bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &stagingBuffer, &stagingBufferMemory);

    vkMapMemory(device, stagingBufferMemory, 0, bufferSize, 0, &data);
    memcpy(data, objData->outFace, (size_t)bufferSize);
    vkUnmapMemory(device, stagingBufferMemory);

    gf3d_buffer_create(bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &prim->faceBuffer, &prim->faceBufferMemory);

    gf3d_buffer_copy(stagingBuffer, prim->faceBuffer, bufferSize);

    vkDestroyBuffer(device, stagingBuffer, NULL);
    vkFreeMemory(device, stagingBufferMemory, NULL);
}

void gf3d_mesh_draw(Mesh* mesh, GFC_Matrix4 modelMat, GFC_Color mod, Texture* texture, GFC_Vector3D lightPos, GFC_Color lightColor)
{
    MeshUBO ubo = { 0 };

    if (!mesh)return;
    if (!texture) { texture = &mesh_manager.defaultTexture; }

    gfc_matrix4_copy(ubo.model, modelMat);
    gf3d_vgraphics_get_view(&ubo.view);
    gf3d_vgraphics_get_projection_matrix(&ubo.proj);

    ubo.color = gfc_color_to_vector4f(mod);
    ubo.lightColor = gfc_color_to_vector4f(lightColor);
    ubo.lightPos = gfc_vector3dw(lightPos, 1.0);
    ubo.camera = gfc_vector3dw(gf3d_camera_get_position(), 1.0);
    gf3d_mesh_queue_render(mesh, mesh_manager.pipe, &ubo, texture);
}

void gf3d_mesh_draw_simple(Mesh* m, GFC_Matrix4 mat) {
    gf3d_mesh_draw(m, mat, GFC_COLOR_WHITE, &mesh_manager.defaultTexture, gfc_vector3d(0.0,0.0,0.0), GFC_COLOR_WHITE);
}

void gf3d_mesh_primitive_create_vertex_buffers(MeshPrimitive* prim)
{
    void* data = NULL;
    VkDevice device = gf3d_vgraphics_get_default_logical_device();
    Vertex* vertices;
    Uint32 vcount;
    size_t bufferSize;
    VkBuffer stagingBuffer = VK_NULL_HANDLE;
    VkDeviceMemory stagingBufferMemory = VK_NULL_HANDLE;

    if (!prim)
    {
        slog("no mesh primitive provided");
        return;
    }

    vertices = prim->objData->faceVertices;
    vcount = prim->objData->face_vert_count;
    bufferSize = sizeof(Vertex) * vcount;

    gf3d_buffer_create(bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &stagingBuffer, &stagingBufferMemory);

    vkMapMemory(device, stagingBufferMemory, 0, bufferSize, 0, &data);
    memcpy(data, vertices, (size_t)bufferSize);
    vkUnmapMemory(device, stagingBufferMemory);

    gf3d_buffer_create(bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &prim->vertexBuffer, &prim->vertexBufferMemory);

    gf3d_buffer_copy(stagingBuffer, prim->vertexBuffer, bufferSize);

    vkDestroyBuffer(device, stagingBuffer, NULL);
    vkFreeMemory(device, stagingBufferMemory, NULL);

    prim->vertexCount = vcount;

}

Mesh* gf3d_mesh_get_by_filename(const char* filename)
{
    int i;
    for (i = 0; i < mesh_manager.max_meshes; i++)
    {
        if (!mesh_manager.mesh_list[i]._inuse)continue;
        if (gfc_line_cmp(mesh_manager.mesh_list[i].filename, filename) == 0)
        {
            return &mesh_manager.mesh_list[i];
        }
    }
    return NULL;
}

Mesh* gf3d_mesh_load_obj(const char* filename) {
    Mesh* mesh;
    MeshPrimitive* prim;
    ObjData* obj;

    mesh = gf3d_mesh_get_by_filename(filename);
    if (mesh) {
        return mesh;
    }
    
    mesh = gf3d_mesh_new();
    if (!mesh)
    {
        slog("no mesh");
        return NULL;
    }
    obj = gf3d_obj_load_from_file(filename);
    if (!obj)
    {
        slog("no obj");
        return NULL;
    }
    gfc_line_cpy(mesh->filename, filename);

    prim = gf3d_mesh_primitive_new();
    prim->objData = obj;

    gf3d_mesh_create_vertex_buffer_from_vertices(prim);
    gf3d_mesh_setup_face_buffers(prim);
    gfc_list_append(mesh->primitives, prim);
    memcpy(&mesh->bounds, &obj->bounds, sizeof(GFC_Box));
    return mesh;
}

VkVertexInputBindingDescription* gf3d_mesh_manager_get_bind_description()
{
    mesh_manager.bindingDescription.binding = 0;
    mesh_manager.bindingDescription.stride = sizeof(Vertex);
    mesh_manager.bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

    return &mesh_manager.bindingDescription;
}

VkVertexInputAttributeDescription* gf3d_mesh_get_attribute_descriptions(Uint32* count)
{
    mesh_manager.attributeDescriptions[0].binding = 0;
    mesh_manager.attributeDescriptions[0].location = 0;
    mesh_manager.attributeDescriptions[0].format = VK_FORMAT_R32G32B32_SFLOAT;
    mesh_manager.attributeDescriptions[0].offset = offsetof(Vertex, vertex);

    mesh_manager.attributeDescriptions[1].binding = 0;
    mesh_manager.attributeDescriptions[1].location = 1;
    mesh_manager.attributeDescriptions[1].format = VK_FORMAT_R32G32B32_SFLOAT;
    mesh_manager.attributeDescriptions[1].offset = offsetof(Vertex, normal);

    mesh_manager.attributeDescriptions[2].binding = 0;
    mesh_manager.attributeDescriptions[2].location = 2;
    mesh_manager.attributeDescriptions[2].format = VK_FORMAT_R32G32_SFLOAT;
    mesh_manager.attributeDescriptions[2].offset = offsetof(Vertex, texel);
    if (count)*count = MESH_ATTRIBUTE_COUNT;
    return mesh_manager.attributeDescriptions;
}
