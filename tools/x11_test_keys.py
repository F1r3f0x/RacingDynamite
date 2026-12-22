"""Send literal key events to an isolated X11 test display."""
import ctypes as c
from contextlib import contextmanager
import os
import time


@contextmanager
def _connection_to(screen):
    if not screen or screen == os.environ.get('DISPLAY'):
        raise ValueError('Test inputs require a separate Xwayland display')

    x11 = c.CDLL('libX11.so.6')
    x11.XOpenDisplay.argtypes = [c.c_char_p]
    x11.XOpenDisplay.restype = c.c_void_p
    x11.XCloseDisplay.argtypes = [c.c_void_p]
    x11.XStringToKeysym.argtypes = [c.c_char_p]
    x11.XStringToKeysym.restype = c.c_ulong
    x11.XSync.argtypes = [c.c_void_p, c.c_int]

    connection = x11.XOpenDisplay(screen.encode('ascii'))
    if not connection:
        raise RuntimeError(f'Cannot open test display {screen}')
    try:
        yield x11, connection
    finally:
        x11.XCloseDisplay(connection)


def clear_num_lock(screen):
    """Start the test with Num Lock off so Wine adds no lock synchronization events."""
    with _connection_to(screen) as (x11, connection):
        x11.XkbKeysymToModifiers.argtypes = [c.c_void_p, c.c_ulong]
        x11.XkbKeysymToModifiers.restype = c.c_uint
        x11.XkbLockModifiers.argtypes = [c.c_void_p, c.c_uint, c.c_uint, c.c_uint]
        mask = x11.XkbKeysymToModifiers(connection, x11.XStringToKeysym(b'Num_Lock'))
        core_keyboard = 0x0100  # XkbUseCoreKbd
        if mask and not x11.XkbLockModifiers(connection, core_keyboard, mask, 0):
            raise RuntimeError(f'Cannot clear Num Lock on test display {screen}')
        x11.XSync(connection, 0)


@contextmanager
def held_key(screen, key):
    xtest = c.CDLL('libXtst.so.6')
    xtest.XTestFakeKeyEvent.argtypes = [c.c_void_p, c.c_uint, c.c_int, c.c_ulong]
    xtest.XTestFakeKeyEvent.restype = c.c_int
    with _connection_to(screen) as (x11, connection):
        x11.XKeysymToKeycode.argtypes = [c.c_void_p, c.c_ulong]
        x11.XKeysymToKeycode.restype = c.c_ubyte
        keysym = x11.XStringToKeysym(key.encode('ascii'))
        code = x11.XKeysymToKeycode(connection, keysym) if keysym else 0
        if not code:
            raise ValueError(f'No keycode for {key} on test display {screen}')

        def send(down):
            if not xtest.XTestFakeKeyEvent(connection, code, down, 0):
                raise RuntimeError(f'Cannot send {key} to test display {screen}')
            x11.XSync(connection, 0)

        send(True)
        try:
            yield
        finally:
            send(False)


def tap_key(screen, key, duration=0.16):
    with held_key(screen, key):
        time.sleep(duration)
