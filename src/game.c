#include <SDL.h>            

#include "simple_json.h"
#include "simple_logger.h"

#include "gfc_input.h"
#include "gfc_config_def.h"
#include "gfc_vector.h"
#include "gfc_matrix.h"
#include "gfc_audio.h"
#include "gfc_string.h"
#include "gfc_actions.h"

#include "gf2d_sprite.h"
#include "gf2d_font.h"
#include "gf2d_actor.h"
#include "gf2d_mouse.h"

#include "gf3d_vgraphics.h"
#include "gf3d_pipeline.h"
#include "gf3d_swapchain.h"
#include "gf3d_mesh.h"
#include "gf3d_camera.h"
#include "gf3d_entity.h"
#include "player_tank.h"
#include "tank_dummy.h"

extern int __DEBUG;

static int _done = 0;
static Uint32 frame_delay = 33;
static float fps = 0;
static int game_level = 0;

void parse_arguments(int argc,char *argv[]);
void game_frame_delay();

void main_level_init();
void main_level_loop();
void main_level_close();

void landing_menu_init();
void landing_menu_loop();

void exitGame()
{
    _done = 1;
}

Mesh* worldMesh;
GFC_Matrix4 matrix4id;
Texture* worldTexture;
GFC_Vector3D lightPos;
Sprite* HUD;

int main(int argc,char *argv[])
{
    lightPos = gfc_vector3d(0.0, -1.0, 0.0);

    //initializtion    
    parse_arguments(argc,argv);
    init_logger("gf3d.log",0);
    slog("gf3d begin");
    
    //gfc init
    gfc_input_init("config/input.cfg");
    gfc_config_def_init();
    gfc_action_init(1024);
    
    //gf3d init
    slog("gf3d init");
    gf3d_vgraphics_init("config/setup.cfg");
    gf2d_font_init("config/font.cfg");
    gf2d_actor_init(1000);
    gf3d_entity_system_init(1000);
    
    //game init
    slog("game init");
    srand(SDL_GetTicks());
    slog_sync();

    //game setup
    gfc_matrix4_identity(matrix4id);
    HUD = gf2d_sprite_load_image("images/hud.png");
    
    gf2d_mouse_load("actors/mouse.actor");
    slog("beginning the main loop!");
    slog_sync();
    // main game loop 
    while(!_done)
    {
        gfc_input_update();
        gf2d_mouse_update();
        gf2d_font_update();

        if (game_level == 0) {
            landing_menu_loop();
        }
        else if (game_level == 1) {
            main_level_loop();
        }

        slog_sync();
        game_frame_delay();
    }    
    vkDeviceWaitIdle(gf3d_vgraphics_get_default_logical_device());    
    //cleanup
    slog("gf3d program end");
    exit(0);
    slog_sync();
    return 0;
}

void parse_arguments(int argc,char *argv[])
{
    int a;

    for (a = 1; a < argc;a++)
    {
        if (strcmp(argv[a],"--debug") == 0)
        {
            __DEBUG = 1;
        }
    }    
}

void game_frame_delay()
{
    Uint32 diff;
    static Uint32 now;
    static Uint32 then;
    then = now;
    slog_sync();// make sure logs get written when we have time to write it
    now = SDL_GetTicks();
    diff = (now - then);
    if (diff < frame_delay)
    {
        SDL_Delay(frame_delay - diff);
    }
    fps = 1000.0/MAX(SDL_GetTicks() - then,0.001);
//     slog("fps: %f",fps);
}

//#################### MAIN LEVEL ####################

void main_level_init()
{
    gf3d_entity_system_init(1000);

    game_level = 1;

    slog("Initializing main level");
    lightPos = gfc_vector3d(0.0, -1.0, 0.0);
    worldMesh = gf3d_mesh_load_obj("models/plane50.obj");
    worldTexture = gf3d_texture_load("images/ground.png");
    HUD = gf2d_sprite_load_image("images/hud.png");

    player_spawn();
}
void main_level_loop()
{
    gf3d_entity_think_all();

    gf3d_camera_update_view();

    gf3d_vgraphics_render_start();
        //HUD draw, needs to be before entities update
        gf2d_sprite_draw_image(HUD, gfc_vector2d(0, 0));

        //moved update from right after think to here
        gf3d_entity_update_all();

        //3D draws
        gf3d_mesh_draw(worldMesh, matrix4id, GFC_COLOR_WHITE, worldTexture, lightPos, GFC_COLOR_WHITE);         //drawing the environment
        gf3d_entity_draw_all();

        //2D draws
        //gf2d_sprite_draw_image(bg,gfc_vector2d(0,0));
        gf2d_font_draw_line_tag("ALT+F4 to return to main menu", FT_H2, GFC_COLOR_WHITE, gfc_vector2d(10, 10));
        gf2d_mouse_draw();
    gf3d_vgraphics_render_end();
    if (gfc_input_command_down("exit")) {
        main_level_close();
        landing_menu_init();
    }
}
void main_level_close()
{
    gf3d_entity_system_close();
}

//#################### MENU SCREEN ####################

void landing_menu_init()
{
    slog("Initializing main menu");
    game_level = 0;
}
void landing_menu_loop()
{
    gf3d_vgraphics_render_start();
    gf2d_font_draw_line_tag("Tank Game", FT_Large, GFC_COLOR_WHITE, gfc_vector2d(20, 200));
    gf2d_font_draw_line_tag("ENTER to play", FT_H1, GFC_COLOR_WHITE, gfc_vector2d(20, 300));
    gf2d_font_draw_line_tag("ALT+F4 to exit", FT_H1, GFC_COLOR_WHITE, gfc_vector2d(20, 360));
    gf2d_mouse_draw();
    gf3d_vgraphics_render_end();
    
    if (gfc_input_command_down("exit"))_done = 1; // exit condition
    if (gfc_input_command_pressed("enter")) 
    {
        //continue to main level
        main_level_init();
    }
    
}

/*eol@eof*/
