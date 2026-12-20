"""Replay Race_DrawNotifications and its function-scoped control."""
from replay import run


if __name__ == "__main__":
    run('viewport-hud-v1', 'Race_DrawNotifications', 'hud-caller.c',
        'decomp/src/race.c', 'decomp/src/race_player_hud.c', '_Race_DrawPlayerHud',
        ('((volatile FontSlot *)g_fonts)[font].alignment = 1;', '1', '0'))
