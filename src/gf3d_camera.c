#include <string.h>
#include "simple_logger.h"
#include "gfc_matrix.h"
#include "gf3d_camera.h"
#include "gf3d_vgraphics.h"

static Camera gf3d_camera = {0};

void gf3d_camera_update_view() {
    GFC_Vector3D xaxis, yaxis, zaxis, position;
    float cosPitch = cos(gf3d_camera.rotation.x);
    float sinPitch = sin(gf3d_camera.rotation.x);
    float cosYaw = cos(gf3d_camera.rotation.z);
    float sinYaw = sin(gf3d_camera.rotation.z);

    position.x = gf3d_camera.position.x;
    position.y = -gf3d_camera.position.z;        //inverting for Z-up
    position.z = gf3d_camera.position.y;
    gfc_matrix4_identity(gf3d_camera.cameraMat);

    gfc_vector3d_set(xaxis, cosYaw, 0, -sinYaw);
    gfc_vector3d_set(yaxis, sinYaw * sinPitch, cosPitch, cosYaw * sinPitch);
    gfc_vector3d_set(zaxis, sinYaw * cosPitch, -sinPitch, cosPitch * cosYaw);

    gf3d_camera.cameraMat[0][0] = xaxis.x;
    gf3d_camera.cameraMat[0][1] = yaxis.x;
    gf3d_camera.cameraMat[0][2] = zaxis.x;

    gf3d_camera.cameraMat[1][0] = xaxis.z;
    gf3d_camera.cameraMat[1][1] = yaxis.z;
    gf3d_camera.cameraMat[1][2] = zaxis.z;

    gf3d_camera.cameraMat[2][0] = -xaxis.y;
    gf3d_camera.cameraMat[2][1] = -yaxis.y;
    gf3d_camera.cameraMat[2][2] = -zaxis.y;

    gf3d_camera.cameraMat[3][0] = gfc_vector3d_dot_product(xaxis, position);
    gf3d_camera.cameraMat[3][1] = gfc_vector3d_dot_product(yaxis, position);
    gf3d_camera.cameraMat[3][2] = gfc_vector3d_dot_product(zaxis, position);
    gf3d_vgraphics_set_view(gf3d_camera.cameraMat);
}

void gf3d_camera_get_view_mat4(GFC_Matrix4* view) {
    if (!view) { return; }
    memcpy(view, gf3d_camera.cameraMat, sizeof(GFC_Matrix4));
}

GFC_Vector3D gf3d_camera_get_position() {
    GFC_Vector3D position;
    gfc_vector3d_negate(position, gf3d_camera.position);
    return position;
}

GFC_Vector3D gf3d_camera_get_direction() {
    GFC_Vector3D forward = { 0 };
    gf3d_camera_get_view_vectors(&forward, NULL, NULL);
    return forward;
}

GFC_Vector3D gf3d_camera_get_right() {
    GFC_Vector3D right = { 0 };
    gf3d_camera_get_view_vectors(NULL, &right, NULL);
    return right;
}

GFC_Vector3D gf3d_camera_get_up() {
    GFC_Vector3D up = { 0 };
    gf3d_camera_get_view_vectors(NULL, NULL, &up);
    return up;
}

void gf3d_camera_set_position(GFC_Vector3D position) {
    gf3d_camera.position.x = -position.x;
    gf3d_camera.position.y = -position.y;
    gf3d_camera.position.z = -position.z;
}

void gf3d_camera_set_scale(GFC_Vector3D scale) {
    if (!scale.x)
    {
        gf3d_camera.scale.x = 0;
    }
    else {
        gf3d_camera.scale.x = 1 / scale.x;
    }
    if (!scale.y) {
        gf3d_camera.scale.y = 0;
    }
    else {
        gf3d_camera.scale.y = 1 / scale.y;
    }
    if (!scale.z) {
        gf3d_camera.scale.z = 0;
    }
    else {
        gf3d_camera.scale.z = 1 / scale.z;
    }
}

void gf3d_camera_set_rotation(GFC_Vector3D rotation) {
    gfc_angle_clamp_radians(&rotation.x);
    gf3d_camera.rotation.x = -rotation.x;
    gf3d_camera.rotation.y = -rotation.y;
    gf3d_camera.rotation.z = -rotation.z;
}

void gf3d_camera_look_at(GFC_Vector3D target, const GFC_Vector3D* position)
{
    GFC_Vector3D angles, pos;
    GFC_Vector3D delta;
    if (position)
    {
        gfc_vector3d_copy(pos, (*position));
        gf3d_camera_set_position(pos);
    }
    else
    {
        pos = gf3d_camera_get_position();
    }
    gf3d_camera.lookTargetPosition = target;
    gfc_vector3d_sub(delta, target, pos);
    gfc_vector3d_angles(delta, &angles);
    angles.z -= GFC_HALF_PI;
    angles.x -= GFC_PI;
    gf3d_camera_set_rotation(angles);
}

GFC_Vector3D gf3d_camera_get_angles() {
    return gfc_vector3d(-gf3d_camera.rotation.x, -gf3d_camera.rotation.y, -gf3d_camera.rotation.z);
}

void gf3d_camera_calc_view_vectors()
{
    gf3d_camera.forward = gfc_vector3d(0, -1, 0);
    gf3d_camera.right = gfc_vector3d(1, 0, 0);
    gf3d_camera.up = gfc_vector3d(0, 0, -1);
    //snap rotation to reasonable sizes
    gfc_angle_clamp_radians(&gf3d_camera.rotation.x);
    gfc_angle_clamp_radians(&gf3d_camera.rotation.y);
    gfc_angle_clamp_radians(&gf3d_camera.rotation.z);
    //first rotate by roll
    gfc_vector3d_rotate_about_y(&gf3d_camera.right, -gf3d_camera.rotation.y);
    gfc_vector3d_rotate_about_y(&gf3d_camera.up, -gf3d_camera.rotation.y);
    //then rotate by pitch
    gfc_vector3d_rotate_about_x(&gf3d_camera.forward, gf3d_camera.rotation.x);
    gfc_vector3d_rotate_about_x(&gf3d_camera.right, gf3d_camera.rotation.x);
    gfc_vector3d_rotate_about_x(&gf3d_camera.up, gf3d_camera.rotation.x);
    //then by yaw
    gfc_vector3d_rotate_about_z(&gf3d_camera.forward, -gf3d_camera.rotation.z);
    gfc_vector3d_rotate_about_z(&gf3d_camera.right, -gf3d_camera.rotation.z);
    gfc_vector3d_rotate_about_z(&gf3d_camera.up, -gf3d_camera.rotation.z);
}

void gf3d_camera_get_view_vectors(GFC_Vector3D* forward, GFC_Vector3D* right, GFC_Vector3D* up) {
    gf3d_camera_calc_view_vectors();
    if (forward)*forward = gf3d_camera.forward;
    if (right)*right = gf3d_camera.right;
    if (up)*up = gf3d_camera.up;
}

void gf3d_camera_yaw(float magnitude) {
    gf3d_camera.rotation.z -= magnitude;
}

void gf3d_camera_pitch(float magnitude) {
    gf3d_camera.rotation.x -= magnitude;
}

void gf3d_camera_roll(float magnitude){
    gf3d_camera.rotation.y -= magnitude;
}

/*eol@eof*/
