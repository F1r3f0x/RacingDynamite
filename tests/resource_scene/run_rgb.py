"""Replay Gfx_ConvertRgb24To565 and its function-scoped control."""
from replay import run


if __name__ == '__main__':
    run('gfx-scene-rgb-v1', 'Gfx_ConvertRgb24To565', '_ProbeRgb',
        ('*pixel++ = (uint16_t)(((red & 0xf8u) << 8) | ((green & 0xfcu) << 3) | (blue >> 3));', '(blue >> 3)', '(blue >> 4)'))
