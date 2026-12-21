// Minimal EWMH responder for the private, unmanaged Xwayland test server.
// Only resize the game in response to an actual _NET_WM_STATE request.
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <stdio.h>

int main(void) {
    Display *d = XOpenDisplay(NULL);
    if (!d) return 1;
    Window root = DefaultRootWindow(d);
    Atom state = XInternAtom(d, "_NET_WM_STATE", False);
    Atom full = XInternAtom(d, "_NET_WM_STATE_FULLSCREEN", False);
    Atom check = XInternAtom(d, "_NET_SUPPORTING_WM_CHECK", False);
    Atom atoms[] = {state, full};
    Window wm = XCreateSimpleWindow(d, root, 0, 0, 1, 1, 0, 0, 0);
    XSelectInput(d, root, SubstructureNotifyMask);
    XChangeProperty(d, root, check, XA_WINDOW, 32, PropModeReplace, (unsigned char *)&wm, 1);
    XChangeProperty(d, wm, check, XA_WINDOW, 32, PropModeReplace, (unsigned char *)&wm, 1);
    XChangeProperty(d, root, XInternAtom(d, "_NET_SUPPORTED", False), XA_ATOM, 32,
                    PropModeReplace, (unsigned char *)atoms, 2);
    XSync(d, False);
    puts("ready");
    fflush(stdout);
    Window current = None;
    XWindowAttributes previous;
    for (;;) {
        XEvent e;
        XNextEvent(d, &e);
        if (e.type != ClientMessage || e.xclient.message_type != state ||
            e.xclient.format != 32 || (Atom)e.xclient.data.l[1] != full) continue;
        Window w = e.xclient.window;
        long action = e.xclient.data.l[0];
        if (action == 2) action = current == w ? 0 : 1;
        if (action == 1 && !current) {
            if (!XGetWindowAttributes(d, w, &previous)) return 2;
            current = w;
            XChangeProperty(d, w, state, XA_ATOM, 32, PropModeReplace, (unsigned char *)&full, 1);
            XMoveResizeWindow(d, w, 0, 0, WidthOfScreen(previous.screen), HeightOfScreen(previous.screen));
        } else if (action == 0 && current == w) {
            XChangeProperty(d, w, state, XA_ATOM, 32, PropModeReplace, NULL, 0);
            XMoveResizeWindow(d, w, previous.x, previous.y, previous.width, previous.height);
            current = None;
        }
        XFlush(d);
    }
}
