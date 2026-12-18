#include "lisa3d.h"

static LisaCamera camera;

int main(void)
{
    g_lisaCamera = &camera;
    g_lisaMemoryTouchIteration = 0;
    camera.target_roll = -713;
    camera.target_position[1] = 12;
    camera.rotation[1].value = 87.5;
    Lisa_RenderScene();
    if (camera.rotation[2].value != 0)
        return 41;
    camera.render_pass_options[0] = 1;
    Lisa_RenderScene();
    if (camera.rotation[2].value != -713)
        return 86;
    if (camera.rotation[0].value != 2700 || camera.rotation[1].value != 87.5)
        return 42;
    camera.target_position[0] = 3;
    camera.target_position[2] = -4;
    Lisa_RenderScene();
    if (camera.rotation[0].value != 2926 || camera.rotation[1].value != 1431)
        return 43;
    camera.position[0] = 3.5;
    camera.position[2] = -4.5;
    camera.position[1] = 13.25;
    Lisa_RenderScene();
    if (camera.rotation[0].value != 547 || camera.rotation[1].value != 1431)
        return 44;
    return 0;
}
