"""Replay Color_BuildBlendTable and its function-scoped control."""
from replay import run


if __name__ == "__main__":
    run('color-blend-v1', 'Color_BuildBlendTable', '_ProbeBlend',
        ('Color_InterpolateRGB(fast, slow, rgb, alpha);', 'fast, slow', 'slow, fast'))
