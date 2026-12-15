"""Replay Gfx_DrawResourceScene and its function-scoped control."""
from replay import run


if __name__ == '__main__':
    run('gfx-scene-scene-v1', 'Gfx_DrawResourceScene', '_ProbeScene',
        ('Gfx_ConfigureDispatch(pixels, width, width, height, 8);', '8', '7'))
