"""Replay Color_BuildShadingTableBanded and its function-scoped control."""
from replay import run


if __name__ == "__main__":
    run('color-banded-v1', 'Color_BuildShadingTableBanded', '_ProbeBanded',
        ('destination += rows;', 'rows', '1'))
