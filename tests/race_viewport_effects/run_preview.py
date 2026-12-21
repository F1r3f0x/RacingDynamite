"""Replay Menu_ResetCarPreviewState and its function-scoped control."""
from replay import run


if __name__ == "__main__":
    run('viewport-preview-v1', 'Menu_ResetCarPreviewState', 'preview-caller.c',
        'decomp/src/menu.c', None, '_PreviewFixture',
        ('g_menuNetworkHostPeerSlot = -1;', '-1', '0'))
