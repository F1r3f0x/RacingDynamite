"""Replay Menu_ResetCarPreviewState and its function-scoped control."""
from replay import run


if __name__ == "__main__":
    run('viewport-preview-v1', 'Menu_ResetCarPreviewState', 'preview-caller.c',
        'decomp/src/menu.c', None, '_PreviewFixture',
        ('g_menuUnknown63a3dc = -1;', '-1', '0'))
