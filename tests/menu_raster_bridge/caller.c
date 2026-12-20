#include "lisa3d.h"

extern int32_t Menu_ExecuteRasterCommands(const volatile MenuRasterContext *context);

int main(void)
{
    const void *cmds[2];
    uint32_t bad_cmd[1];
    MenuRasterContext ctx;

    cmds[0] = NULL;
    ctx.command_list = (int32_t)(uintptr_t)cmds;
    ctx.framebuffer = NULL;
    ctx.secondary_buffer = NULL;
    ctx.lookup = NULL;
    ctx.left = 0;
    ctx.top = 0;
    ctx.right = 63;
    ctx.bottom = 47;
    if (Menu_ExecuteRasterCommands(&ctx) != 0) {
        return 1;
    }
    bad_cmd[0] = 3u;
    cmds[0] = bad_cmd;
    cmds[1] = NULL;
    if (Menu_ExecuteRasterCommands(&ctx) != -1) {
        return 2;
    }
    return 0;
}
