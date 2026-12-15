"""Replay Color_BuildShadingTableExact and its function-scoped control."""
from replay import run


if __name__ == "__main__":
    run('color-exact-v1', 'Color_BuildShadingTableExact', '_ProbeExact',
        ('destination += rows;', 'rows', '1'))
