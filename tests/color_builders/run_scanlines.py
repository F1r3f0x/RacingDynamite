"""Replay Color_ComputeScanlineSteps and its function-scoped control."""
from replay import run


if __name__ == "__main__":
    run('color-scanlines-v1', 'Color_ComputeScanlineSteps', '_ProbeScanlines',
        ('int32_t remaining = 240;', '240', '239'))
